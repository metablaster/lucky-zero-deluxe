/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file WheelController.cpp
 * @brief Roulette wheel rendering and animation definition
 */

#include "pch.hpp"             // Precompiled header

#include "WheelController.hpp" // Main header

#include <algorithm>           // std::clamp, std::find, std::min
#include <cmath>               // std::ceil, std::cos, std::fmod, std::isfinite, std::remainder, std::sin
#include <iterator>            // std::distance
#include <numbers>             // std::numbers::pi_v
#include <stdexcept>           // std::invalid_argument, std::logic_error
#include <utility>             // std::move

namespace roulette {
	namespace {
		/** @brief European wheel pockets in clockwise order from zero */
		constexpr std::array<Pocket, 37> european_pocket_order = {
			Pocket::Zero, Pocket::ThirtyTwo, Pocket::Fifteen, Pocket::Nineteen,
			Pocket::Four, Pocket::TwentyOne, Pocket::Two, Pocket::TwentyFive,
			Pocket::Seventeen, Pocket::ThirtyFour, Pocket::Six, Pocket::TwentySeven,
			Pocket::Thirteen, Pocket::ThirtySix, Pocket::Eleven, Pocket::Thirty,
			Pocket::Eight, Pocket::TwentyThree, Pocket::Ten, Pocket::Five,
			Pocket::TwentyFour, Pocket::Sixteen, Pocket::ThirtyThree, Pocket::One,
			Pocket::Twenty, Pocket::Fourteen, Pocket::ThirtyOne, Pocket::Nine,
			Pocket::TwentyTwo, Pocket::Eighteen, Pocket::TwentyNine, Pocket::Seven,
			Pocket::TwentyEight, Pocket::Twelve, Pocket::ThirtyFive, Pocket::Three,
			Pocket::TwentySix
		};

		/** @brief American wheel pockets in clockwise order from zero */
		constexpr std::array<Pocket, 38> american_pocket_order = {
			Pocket::Zero, Pocket::TwentyEight, Pocket::Nine, Pocket::TwentySix,
			Pocket::Thirty, Pocket::Eleven, Pocket::Seven, Pocket::Twenty,
			Pocket::ThirtyTwo, Pocket::Seventeen, Pocket::Five, Pocket::TwentyTwo,
			Pocket::ThirtyFour, Pocket::Fifteen, Pocket::Three, Pocket::TwentyFour,
			Pocket::ThirtySix, Pocket::Thirteen, Pocket::One, Pocket::DoubleZero,
			Pocket::TwentySeven, Pocket::Ten, Pocket::TwentyFive, Pocket::TwentyNine,
			Pocket::Twelve, Pocket::Eight, Pocket::Nineteen, Pocket::ThirtyOne,
			Pocket::Eighteen, Pocket::Six, Pocket::TwentyOne, Pocket::ThirtyThree,
			Pocket::Sixteen, Pocket::Four, Pocket::TwentyThree, Pocket::ThirtyFive,
			Pocket::Fourteen, Pocket::Two
		};

		constexpr float radians_per_degree = std::numbers::pi_v<float> / 180.0F; ///< Conversion factor from degrees to radians
		constexpr float full_rotation = 2.0F * std::numbers::pi_v<float>;        ///< Angle of one complete revolution in radians

		/** @brief Weights applied to boundary values when forming a quintic trajectory coefficient */
		struct QuinticCoefficientWeights {
			float displacement;       ///< Weight for total angular displacement
			float start_velocity;     ///< Weight for scaled initial angular velocity
			float end_velocity;       ///< Weight for scaled final angular velocity
			float start_acceleration; ///< Weight for scaled initial angular acceleration
			float end_acceleration;   ///< Weight for scaled final angular acceleration
		};

