/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file ChipLayout.hpp
 * @brief ChipLayout class declaration
 */

#ifndef CHIP_LAYOUT_HPP
#define CHIP_LAYOUT_HPP

#include "SpriteDescriptor.hpp" // SpriteDescriptor
#include "SpritePipeline.hpp"   // SpritePipeline
#include "TableCell.hpp"        // Rect
#include "TableLayout.hpp"      // BetSpot
#include "VulkanContext.hpp"    // VulkanContext
#include "sprite.hpp"           // Sprite

#include <vulkan/vulkan.h>      // Vulkan API

#include <array>                // std::array
#include <chrono>               // std::chrono::steady_clock
#include <cstddef>              // std::size_t
#include <functional>           // std::function
#include <memory>               // std::unique_ptr
#include <optional>             // std::optional, std::nullopt
#include <vector>               // std::vector

struct ma_engine;

namespace roulette {
	class GameModel;

	enum class ChipDenomination : std::size_t {
		Chip1   = 1,  ///< $1 chip
		Chip5   = 5,  ///< $5 chip
		Chip25  = 25, ///< $25 chip
		Chip50  = 50, ///< $50 chip
		Chip100 = 100 ///< $100 chip
	};

	/**
	 * @brief Invoked when player places, moves or removes chips from/to table
	 *
	 * @see Game::ValidateBet
	 */
	using BetValidateCallback = std::function<bool(std::size_t, std::size_t, bool)>;

	class ChipLayout {
	public:
		using DriftClock = std::chrono::steady_clock;

		inline static constexpr int chip_count = 5;                  ///< Count of chip denominations
		inline static constexpr float chip_scale = 0.85F;            ///< Scale factor for chip display size relative to the table cell
		inline static constexpr float default_spacing = 16.0F;       ///< Gap between neighboring chips, in pixels

		inline static constexpr float min_drop_speed = 50.0F;        ///< Minimum speed when drifting to a wager, in pixels per second
		inline static constexpr float max_drop_speed = 3000.0F;      ///< Maximum speed when drifting to a wager, in pixels per second
		inline static constexpr float default_drop_speed = 250.0F;   ///< Default speed when drifting to a wager, in pixels per second

		inline static constexpr float min_return_speed = 50.0F;      ///< Minimum speed when returning to the palette, in pixels per second
		inline static constexpr float max_return_speed = 3000.0F;    ///< Maximum speed when returning to the palette, in pixels per second
		inline static constexpr float default_return_speed = 500.0F; ///< Default speed when returning to the palette, in pixels per second

		/** @brief Default constructor is disabled */
		ChipLayout() = delete;

		/**
		 * @brief Loads the indexed textures and creates their image sprites
		 * @param context
		 * @param descriptor
		 * @param pipeline
		 * @param bet_validator A callback that validates bet placements
		 * @param audio_engine
		 * @param spacing Gap between neighboring chips, in pixels
		 * @param drop_speed Speed toward a wager spot, in pixels per second
		 * @param return_speed Speed toward the palette, in pixels per second
		 * @throw std::invalid_argument if either drift speed is not positive and finite
		 * @throw vkException or std::runtime_error on failure
		 */
		ChipLayout(VulkanContext& context, SpriteDescriptor& descriptor, SpritePipeline& pipeline,
			ma_engine& audio_engine, BetValidateCallback bet_validator);

		~ChipLayout() = default;

		/** @brief Copy constructor is disabled */
		ChipLayout(const ChipLayout&) = delete;

		/** @brief Copy assignment is disabled */
		ChipLayout& operator=(const ChipLayout&) = delete;

		/** @brief Move constructor is disabled */
		ChipLayout(ChipLayout&&) = delete;

		/** @brief Move assignment is disabled */
		ChipLayout& operator=(ChipLayout&&) = delete;

