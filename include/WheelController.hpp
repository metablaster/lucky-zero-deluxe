/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file WheelController.hpp
 * @brief Roulette wheel rendering and animation declaration
 */

#ifndef WHEEL_CONTROLLER_HPP
#define WHEEL_CONTROLLER_HPP

#include "ImageSprite.hpp" // ImageSprite
#include "TableCell.hpp"   // Pocket
#include "texture.hpp"     // Texture

#include <vulkan/vulkan.h> // Vulkan API

#include <array>           // std::array
#include <chrono>          // std::chrono::steady_clock
#include <memory>          // std::unique_ptr
#include <string>          // std::string
#include <vector>          // std::vector

namespace roulette {
	/** @brief Standard roulette pocket arrangement used by a wheel definition */
	enum class WheelLayout {
		European, ///< Single-zero layout with 37 pockets
		American  ///< Double-zero layout with 38 pockets
	};

	/** @brief Built-in wheel artwork profile currently in use */
	enum class WheelSkin {
		EuropeanBlack,  ///< European wheel with black rotor artwork
		EuropeanSilver, ///< European wheel with silver rotor artwork
		EuropeanWood,   ///< European wheel with wood rotor artwork
		AmericanWood,   ///< American wheel with wood rotor artwork
		AmericanWood2,  ///< American wheel with wood 2 rotor artwork
		Custom          ///< Art paths do not match a built-in profile
	};

	/**
	 * @brief Visual and motion tuning for a roulette wheel
	 *
	 * Distances and sizes are fractions of the displayed stator diameter.
	 * Angular speeds use radians per second; decelerations use radians per
	 * second squared. Angles are measured clockwise from the screen's positive
	 * x-axis.
	 */
	struct WheelConfig {
		float center_x_in_right_margin_fraction = 0.5F; ///< Center offset from the right edge, as a fraction of the reserved margin
		float center_y_in_window_fraction = 0.5F;       ///< Vertical center within the window
		float diameter_in_right_margin_fraction = 0.9F; ///< Stator diameter relative to the smaller available dimension
		float rotor_diameter_fraction = 0.0F;           ///< Rotor diameter relative to stator; zero uses the source-image ratio
		float rotor_offset_x_fraction = 0.0F;           ///< Rotor image center offset from stator center, as a fraction of stator diameter
		float rotor_offset_y_fraction = 0.0F;           ///< Rotor image center offset from stator center, as a fraction of stator diameter
		float ball_start_radius_fraction = 0.45F;       ///< Ball orbit radius at spin start, relative to stator diameter
		float ball_end_radius_fraction = 0.27F;         ///< Ball radius at the selected pocket, relative to stator diameter
		float ball_size_fraction = 0.03F;               ///< Ball image height relative to stator diameter
		bool ball_initially_visible = false;            ///< Whether to show the ball at its startup position before the first spin
		bool reset_to_start_position = false;           ///< One-shot request to reset rotor and ball when applying configuration
		float zero_pocket_angle_degrees = 188.5F;       ///< Center angle of zero in the unrotated rotor image
		float ball_start_angle_degrees = -90.0F;        ///< Ball's initial angle on the stator
		float rotor_initial_speed = 3.0F;               ///< Rotor angular speed at spin start
		float rotor_deceleration = 0.2F;                ///< Rotor angular deceleration
		float ball_initial_speed = 10.0F;               ///< Ball angular speed at spin start
		float ball_deceleration = 1.0F;                 ///< Ball angular deceleration
		float rotor_direction = -1.0F;                  ///< -1 counterclockwise, +1 clockwise
		float ball_direction = 1.0F;                    ///< -1 counterclockwise, +1 clockwise
		int debug_spin_number = -1;                     ///< Forced result for debugging; -1 selects a random pocket
	};

	/**
	 * @brief Asset and pocket calibration for one wheel appearance/layout
	 *
	 * Pockets are listed in clockwise order, starting at the zero pocket.
	 * For a custom rotor/stator pair, set its paths and tune the associated
	 * WheelConfig values, including the zero-pocket angle.
	 */
	struct WheelDefinition {
		WheelLayout layout = WheelLayout::European; ///< Pocket layout associated with this wheel
		WheelSkin skin = WheelSkin::Custom;         ///< Artwork identity used by the Skin menu
		std::string rotor_path;                     ///< Image path for the rotating inner wheel
		std::string stator_path;                    ///< Image path for the stationary outer wheel
		std::vector<Pocket> pocket_order_clockwise; ///< Pocket identities ordered clockwise from zero
		WheelConfig config;                         ///< Appearance and animation tuning for these assets