		/** @brief Quintic Hermite interpolation weights for the cubic polynomial coefficient c3 */
		constexpr QuinticCoefficientWeights cubic_weights{
			.displacement = 10.0F,
			.start_velocity = -6.0F,
			.end_velocity = -4.0F,
			.start_acceleration = -1.5F,
			.end_acceleration = 0.5F
		};
		/** @brief Quintic Hermite interpolation weights for the quartic polynomial coefficient c4 */
		constexpr QuinticCoefficientWeights quartic_weights{
			.displacement = -15.0F,
			.start_velocity = 8.0F,
			.end_velocity = 7.0F,
			.start_acceleration = 1.5F,
			.end_acceleration = -1.0F
		};
		/** @brief Quintic Hermite interpolation weights for the quintic polynomial coefficient c5 */
		constexpr QuinticCoefficientWeights quintic_weights{
			.displacement = 6.0F,
			.start_velocity = -3.0F,
			.end_velocity = -3.0F,
			.start_acceleration = -0.5F,
			.end_acceleration = 0.5F
		};

		/**
		 * @brief Converts an angle from degrees to radians
		 * @param degrees Angle in degrees
		 * @return Equivalent angle in radians
		 */
		[[nodiscard]] float DegreesToRadians(float degrees) noexcept {
			return degrees * radians_per_degree;
		}

		/**
		 * @brief Checks whether a value is finite and greater than zero
		 * @param value Value to check
		 * @return True when value is finite and positive
		 */
		[[nodiscard]] bool IsPositiveFinite(float value) noexcept {
			return std::isfinite(value) && value > 0.0F;
		}