		/**
		 * @brief Centers the chip row in the area below the table
		 * @param available_width Full window width, in framebuffer pixels
		 * @param available_height Full window height, in framebuffer pixels
		 * @param area_height Height reserved below the table, in pixels
		 * @param display_height Chip height relative to the number 1 table cell
		 * @param extent Current swapchain extent
		 */
		void Layout(float available_width, float available_height, float area_height,
			float display_height, VkExtent2D extent);

		/** @brief Gets the sprite for a chip by row index */
		[[nodiscard]] Sprite& GetSprite(std::size_t index);

		/** @brief Gets the sprite for a chip by row index */
		[[nodiscard]] const Sprite& GetSprite(std::size_t index) const;

		/** @brief Records every chip into the active render pass */
		void Record(VkCommandBuffer cmd, VkExtent2D extent);

		/**
		 * @brief Starts a copy drifting from the drag position to a wager or palette destination
		 * @param index Palette chip index
		 * @param start_bounds Bounds of the dragged copy when released
		 * @param destination_bounds Bounds of the wager target or palette chip
		 * @param bet_index Wager target index, or empty when returning to the palette
		 * @param extent Current swapchain extent
		 * @param time_point Current monotonic time
		 */
		void StartDrift(std::size_t index, const Rect& start_bounds, const Rect& destination_bounds,
			std::optional<std::size_t> bet_index, VkExtent2D extent, DriftClock::time_point time_point);

		/**
		 * @brief Advances drifts and commits copies that reach wager targets
		 * @param time_point Current monotonic time
		 * @param extent Current swapchain extent
		 * @param wager_bounds Hit bounds for current wager spots
		 */
		void AdvanceDrifts(DriftClock::time_point time_point, VkExtent2D extent,
			const std::vector<Rect>& wager_bounds);

		/** @brief Adds a selected-chip copy directly to a wager target */
		void PlaceChip(std::size_t index, std::size_t bet_index);

		/** @brief Removes all placed chips and active chip drifts from the table */
		void ClearTableChips() noexcept;

		/**
		 * @brief Convert chip palette index to its denomination
		 *
		 * @param index Chip palette index
		 * @return ChipDenomination
		 */
		[[nodiscard]] static std::size_t ChipIndexToValue(std::size_t index);

		/** @brief Play sound when chip is placed */
		void PlayChipPlaced();

		/** @brief Play sound when chips are won */
		void PlayChipsWin();

		/**
		 * @brief Removes losing wagers and returns winning chips to their palette sprites
		 * @param winning_pocket Pocket selected by the completed ball animation
		 * @param bet_spots Wager definitions used by the current table layout
		 * @param display_height Height of a chip in framebuffer pixels
		 * @param extent Current swapchain extent
		 * @param time_point Current monotonic time
		 * @param dragged_chip_index Placed chip currently being dragged, if any
		 * @param dragged_chip_bounds Current bounds of the dragged placed chip
		 * @return Amount of chips won including chips bet, zero if none
		 * @throw std::invalid_argument if the framebuffer extent is empty
		 * @throw std::runtime_error if a chip refers to a missing wager spot
		 */
		[[nodiscard]] std::size_t ResolveWinningBets(const GameModel& model, Pocket winning_pocket,
			const std::vector<BetSpot>& bet_spots, float display_height, VkExtent2D extent,
			DriftClock::time_point time_point, std::optional<std::size_t> dragged_chip_index,
			const Rect& dragged_chip_bounds);

		/** @brief Gets the framebuffer bounds of a placed chip */
		[[nodiscard]] Rect GetPlacedChipBounds(std::size_t chip_index, float display_height,
			const std::vector<Rect>& wager_bounds) const;

		/** @brief Gets the index of a placed chip */
		[[nodiscard]] std::size_t GetPlacedChipIndex(std::size_t chip_index) const;