		/**
		 * @brief Selects the standard wood-art pair for the requested layout
		 * @param layout European or American pocket arrangement
		 * @return Definition using the matching built-in wood artwork and pocket order
		 * @throw std::invalid_argument if the layout is unsupported
		 */
		[[nodiscard]] static WheelDefinition DefaultFor(WheelLayout layout);

		/** @brief Selects the European black-art pair */
		[[nodiscard]] static WheelDefinition EuropeanBlack();

		/** @brief Selects the European silver-art pair */
		[[nodiscard]] static WheelDefinition EuropeanSilver();

		/** @brief Selects the European wood-art pair */
		[[nodiscard]] static WheelDefinition EuropeanWood();

		/** @brief Selects the American wood-art pair */
		[[nodiscard]] static WheelDefinition AmericanWood();

		/** @brief Selects the American default wood-art pair */
		[[nodiscard]] static WheelDefinition AmericanWood2();
	};

	/**
	 * @brief Renders a configured rotor/stator pair and advances a predetermined spin
	 *
	 * Spin is non-blocking: call Update once per rendered frame after Layout.
	 * The ball attaches to the selected pocket while the rotor continues to
	 * decelerate. The shared ImagePipeline must outlive this controller.
	 *
	 * @throw std::invalid_argument if the configuration is invalid
	 */
	class WheelController {
	public:
		using Clock = std::chrono::steady_clock; ///< Monotonic clock used to time wheel animation

		/**
		 * @brief Loads the selected wheel assets and prepares rendering state
		 * @param physical_device Physical device used by texture uploads
		 * @param device Logical device owning the wheel resources
		 * @param command_pool Command pool used for texture uploads
		 * @param graphics_queue Queue used for texture uploads
		 * @param image_pipeline Shared pipeline that must outlive this controller
		 * @param definition Art paths, pocket order, layout, and calibration data
		 * @throw std::invalid_argument if the definition is invalid
		 * @throw std::runtime_error or vkException if resources cannot be loaded
		 */
		WheelController(VkPhysicalDevice physical_device, VkDevice device,
			VkCommandPool command_pool, VkQueue graphics_queue,
			ImagePipeline& image_pipeline,
			WheelDefinition definition = WheelDefinition::DefaultFor(WheelLayout::European));

		/** @brief Releases sprites and textures owned by this controller */
		~WheelController() = default;

		/** @brief Copy construction is disabled because this controller owns GPU resources */
		WheelController(const WheelController&) = delete;

		/** @brief Copy assignment is disabled because this controller owns GPU resources */
		WheelController& operator=(const WheelController&) = delete;

		/** @brief Move construction is disabled to keep pipeline and texture references stable */
		WheelController(WheelController&&) = delete;

		/** @brief Move assignment is disabled to keep pipeline and texture references stable */
		WheelController& operator=(WheelController&&) = delete;

		/**
		 * @brief Repositions and scales the wheel in the window's reserved right margin
		 * @param extent Current framebuffer dimensions
		 * @param right_margin_pixels Width reserved at the right side of the window
		 */
		void Layout(VkExtent2D extent, float right_margin_pixels);

		/**
		 * @brief Replaces the active art, pocket order, and tuning profile
		 * @param definition New asset paths, layout, pocket order, and calibration
		 * @throw std::invalid_argument if the wheel definition is incomplete or invalid
		 * @throw std::runtime_error or vkException if an asset cannot be loaded
		 */
		void SetWheel(WheelDefinition definition);

		/** @brief Returns the active wheel's configuration */
		[[nodiscard]] const WheelConfig& GetConfig() const noexcept {
			return _definition.config;
		}

		/** @brief Returns the active wheel profile's original configuration */
		[[nodiscard]] const WheelConfig& GetDefaultConfig() const noexcept {
			return _default_config;
		}

		/**
		 * @brief Validates and applies new tuning to the active wheel
		 * @param config New visual and motion configuration
		 * @throw std::invalid_argument if the configuration is invalid
		 * @throw std::logic_error if a spin is in progress
		 */
		void SetConfig(WheelConfig config);

		/**
		 * @brief Starts a spin for a pocket encoded as its Pocket enum value
		 * @param pocket Numeric pocket, or Pocket::DoubleZero for American roulette
		 * @throw std::invalid_argument if the pocket is not on the active wheel
		 * @throw std::logic_error if a spin is already in progress
		 */
		void Spin(Pocket pocket);