		/**
		 * @brief Validates wheel assets, pocket order, and animation configuration
		 * @param definition Wheel definition to validate
		 * @throw std::invalid_argument if any part of the definition is invalid
		 */
		void ValidateDefinition(const WheelDefinition& definition) {
			const bool is_european = definition.layout == WheelLayout::European;
			const bool is_american = definition.layout == WheelLayout::American;
			if ((!is_european && !is_american) ||
				definition.rotor_path.empty() ||
				definition.stator_path.empty() ||
				definition.pocket_order_clockwise.size() != (is_european ? 37U : 38U)) {
				throw std::invalid_argument("Invalid roulette wheel asset or pocket layout");
			}

			for (std::size_t index = 0;
				index < definition.pocket_order_clockwise.size(); ++index) {
				const Pocket pocket = definition.pocket_order_clockwise[index];
				const auto pocket_value = std::to_underlying(pocket);
				// clang-format off
				if (pocket_value > std::to_underlying(Pocket::DoubleZero) ||
					std::find(definition.pocket_order_clockwise.begin(),
						definition.pocket_order_clockwise.begin() + index, pocket) !=
						definition.pocket_order_clockwise.begin() + index) {
					throw std::invalid_argument("Wheel pocket order contains an invalid or duplicate pocket");
				}
				// clang-format on
			}

			const auto has_pocket = [&](Pocket pocket) {
				return std::find(definition.pocket_order_clockwise.begin(),
						   definition.pocket_order_clockwise.end(), pocket) !=
					   definition.pocket_order_clockwise.end();
			};
			if (!has_pocket(Pocket::Zero) ||
				(is_american && !has_pocket(Pocket::DoubleZero)) ||
				(is_european && has_pocket(Pocket::DoubleZero))) {
				throw std::invalid_argument("Wheel pocket order does not match its European/American layout");
			}

			const WheelConfig& config = definition.config;
			const auto RequireConfig = [](bool condition, const char* message) {
				if (!condition) {
					throw std::invalid_argument(message);
				}
			};

			RequireConfig(std::isfinite(config.center_x_in_right_margin_fraction) &&
							  config.center_x_in_right_margin_fraction >= 0.0F &&
							  config.center_x_in_right_margin_fraction <= 1.0F,
				"Wheel configuration: center_x_in_right_margin_fraction must be between 0 and 1");
			RequireConfig(std::isfinite(config.center_y_in_window_fraction) &&
							  config.center_y_in_window_fraction >= 0.0F &&
							  config.center_y_in_window_fraction <= 1.0F,
				"Wheel configuration: center_y_in_window_fraction must be between 0 and 1");
			RequireConfig(IsPositiveFinite(config.diameter_in_right_margin_fraction) &&
							  config.diameter_in_right_margin_fraction <= 1.0F,
				"Wheel configuration: diameter_in_right_margin_fraction must be greater than 0 and at most 1");
			RequireConfig(std::isfinite(config.rotor_diameter_fraction) &&
							  config.rotor_diameter_fraction >= 0.0F &&
							  config.rotor_diameter_fraction <= 1.0F,
				"Wheel configuration: rotor_diameter_fraction must be between 0 and 1 (0 uses the source-image ratio)");
			RequireConfig(std::isfinite(config.rotor_offset_x_fraction),
				"Wheel configuration: rotor_offset_x_fraction must be finite");
			RequireConfig(std::isfinite(config.rotor_offset_y_fraction),
				"Wheel configuration: rotor_offset_y_fraction must be finite");
			RequireConfig(std::isfinite(config.ball_start_radius_fraction) &&
							  config.ball_start_radius_fraction > 0.0F &&
							  config.ball_start_radius_fraction <= 0.5F,
				"Wheel configuration: ball_start_radius_fraction must be greater than 0 and at most 0.5");
			RequireConfig(std::isfinite(config.ball_end_radius_fraction) &&
							  config.ball_end_radius_fraction >= 0.0F &&
							  config.ball_end_radius_fraction < config.ball_start_radius_fraction,
				"Wheel configuration: ball_end_radius_fraction must be nonnegative and less than ball_start_radius_fraction");
			RequireConfig(IsPositiveFinite(config.ball_size_fraction) &&
							  config.ball_size_fraction <= 1.0F,
				"Wheel configuration: ball_size_fraction must be greater than 0 and at most 1");
			RequireConfig(std::isfinite(config.zero_pocket_angle_degrees),
				"Wheel configuration: zero_pocket_angle_degrees must be finite");
			RequireConfig(std::isfinite(config.ball_start_angle_degrees),
				"Wheel configuration: ball_start_angle_degrees must be finite");
			RequireConfig(IsPositiveFinite(config.rotor_initial_speed),
				"Wheel configuration: rotor_initial_speed must be finite and greater than 0");
			RequireConfig(IsPositiveFinite(config.rotor_deceleration),
				"Wheel configuration: rotor_deceleration must be finite and greater than 0");
			RequireConfig(IsPositiveFinite(config.ball_initial_speed),
				"Wheel configuration: ball_initial_speed must be finite and greater than 0");
			RequireConfig(IsPositiveFinite(config.ball_deceleration),
				"Wheel configuration: ball_deceleration must be finite and greater than 0");
			RequireConfig(config.rotor_direction == -1.0F || config.rotor_direction == 1.0F,
				"Wheel configuration: rotor_direction must be -1 (counterclockwise) or +1 (clockwise)");
			RequireConfig(config.ball_direction == -1.0F || config.ball_direction == 1.0F,
				"Wheel configuration: ball_direction must be -1 (counterclockwise) or +1 (clockwise)");
			RequireConfig(config.debug_spin_number >= -1 && config.debug_spin_number <= (is_american ? 37 : 36),
				is_american ?
					"Wheel configuration: debug_spin_number must be -1 or between 0 and 37 for an American wheel" :
					"Wheel configuration: debug_spin_number must be -1 or between 0 and 36 for a European wheel");

			const float rotor_duration = config.rotor_initial_speed / config.rotor_deceleration;
			const float ball_duration = config.ball_initial_speed / config.ball_deceleration;
			const float rotor_travel = 0.5F * config.rotor_initial_speed * rotor_duration;
			const float ball_travel = 0.5F * config.ball_initial_speed * ball_duration;

			if (!std::isfinite(rotor_duration) ||
				!std::isfinite(ball_duration) ||
				!std::isfinite(rotor_travel) ||
				!std::isfinite(ball_travel) ||
				rotor_duration <= ball_duration) {
				throw std::invalid_argument(
					"Wheel configuration: spin durations must be finite and the rotor must stop after the ball");
			}
		}

		/**
		 * @brief Evaluates a quintic polynomial using Horner's method
		 * @param coefficients Polynomial coefficients ordered from constant to fifth degree
		 * @param progress Polynomial input value
		 * @return Evaluated polynomial value
		 */
		[[nodiscard]] float EvaluateQuintic(const std::array<float, 6>& coefficients,
			float progress) noexcept {
			float value = coefficients[5];
			for (int index = 4; index >= 0; --index) {
				value = value * progress + coefficients[static_cast<std::size_t>(index)];
			}
			return value;
		}
	} // namespace

