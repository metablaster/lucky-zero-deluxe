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

#include <algorithm>      // std::clamp, std::max
#include <cmath>          // std::hypot, std::isfinite
#include <stdexcept>      // std::invalid_argument, std::out_of_range, std::runtime_error

namespace roulette {
	namespace {
		constexpr const char* chip_paths[ChipLayout::chip_count] = {
			"assets/icons/Chip_1_96x96.png",
			"assets/icons/Chip_5_96x96.png",
			"assets/icons/Chip_25_96x96.png",
			"assets/icons/Chip_50_96x96.png",
			"assets/icons/Chip_100_96x96.png"
		};
	}

	ChipLayout::ChipLayout(VkPhysicalDevice physical_device, VkDevice device, VkCommandPool command_pool,
		VkQueue graphics_queue, VkRenderPass render_pass, VkPipelineCache pipeline_cache,
		float spacing, float drop_speed, float return_speed) :
		_drop_speed(drop_speed),
		_return_speed(return_speed) {
		if (!std::isfinite(_drop_speed) || _drop_speed <= 0.0F || !std::isfinite(_return_speed) || _return_speed <= 0.0F) {
			throw std::invalid_argument("Chip drift speeds must be positive and finite");
		}

		SetSpacing(spacing);

		for (std::size_t index = 0; index < _textures.size(); ++index) {
			_textures[index] = std::make_unique<Texture>(
				physical_device, device, command_pool, graphics_queue, chip_paths[index]);
			_renderers[index] = std::make_unique<ImageRenderer>(
				render_pass, pipeline_cache, *_textures[index]);
		}
	}

	void ChipLayout::SetSpacing(float spacing) noexcept {
		_spacing = std::max(0.0F, spacing);
	}

	void ChipLayout::Layout(float available_width, float available_height, float area_height,
		float display_height, VkExtent2D extent) {
		std::array<float, chip_count> display_widths{ };
		float total_width = _spacing * static_cast<float>(chip_count - 1);

		for (std::size_t index = 0; index < _renderers.size(); ++index) {
			const Texture& texture = *_textures[index];
			display_widths[index] = display_height *
									static_cast<float>(texture.GetWidth()) /
									static_cast<float>(texture.GetHeight());
			total_width += display_widths[index];
			_renderers[index]->SetDisplayHeight(display_height);
		}

		float left = (available_width - total_width) * 0.5F;
		const float center_y = available_height - area_height * 0.5F;

		for (std::size_t index = 0; index < _renderers.size(); ++index) {
			_renderers[index]->SetCenter(left + display_widths[index] * 0.5F, center_y, extent);
			left += display_widths[index] + _spacing;
		}
	}

	ImageRenderer& ChipLayout::GetRenderer(std::size_t index) {
		return *_renderers.at(index);
	}

	const ImageRenderer& ChipLayout::GetRenderer(std::size_t index) const {
		return *_renderers.at(index);
	}

	void ChipLayout::Record(VkCommandBuffer cmd, VkExtent2D extent) {
		for (const auto& renderer : _renderers) {
			renderer->Record(cmd, extent);
		}
	}

	void ChipLayout::StartDrift(std::size_t denomination, const Rect& start_bounds,
		const Rect& destination_bounds, std::optional<std::size_t> bet_index,
		VkExtent2D extent, DriftClock::time_point time_point) {
		if (denomination >= _renderers.size()) {
			throw std::out_of_range("Chip denomination index is outside the palette");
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

		_drifting_chips.push_back({ denomination,
			bet_index,
			time_point,
			distance / static_cast<double>(speed),
			start_x_ndc,
			start_y_ndc,
			start_x_ndc,
			start_y_ndc });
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
				const Rect home_bounds = _renderers[animation->denomination]->GetDisplayBounds(extent);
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
				if (animation->bet_index) {
					_placed_chips.push_back({ animation->denomination, *animation->bet_index });
				}
				animation = _drifting_chips.erase(animation);
			} else {
				++animation;
			}
		}
	}

	void ChipLayout::PlaceChip(std::size_t denomination, std::size_t bet_index) {
		if (denomination >= _renderers.size()) {
			throw std::out_of_range("Chip denomination index is outside the palette");
		}

		_placed_chips.push_back({ denomination, bet_index });
	}

	void ChipLayout::ClearTableChips() noexcept {
		_placed_chips.clear();
		_drifting_chips.clear();
	}

	std::optional<std::size_t> ChipLayout::FindPlacedChipAt(float x_px, float y_px,
		float display_height, const std::vector<Rect>& wager_bounds) const {
		for (std::size_t offset = _placed_chips.size(); offset > 0; --offset) {
			const std::size_t chip_index = offset - 1;
			const PlacedChip& chip = _placed_chips[chip_index];
			if (chip.bet_index >= wager_bounds.size()) {
				throw std::runtime_error("Placed chip wager is missing from the table layout");
			}

			const Rect& target = wager_bounds[chip.bet_index];
			const Rect bounds = _renderers[chip.denomination]->GetDisplayBoundsAt(
				target.x + target.width * 0.5F,
				target.y + target.height * 0.5F,
				display_height);
			if (bounds.contains(x_px, y_px)) {
				return chip_index;
			}
		}

		return std::nullopt;
	}

	std::size_t ChipLayout::GetPlacedChipDenomination(std::size_t chip_index) const {
		return _placed_chips.at(chip_index).denomination;
	}

	std::size_t ChipLayout::GetPlacedChipBetIndex(std::size_t chip_index) const {
		return _placed_chips.at(chip_index).bet_index;
	}

	void ChipLayout::StartPlacedChipDrift(std::size_t chip_index, const Rect& start_bounds,
		const Rect& destination_bounds, std::optional<std::size_t> bet_index,
		VkExtent2D extent, DriftClock::time_point time_point) {
		const PlacedChip chip = _placed_chips.at(chip_index);
		StartDrift(chip.denomination, start_bounds, destination_bounds, bet_index, extent, time_point);
		_placed_chips.erase(_placed_chips.begin() + static_cast<std::ptrdiff_t>(chip_index));
	}

	void ChipLayout::RecordCopies(VkCommandBuffer cmd, VkExtent2D extent, float display_height,
		const std::vector<Rect>& wager_bounds, std::optional<std::size_t> dragged_chip_index) {
		for (std::size_t chip_index = 0; chip_index < _placed_chips.size(); ++chip_index) {
			if (dragged_chip_index == chip_index) {
				continue;
			}

			const PlacedChip& chip = _placed_chips[chip_index];
			if (chip.bet_index >= wager_bounds.size()) {
				throw std::runtime_error("Placed chip wager is missing from the table layout");
			}

			const Rect& target = wager_bounds[chip.bet_index];
			ImageRenderer& renderer = *_renderers[chip.denomination];
			renderer.RecordAt(cmd, extent, renderer.GetDisplayBoundsAt(target.x + target.width * 0.5F, target.y + target.height * 0.5F, display_height));
		}

		for (const DriftingChip& chip : _drifting_chips) {
			const float center_x =
				(chip.current_x_ndc + 1.0F) * 0.5F * static_cast<float>(extent.width);
			const float center_y =
				(chip.current_y_ndc + 1.0F) * 0.5F * static_cast<float>(extent.height);
			ImageRenderer& renderer = *_renderers[chip.denomination];
			renderer.RecordAt(cmd, extent,
				renderer.GetDisplayBoundsAt(center_x, center_y, display_height));
		}
	}
} // namespace roulette
