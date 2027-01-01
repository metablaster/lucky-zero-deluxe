/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file ChipLayout.cpp
 * @brief ChipLayout class definition
 */

#include "pch.hpp"        // Precompiled header

#include "ChipLayout.hpp" // Main header

#include "GameModel.hpp"  // GameModel

#include <algorithm>      // std::clamp, std::max
#include <cmath>          // std::hypot, std::isfinite
#include <optional>       // std::nullopt
#include <stdexcept>      // std::invalid_argument, std::out_of_range, std::runtime_error

namespace roulette {
	namespace {
		/** Array of paths to chip texture files */
		constexpr const char* chip_paths[ChipLayout::chip_count] = {
			"assets/icons/Chip_1_96x96.png",
			"assets/icons/Chip_5_96x96.png",
			"assets/icons/Chip_25_96x96.png",
			"assets/icons/Chip_50_96x96.png",
			"assets/icons/Chip_100_96x96.png"
		};
	} // namespace

	ChipLayout::ChipLayout(VulkanContext& context, SpriteDescriptor& descriptor, SpritePipeline& pipeline,
		BetPlacedCallback bet_placed_callback, BetRemovedCallback bet_removed_callback, BetMovedCallback bet_moved_callback) :
		OnPlaceRequested(bet_placed_callback),
		OnRemoveRequested(bet_removed_callback),
		OnMoveRequested(bet_moved_callback) {
		if (!std::isfinite(_drop_speed) || _drop_speed <= 0.0F || !std::isfinite(_return_speed) || _return_speed <= 0.0F) {
			throw std::invalid_argument("Chip drift speeds must be positive and finite");
		}

		SetSpacing(default_spacing);
		SetDropSpeed(default_drop_speed);
		SetReturnSpeed(default_return_speed);

		for (std::size_t index = 0; index < _textures.size(); ++index) {
			_textures[index] = std::make_unique<Texture>(context, chip_paths[index]);
			_sprites[index] = std::make_unique<Sprite>(context.GetDevice(), descriptor, pipeline, *_textures[index]);
		}
	}

	void ChipLayout::Layout(float available_width, float available_height, float area_height,
		float display_height, VkExtent2D extent) {
		std::array<float, chip_count> display_widths{ };
		float total_width = _spacing * static_cast<float>(chip_count - 1);

		for (std::size_t index = 0; index < _sprites.size(); ++index) {
			const Texture& texture = *_textures[index];
			display_widths[index] = display_height *
									static_cast<float>(texture.GetWidth()) /
									static_cast<float>(texture.GetHeight());
			total_width += display_widths[index];
			_sprites[index]->SetDisplayHeight(display_height);
		}

		float left = (available_width - total_width) * 0.5F;
		const float center_y = available_height - area_height * 0.5F;

		for (std::size_t index = 0; index < _sprites.size(); ++index) {
			_sprites[index]->SetCenter(left + display_widths[index] * 0.5F, center_y, extent);
			left += display_widths[index] + _spacing;
		}
	}

	void ChipLayout::Record(VkCommandBuffer cmd, VkExtent2D extent) {
		for (const auto& sprite : _sprites) {
			sprite->Record(cmd, extent);
		}
	}

	void ChipLayout::RecordChips(VkCommandBuffer cmd, VkExtent2D extent, float display_height,
		const std::vector<Rect>& wager_bounds, const GameModel& model,
		std::optional<std::size_t> dragged_chip_index) {
		const auto& chips = model.GetPlacedChips();

		for (std::size_t chip_index = 0; chip_index < chips.size(); ++chip_index) {
			const bool is_drifting = std::any_of(_drifting_chips.begin(), _drifting_chips.end(),
				[chip_index](const DriftingChip& chip) {
					return chip.placed_chip_index == chip_index;
				});

			if (dragged_chip_index == chip_index || is_drifting) {
				continue;
			}

			const Bet& chip = chips[chip_index];
			if (chip.bet_index >= wager_bounds.size()) {
				throw std::runtime_error("Placed chip wager is missing from the table layout");
			}

			const Rect& target = wager_bounds[chip.bet_index];
			Sprite& sprite = *_sprites[chip.index];
			sprite.RecordAt(cmd, extent, sprite.GetDisplayBoundsAt(target.x + target.width * 0.5F, target.y + target.height * 0.5F, display_height));
		}

		for (const DriftingChip& chip : _drifting_chips) {
			const float center_x =
				(chip.current_x_ndc + 1.0F) * 0.5F * static_cast<float>(extent.width);
			const float center_y =
				(chip.current_y_ndc + 1.0F) * 0.5F * static_cast<float>(extent.height);
			Sprite& sprite = *_sprites[chip.index];
			sprite.RecordAt(cmd, extent,
				sprite.GetDisplayBoundsAt(center_x, center_y, display_height));
		}
	}