	WheelDefinition WheelDefinition::DefaultFor(WheelLayout layout) {
		switch (layout) {
			case WheelLayout::European:
				return EuropeanBlack();
			case WheelLayout::American:
				return AmericanWood2();
			default:
				throw std::invalid_argument("Unsupported roulette wheel layout");
		}
	}

	WheelDefinition WheelDefinition::EuropeanBlack() {
		WheelDefinition definition;
		definition.skin = WheelSkin::EuropeanBlack;
		definition.rotor_path = "assets/wheels/european_black_rotor.png";
		definition.stator_path = "assets/wheels/european_black_stator.png";
		definition.pocket_order_clockwise.assign(
			european_pocket_order.begin(), european_pocket_order.end());
		definition.config.zero_pocket_angle_degrees = 188.1F;
		definition.config.ball_start_radius_fraction = 0.419F;
		definition.config.ball_end_radius_fraction = 0.22F;
		definition.config.ball_size_fraction = 0.025F;
		return definition;
	}

	WheelDefinition WheelDefinition::EuropeanSilver() {
		WheelDefinition definition;
		definition.skin = WheelSkin::EuropeanSilver;
		definition.rotor_path = "assets/wheels/european_silver_rotor.png";
		definition.stator_path = "assets/wheels/european_silver_stator.png";
		definition.pocket_order_clockwise.assign(
			european_pocket_order.begin(), european_pocket_order.end());
		definition.config.zero_pocket_angle_degrees = 269.9F;
		definition.config.ball_start_radius_fraction = 0.449F;
		definition.config.ball_end_radius_fraction = 0.242F;
		definition.config.ball_size_fraction = 0.025F;
		return definition;
	}

	WheelDefinition WheelDefinition::EuropeanWood() {
		WheelDefinition definition;
		definition.layout = WheelLayout::European;
		definition.skin = WheelSkin::EuropeanWood;
		definition.rotor_path = "assets/wheels/european_wood_rotor.png";
		definition.stator_path = "assets/wheels/european_wood_stator.png";
		definition.pocket_order_clockwise.assign(
			european_pocket_order.begin(), european_pocket_order.end());
		definition.config.zero_pocket_angle_degrees = 269.9F;
		definition.config.ball_end_radius_fraction = 0.285F;
		definition.config.ball_size_fraction = 0.028F;
		return definition;
	}

	WheelDefinition WheelDefinition::AmericanWood() {
		WheelDefinition definition;
		definition.layout = WheelLayout::American;
		definition.skin = WheelSkin::AmericanWood;
		definition.rotor_path = "assets/wheels/american_wood_rotor.png";
		definition.stator_path = "assets/wheels/american_wood_stator.png";
		definition.pocket_order_clockwise.assign(
			american_pocket_order.begin(), american_pocket_order.end());
		definition.config.zero_pocket_angle_degrees = 89.9F;
		return definition;
	}

	WheelDefinition WheelDefinition::AmericanWood2() {
		WheelDefinition definition;
		definition.layout = WheelLayout::American;
		definition.skin = WheelSkin::AmericanWood2;
		definition.rotor_path = "assets/wheels/american_wood_rotor_2.png";
		definition.stator_path = "assets/wheels/american_wood_stator_2.png";
		definition.pocket_order_clockwise.assign(
			american_pocket_order.begin(), american_pocket_order.end());
		definition.config.zero_pocket_angle_degrees = 72.2F;
		return definition;
	}

	WheelController::WheelController(VkPhysicalDevice physical_device, VkDevice device,
		VkCommandPool command_pool, VkQueue graphics_queue, SpritePipeline& sprite_pipeline,
		WheelDefinition definition) :
		_physical_device(physical_device),
		_device(device),
		_command_pool(command_pool),
		_graphics_queue(graphics_queue),
		_sprite_pipeline(sprite_pipeline) {
		SetWheel(std::move(definition));
	}