		/**
		 * @brief Animates a placed chip to a new wager or back to the palette
		 *
		 * A successful wager drop commits the chip at its destination. A return
		 * to the palette removes the chip when the animation completes.
		 * @param chip_index Index of the placed chip being dragged
		 * @param start_bounds Bounds of the dragged chip when released
		 * @param destination_bounds Wager target or palette-chip bounds
		 * @param bet_index Wager target, or empty when returning to the palette
		 * @param extent Current swapchain extent
		 * @param time_point Current monotonic time
		 */
		void StartPlacedChipDrift(std::size_t chip_index, const Rect& start_bounds,
			const Rect& destination_bounds, std::optional<std::size_t> bet_index,
			VkExtent2D extent, DriftClock::time_point time_point);

		/**
		 * @brief Records placed and drifting copies
		 * @param cmd Command buffer inside the active render pass
		 * @param extent Current swapchain extent
		 * @param display_height Chip height in framebuffer pixels
		 * @param wager_bounds Hit bounds for current wager spots
		 * @param dragged_chip_index Placed chip temporarily hidden while it is dragged
		 */
		void RecordCopies(VkCommandBuffer cmd, VkExtent2D extent, float display_height,
			const std::vector<Rect>& wager_bounds,
			std::optional<std::size_t> dragged_chip_index = std::nullopt);

		/** @brief Sets the gap between neighboring chips, clamping negative values to zero */
		void SetSpacing(float spacing) noexcept {
			_spacing = std::max(0.0F, spacing);
		}

		void SetDropSpeed(float speed) noexcept {
			_drop_speed = speed;
		}

		void SetReturnSpeed(float speed) noexcept {
			_return_speed = speed;
		}

		float GetDropSpeed() const noexcept {
			return _drop_speed;
		}

		float GetReturnSpeed() const noexcept {
			return _return_speed;
		}

		/** @brief Gets the number of chips currently committed to wager spots */
		[[nodiscard]] std::size_t GetPlacedChipCount() const noexcept {
			return _placed_chips.size();
		}

		/** @brief Gets the number of chips currently committed to wager spots */
		[[nodiscard]] const auto& GetPlacedChips() const noexcept {
			return _placed_chips;
		}

		/** @brief Checks whether any chip drift animation is still active */
		[[nodiscard]] bool HasDriftingChips() const noexcept {
			return !_drifting_chips.empty();
		}

	private:
		/** @brief A chip index copy committed to a specific wager target */
		struct PlacedChip {
			std::size_t index;     ///< Palette chip index
			std::size_t bet_index; ///< Index into the current wager bounds
		};

		/** @brief A chip index copy animating after drag release */
		struct DriftingChip {
			std::size_t index;                    ///< Palette chip index
			std::optional<std::size_t> bet_index; ///< Wager target, or empty when returning to the palette
			DriftClock::time_point started_at;    ///< Animation start time
			double duration_seconds;              ///< Travel duration based on distance and drift speed
			float start_x_ndc;                    ///< Starting horizontal position in NDC
			float start_y_ndc;                    ///< Starting vertical position in NDC
			float current_x_ndc;                  ///< Current horizontal position in NDC
			float current_y_ndc;                  ///< Current vertical position in NDC
		};

		ma_engine& _audio_engine;
		BetValidateCallback BetValidator;

		float _spacing = default_spacing;                           ///< Horizontal gap between adjacent palette chips, in pixels
		float _drop_speed = default_drop_speed;                     ///< Drift speed toward wager spots, in pixels per second
		float _return_speed = default_return_speed;                 ///< Drift speed toward the palette, in pixels per second

		std::array<std::unique_ptr<Texture>, chip_count> _textures; ///< Chip images, kept alive for their sprites
		std::array<std::unique_ptr<Sprite>, chip_count> _sprites;   ///< Palette sprites sharing Window's image pipeline
		std::vector<PlacedChip> _placed_chips;                      ///< Copies that have reached wager spots
		std::vector<DriftingChip> _drifting_chips;                  ///< Copies animating after drag release
	};
} // namespace roulette

#endif // CHIP_LAYOUT_HPP