	void ChipLayout::StartDrift(std::size_t index, std::optional<std::size_t> bet_index,
		const Rect& start_bounds, const Rect& destination_bounds,
		VkExtent2D extent, DriftClock::time_point time_point,
		std::optional<std::size_t> placed_chip_index) {
		if (index >= _sprites.size()) {
			throw std::out_of_range("Chip index is outside the palette");
		}
		if (extent.width == 0 || extent.height == 0) {
			throw std::invalid_argument("Cannot animate a chip with a zero-sized extent");
		}

		const float start_x = start_bounds.x + start_bounds.width * 0.5F;
		const float start_y = start_bounds.y + start_bounds.height * 0.5F;
		const float destination_x = destination_bounds.x + destination_bounds.width * 0.5F;
		const float destination_y = destination_bounds.y + destination_bounds.height * 0.5F;
		const double distance = std::hypot(destination_x - start_x, destination_y - start_y);
		const float speed = bet_index ? _drop_speed : _return_speed;
		const float start_x_ndc = 2.0F * start_x / static_cast<float>(extent.width) - 1.0F;
		const float start_y_ndc = 2.0F * start_y / static_cast<float>(extent.height) - 1.0F;

		_drifting_chips.push_back({ index,
			bet_index,
			placed_chip_index,
			time_point,
			distance / static_cast<double>(speed),
			start_x_ndc,
			start_y_ndc,
			start_x_ndc,
			start_y_ndc });
	}

	void ChipLayout::StartPlacedChipDrift(std::size_t chip_index, std::optional<std::size_t> bet_index,
		const Rect& source_bounds, const Rect& start_bounds, const Rect& destination_bounds,
		const GameModel& model, VkExtent2D extent, DriftClock::time_point time_point) {
		const auto& chips = model.GetPlacedChips();
		const Bet chip = chips.at(chip_index);
		if (!bet_index) {
			OnRemoveRequested(chip.index, chip.bet_index, chip_index);
			StartDrift(chip.index, std::nullopt, start_bounds, destination_bounds, extent, time_point);
			return;
		}

		if (OnMoveRequested(chip, *bet_index)) {
			StartDrift(chip.index, bet_index, start_bounds, destination_bounds, extent, time_point, chip_index);
			return;
		}

		StartDrift(chip.index, chip.bet_index, start_bounds, source_bounds, extent, time_point, chip_index);
	}