	void WheelController::SetWheel(WheelDefinition definition) {
		ValidateDefinition(definition);

		auto rotor_texture = std::make_unique<Texture>(_physical_device, _device,
			_command_pool, _graphics_queue, definition.rotor_path);
		auto stator_texture = std::make_unique<Texture>(_physical_device, _device,
			_command_pool, _graphics_queue, definition.stator_path);
		auto ball_texture = std::make_unique<Texture>(_physical_device, _device,
			_command_pool, _graphics_queue, "assets/icons/ball.png");
		auto rotor_sprite = std::make_unique<Sprite>(_device, _sprite_pipeline, *rotor_texture);
		auto stator_sprite = std::make_unique<Sprite>(_device, _sprite_pipeline, *stator_texture);
		auto ball_sprite = std::make_unique<Sprite>(_device, _sprite_pipeline, *ball_texture);

		_rotor_sprite = std::move(rotor_sprite);
		_stator_sprite = std::move(stator_sprite);
		_ball_sprite = std::move(ball_sprite);
		_rotor_texture = std::move(rotor_texture);
		_stator_texture = std::move(stator_texture);
		_ball_texture = std::move(ball_texture);
		_definition = std::move(definition);
		_default_config = _definition.config;

		_spinning = false;
		_laid_out = false;
		_ball_landed = false;

		ResetToStartPosition(_definition.config.ball_initially_visible);
	}

	void WheelController::SetConfig(WheelConfig config) {
		if (_spinning) {
			throw std::logic_error("Cannot change wheel configuration while a spin is active");
		}

		WheelDefinition candidate = _definition;
		candidate.config = config;
		ValidateDefinition(candidate);
		const bool ball_initial_visibility_changed =
			config.ball_initially_visible != _definition.config.ball_initially_visible;
		// clang-format off
		const bool ball_start_position_changed =
			config.ball_start_radius_fraction != _definition.config.ball_start_radius_fraction ||
			config.ball_start_angle_degrees != _definition.config.ball_start_angle_degrees;
		// clang-format on
		const bool reset_to_start_position = config.reset_to_start_position;
		config.reset_to_start_position = false;
		_definition.config = std::move(config);

		if (!_definition.config.ball_initially_visible && ball_initial_visibility_changed) {
			_ball_visible = false;
		} else if (_definition.config.ball_initially_visible &&
				   (ball_initial_visibility_changed || ball_start_position_changed)) {
			_ball_visible = true;
			_ball_radius_fraction = _definition.config.ball_start_radius_fraction;
			_ball_angle_radians = DegreesToRadians(
				_definition.config.ball_start_angle_degrees);
			UpdateBallPosition();
		}
		if (reset_to_start_position) {
			ResetToStartPosition(_definition.config.ball_initially_visible);
		}
	}

	void WheelController::ResetToStartPosition(bool ball_visible) noexcept {
		_spinning = false;
		_ball_landed = false;
		_rotor_angle_radians = 0.0F;
		_rotor_start_angle_radians = 0.0F;
		_rotor_sprite->SetRotation(0.0F);
		_ball_radius_fraction = _definition.config.ball_start_radius_fraction;
		_ball_angle_radians = DegreesToRadians(_definition.config.ball_start_angle_degrees);
		_ball_visible = ball_visible;
		UpdateBallPosition();
	}

	void WheelController::Layout(VkExtent2D extent, float right_margin_pixels) {
		if (extent.width == 0 || extent.height == 0 || !std::isfinite(right_margin_pixels)) {
			_laid_out = false;
			return;
		}

		_extent = extent;

		const float right_area_width = std::clamp(right_margin_pixels, 0.0F, static_cast<float>(extent.width));
		if (right_area_width <= 0.0F) {
			_laid_out = false;
			return;
		}

		const WheelConfig& config = _definition.config;
		_stator_diameter_px = std::min(right_area_width, static_cast<float>(extent.height)) *
							  config.diameter_in_right_margin_fraction;
		_center_x_px = static_cast<float>(extent.width) -
					   right_area_width *
					   config.center_x_in_right_margin_fraction;
		_center_y_px = static_cast<float>(extent.height) * config.center_y_in_window_fraction;

		_stator_sprite->SetDisplayHeight(_stator_diameter_px);

		const float rotor_diameter_fraction =
			config.rotor_diameter_fraction > 0.0F ?
				config.rotor_diameter_fraction :
				static_cast<float>(_rotor_texture->GetHeight()) / static_cast<float>(_stator_texture->GetHeight());

		_rotor_sprite->SetDisplayHeight(_stator_diameter_px * rotor_diameter_fraction);
		_ball_sprite->SetDisplayHeight(_stator_diameter_px * config.ball_size_fraction);

		_stator_sprite->SetCenter(_center_x_px, _center_y_px, extent);
		_rotor_sprite->SetCenter(
			_center_x_px + config.rotor_offset_x_fraction * _stator_diameter_px,
			_center_y_px + config.rotor_offset_y_fraction * _stator_diameter_px,
			extent);

		_laid_out = _stator_diameter_px > 0.0F;

		UpdateBallPosition();
	}