		/**
		 * @brief Starts a spin using the numeric value of Pocket (37 represents double zero)
		 * @param pocket_value Numeric Pocket value selected as the result
		 * @throw std::invalid_argument if the value is invalid or absent from this wheel
		 * @throw std::logic_error if a spin is already in progress
		 */
		void Spin(int pocket_value);

		/**
		 * @brief Advances the active spin using a monotonic timestamp
		 * @param now Current time from Clock
		 */
		void Update(Clock::time_point now);

		/**
		 * @brief Draws the rotor, stator overlay, then the ball
		 * @param cmd Command buffer currently recording the render pass
		 * @param extent Current framebuffer dimensions
		 */
		void Record(VkCommandBuffer cmd, VkExtent2D extent) const;

		/** @brief Returns whether the rotor is still animating */
		[[nodiscard]] bool IsSpinning() const noexcept {
			return _spinning;
		}

		/** @brief Returns whether the ball has reached and stopped at its selected pocket */
		[[nodiscard]] bool HasBallLanded() const noexcept {
			return _ball_landed;
		}

		/** @brief Returns the active wheel's pocket layout */
		[[nodiscard]] WheelLayout GetLayout() const noexcept {
			return _definition.layout;
		}

		/** @brief Returns the artwork identity stored in the active wheel definition */
		[[nodiscard]] WheelSkin GetSkin() const noexcept {
			return _definition.skin;
		}

	private:
		/** @brief Resets rotor and ball animation state to the configured start pose */
		void ResetToStartPosition(bool ball_visible) noexcept;

		/** @brief Updates the ball sprite center from its current polar position */
		void UpdateBallPosition() noexcept;

		/** @brief Computes rotor angle after the configured constant deceleration */
		[[nodiscard]] float RotorAngleAt(float elapsed_seconds) const noexcept;

		VkPhysicalDevice _physical_device;                ///< Physical device used for texture uploads
		VkDevice _device;                                 ///< Logical device owning textures
		VkCommandPool _command_pool;                      ///< Command pool used for texture uploads
		VkQueue _graphics_queue;                          ///< Queue used for texture uploads
		ImagePipeline& _image_pipeline;                   ///< Shared renderer, must outlive this controller
		WheelDefinition _definition;                      ///< Active wheel assets and calibration
		WheelConfig _default_config{ };                   ///< Configuration supplied by the active wheel profile

		std::unique_ptr<Texture> _rotor_texture;          ///< Rotating wheel texture
		std::unique_ptr<Texture> _stator_texture;         ///< Stationary wheel texture
		std::unique_ptr<Texture> _ball_texture;           ///< Ball texture
		std::unique_ptr<ImageSprite> _rotor_sprite;       ///< Drawable rotor instance
		std::unique_ptr<ImageSprite> _stator_sprite;      ///< Drawable stator instance
		std::unique_ptr<ImageSprite> _ball_sprite;        ///< Drawable ball instance

		std::array<float, 6> _ball_angle_coefficients{ }; ///< Quintic ball-angle trajectory coefficients
		Clock::time_point _spin_start_time{ };            ///< Start time of the active spin
		float _center_x_px = 0.0F;                        ///< Wheel center x-position in framebuffer pixels
		float _center_y_px = 0.0F;                        ///< Wheel center y-position in framebuffer pixels
		float _stator_diameter_px = 0.0F;                 ///< Current displayed stator diameter
		VkExtent2D _extent{ };                            ///< Current framebuffer dimensions
		float _ball_radius_fraction = 0.0F;               ///< Current ball radius as a fraction of stator diameter
		float _ball_angle_radians = 0.0F;                 ///< Current ball angle in screen-space radians
		bool _ball_visible = false;                       ///< Whether the ball sprite is currently drawn
		bool _ball_landed = false;                        ///< Whether the ball has reached its selected pocket this spin
		float _rotor_angle_radians = 0.0F;                ///< Current rotor angle in screen-space radians
		float _rotor_start_angle_radians = 0.0F;          ///< Rotor angle when the active spin started
		float _pocket_angle_radians = 0.0F;               ///< Selected pocket angle relative to the rotor
		float _rotor_duration_seconds = 0.0F;             ///< Time until rotor stops
		float _ball_duration_seconds = 0.0F;              ///< Time until ball reaches its pocket
		bool _laid_out = false;                           ///< Whether current framebuffer geometry is available
		bool _spinning = false;                           ///< Whether a spin animation is active
	};
} // namespace roulette

#endif // WHEEL_CONTROLLER_HPP