	void ChipLayout::AdvanceDrifts(
		DriftClock::time_point time_point, VkExtent2D extent, const std::vector<Rect>& wager_bounds) {
		if (extent.width == 0 || extent.height == 0) {
			return;
		}

		for (auto animation = _drifting_chips.begin(); animation != _drifting_chips.end();) {
			float destination_x = 0.0F;
			float destination_y = 0.0F;
			if (animation->bet_index) {
				if (*animation->bet_index >= wager_bounds.size()) {
					throw std::runtime_error("Animated chip wager is missing from the table layout");
				}

				const Rect& target = wager_bounds[*animation->bet_index];
				destination_x = target.x + target.width * 0.5F;
				destination_y = target.y + target.height * 0.5F;
			} else {
				const Rect home_bounds = _sprites[animation->index]->GetDisplayBounds(extent);
				destination_x = home_bounds.x + home_bounds.width * 0.5F;
				destination_y = home_bounds.y + home_bounds.height * 0.5F;
			}

			const float destination_x_ndc =
				2.0F * destination_x / static_cast<float>(extent.width) - 1.0F;
			const float destination_y_ndc =
				2.0F * destination_y / static_cast<float>(extent.height) - 1.0F;
			const double elapsed = std::max(0.0,
				std::chrono::duration<double>(time_point - animation->started_at).count());
			const float progress = animation->duration_seconds <= 0.0 ?
									   1.0F :
									   static_cast<float>(std::clamp(elapsed / animation->duration_seconds, 0.0, 1.0));

			animation->current_x_ndc =
				animation->start_x_ndc + (destination_x_ndc - animation->start_x_ndc) * progress;
			animation->current_y_ndc =
				animation->start_y_ndc + (destination_y_ndc - animation->start_y_ndc) * progress;

			if (progress >= 1.0F) {
				if (animation->bet_index && !animation->placed_chip_index) {
					OnPlaceRequested(animation->index, *animation->bet_index);
				}
				animation = _drifting_chips.erase(animation);
			} else {
				++animation;
			}
		}
	}

	void ChipLayout::DriftWinningBets(
		const std::vector<roulette::Bet>& bets, const std::vector<BetSpot>& bet_spots,
		float display_height, VkExtent2D extent, DriftClock::time_point time_point,
		std::optional<std::size_t> dragged_chip_index, const Rect& dragged_chip_bounds) {
		if (extent.width == 0 || extent.height == 0) {
			throw std::invalid_argument("Cannot resolve wager chips with a zero-sized extent");
		}

		for (std::size_t index = 0; index < bets.size(); ++index) {
			const Bet& chip = bets[index];
			const BetSpot& spot = bet_spots[chip.bet_index];
			Sprite& sprite = *_sprites[chip.index];
			const Rect start_bounds =
				dragged_chip_index == index && dragged_chip_bounds.width > 0.0F ?
					dragged_chip_bounds :
					sprite.GetDisplayBoundsAt(
						spot.hit_bounds.x + spot.hit_bounds.width * 0.5F,
						spot.hit_bounds.y + spot.hit_bounds.height * 0.5F,
						display_height);
			StartDrift(chip.index, std::nullopt, start_bounds, sprite.GetDisplayBounds(extent), extent, time_point);
		}

		for (auto animation = _drifting_chips.begin(); animation != _drifting_chips.end(); ++animation) {
			if (!animation->bet_index) {
				continue;
			}

			const Rect home_bounds = _sprites[animation->index]->GetDisplayBounds(extent);
			const float current_x =
				(animation->current_x_ndc + 1.0F) * 0.5F * static_cast<float>(extent.width);
			const float current_y =
				(animation->current_y_ndc + 1.0F) * 0.5F * static_cast<float>(extent.height);
			const float home_x = home_bounds.x + home_bounds.width * 0.5F;
			const float home_y = home_bounds.y + home_bounds.height * 0.5F;

			animation->bet_index.reset();
			animation->started_at = time_point;
			animation->duration_seconds =
				std::hypot(home_x - current_x, home_y - current_y) /
				static_cast<double>(_return_speed);
			animation->start_x_ndc =
				2.0F * current_x / static_cast<float>(extent.width) - 1.0F;
			animation->start_y_ndc =
				2.0F * current_y / static_cast<float>(extent.height) - 1.0F;
			animation->current_x_ndc = animation->start_x_ndc;
			animation->current_y_ndc = animation->start_y_ndc;
		}
	}

	void ChipLayout::DriftLosingBets() {
		// TODO: Drift loosing chips to chipstack
	}

	std::size_t ChipLayout::ClearDrifts() noexcept {
		std::size_t total = 0;
		for (const auto& chip : _drifting_chips) {
			total += ChipIndexToValue(chip.index);
		}

		_drifting_chips.clear();
		return total;
	}

	Sprite& ChipLayout::GetSprite(std::size_t index) {
		return *_sprites.at(index);
	}

	const Sprite& ChipLayout::GetSprite(std::size_t index) const {
		return *_sprites.at(index);
	}
} // namespace roulette