	void WheelController::Spin(int pocket_value) {
		if (pocket_value < 0 || pocket_value > std::to_underlying(Pocket::DoubleZero)) {
			throw std::invalid_argument("Roulette pocket value must be between 0 and 37");
		}

		Spin(static_cast<Pocket>(pocket_value));
	}

	void WheelController::Spin(Pocket pocket_id) {
		if (_spinning) {
			throw std::logic_error("Cannot start a wheel spin while another spin is active");
		}

		const auto& pocket_order = _definition.pocket_order_clockwise;
		const auto pocket = std::find(pocket_order.begin(), pocket_order.end(), pocket_id);

		if (pocket == pocket_order.end()) {
			throw std::invalid_argument("Requested pocket is not on the active wheel");
		}

		const std::size_t pocket_index = static_cast<std::size_t>(
			std::distance(pocket_order.begin(), pocket));

		const WheelConfig& config = _definition.config;
		_ball_angle_radians = DegreesToRadians(config.ball_start_angle_degrees);
		_ball_radius_fraction = config.ball_start_radius_fraction;
		_ball_landed = false;

		const float rotor_duration = config.rotor_initial_speed / config.rotor_deceleration;
		const float ball_duration = config.ball_initial_speed / config.ball_deceleration;

		const float rotor_travel_at_ball_landing =
			config.rotor_direction *
			(config.rotor_initial_speed *
				ball_duration -
				0.5F *
				config.rotor_deceleration *
				ball_duration *
				ball_duration);

		_rotor_start_angle_radians = _rotor_angle_radians;
		_rotor_duration_seconds = rotor_duration;
		_ball_duration_seconds = ball_duration;

		_pocket_angle_radians = DegreesToRadians(config.zero_pocket_angle_degrees) +
								static_cast<float>(pocket_index) *
								full_rotation /
								static_cast<float>(pocket_order.size());

		const float landing_angle = _rotor_start_angle_radians +
									rotor_travel_at_ball_landing +
									_pocket_angle_radians;

		float directed_travel = config.ball_direction * (landing_angle - _ball_angle_radians);
		directed_travel = std::fmod(directed_travel, full_rotation);

		if (directed_travel < 0.0F) {
			directed_travel += full_rotation;
		}

		const float baseline_travel =
			0.5F * config.ball_initial_speed * ball_duration;

		if (directed_travel < baseline_travel) {
			const float extra_turns = std::ceil(
				(baseline_travel - directed_travel) / full_rotation);
			directed_travel += extra_turns * full_rotation;
		}

		const float ball_target_angle = _ball_angle_radians +
										config.ball_direction *
										directed_travel;

		const float rotor_speed_at_landing =
			config.rotor_direction *
			(config.rotor_initial_speed - config.rotor_deceleration * ball_duration);

		const float rotor_acceleration = -config.rotor_direction * config.rotor_deceleration;
		const float duration_squared = ball_duration * ball_duration;
		const float start_velocity = config.ball_direction * config.ball_initial_speed;
		const float start_acceleration = -config.ball_direction * config.ball_deceleration;
		const float displacement = ball_target_angle - _ball_angle_radians;
		const float scaled_start_velocity = start_velocity * ball_duration;
		const float scaled_end_velocity = rotor_speed_at_landing * ball_duration;
		const float scaled_start_acceleration = start_acceleration * duration_squared;
		const float scaled_end_acceleration = rotor_acceleration * duration_squared;

		_ball_angle_coefficients = {
			_ball_angle_radians,
			scaled_start_velocity,
			0.5F * scaled_start_acceleration,
			cubic_weights.displacement *
				displacement +
				cubic_weights.start_velocity *
				scaled_start_velocity +
				cubic_weights.end_velocity *
				scaled_end_velocity +
				cubic_weights.start_acceleration *
				scaled_start_acceleration +
				cubic_weights.end_acceleration *
				scaled_end_acceleration,
			quartic_weights.displacement *
				displacement +
				quartic_weights.start_velocity *
				scaled_start_velocity +
				quartic_weights.end_velocity *
				scaled_end_velocity +
				quartic_weights.start_acceleration *
				scaled_start_acceleration +
				quartic_weights.end_acceleration *
				scaled_end_acceleration,
			quintic_weights.displacement *
				displacement +
				quintic_weights.start_velocity *
				scaled_start_velocity +
				quintic_weights.end_velocity *
				scaled_end_velocity +
				quintic_weights.start_acceleration *
				scaled_start_acceleration +
				quintic_weights.end_acceleration *
				scaled_end_acceleration
		};

		_spin_start_time = Clock::now();
		_spinning = true;

		Update(Clock::now());
	}

	void WheelController::Update(Clock::time_point now) {
		if (!_spinning) {
			return;
		}

		const float elapsed = std::max(0.0F, std::chrono::duration<float>(now - _spin_start_time).count());
		if (elapsed > 0.0F) {
			_ball_visible = true;
		}

		_rotor_angle_radians = RotorAngleAt(elapsed);
		_rotor_sprite->SetRotation(std::remainder(_rotor_angle_radians, full_rotation));

		if (elapsed < _ball_duration_seconds) {
			const float progress = elapsed / _ball_duration_seconds;
			_ball_angle_radians = EvaluateQuintic(_ball_angle_coefficients, progress);

			const float eased_progress =
				progress * progress * progress * (progress * (progress * 6.0F - 15.0F) + 10.0F);

			const WheelConfig& config = _definition.config;

			_ball_radius_fraction =
				config.ball_start_radius_fraction +
				(config.ball_end_radius_fraction - config.ball_start_radius_fraction) *
				eased_progress;
		} else {
			_ball_landed = true;
			_ball_angle_radians = _rotor_angle_radians + _pocket_angle_radians;
			_ball_radius_fraction = _definition.config.ball_end_radius_fraction;
		}

		UpdateBallPosition();

		if (elapsed >= _rotor_duration_seconds) {
			_rotor_angle_radians = std::remainder(_rotor_angle_radians, full_rotation);
			_rotor_sprite->SetRotation(_rotor_angle_radians);
			_ball_angle_radians = _rotor_angle_radians + _pocket_angle_radians;
			_ball_radius_fraction = _definition.config.ball_end_radius_fraction;
			_spinning = false;

			UpdateBallPosition();
		}
	}

	void WheelController::Record(VkCommandBuffer cmd, VkExtent2D extent) const {
		if (!_laid_out) {
			return;
		}

		_rotor_sprite->Record(cmd, extent);
		_stator_sprite->Record(cmd, extent);
		if (_ball_visible) {
			_ball_sprite->Record(cmd, extent);
		}
	}

	void WheelController::UpdateBallPosition() noexcept {
		if (!_laid_out) {
			return;
		}

		const float radius = _stator_diameter_px * _ball_radius_fraction;
		_ball_sprite->SetCenter(
			_center_x_px + radius * std::cos(_ball_angle_radians),
			_center_y_px + radius * std::sin(_ball_angle_radians),
			_extent);
	}

	float WheelController::RotorAngleAt(float elapsed_seconds) const noexcept {
		const float elapsed = std::clamp(elapsed_seconds, 0.0F, _rotor_duration_seconds);
		const WheelConfig& config = _definition.config;
		return _rotor_start_angle_radians +
			   config.rotor_direction *
			   (config.rotor_initial_speed * elapsed - 0.5F * config.rotor_deceleration * elapsed * elapsed);
	}
} // namespace roulette
