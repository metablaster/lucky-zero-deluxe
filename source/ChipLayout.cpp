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

#include "GameModel.hpp"
#include "miniaudio.h" // ma_engine, ma_engine_play_sound

#include <algorithm>   // std::clamp, std::max
#include <cmath>       // std::hypot, std::isfinite
#include <stdexcept>   // std::invalid_argument, std::out_of_range, std::runtime_error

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

	ChipLayout::ChipLayout(VulkanContext& context, SpriteDescriptor& descriptor, SpritePipeline& pipeline,
		BetValidateCallback bet_validator, ma_engine& audio_engine, float spacing, float drop_speed, float return_speed) :
		_audio_engine(audio_engine),
		_drop_speed(drop_speed),
		_return_speed(return_speed),
		_bet_validator(bet_validator) {
		if (!std::isfinite(_drop_speed) || _drop_speed <= 0.0F || !std::isfinite(_return_speed) || _return_speed <= 0.0F) {
			throw std::invalid_argument("Chip drift speeds must be positive and finite");
		}

		SetSpacing(spacing);

		for (std::size_t index = 0; index < _textures.size(); ++index) {
			_textures[index] = std::make_unique<Texture>(context, chip_paths[index]);
			_sprites[index] = std::make_unique<Sprite>(context.GetDevice(), descriptor, pipeline, *_textures[index]);
		}
	}

	void ChipLayout::SetSpacing(float spacing) noexcept {
		_spacing = std::max(0.0F, spacing);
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

	Sprite& ChipLayout::GetSprite(std::size_t index) {
		return *_sprites.at(index);
	}

	const Sprite& ChipLayout::GetSprite(std::size_t index) const {
		return *_sprites.at(index);
	}

	void ChipLayout::Record(VkCommandBuffer cmd, VkExtent2D extent) {
		for (const auto& sprite : _sprites) {
			sprite->Record(cmd, extent);
		}
	}

	void ChipLayout::StartDrift(std::size_t index, const Rect& start_bounds,
		const Rect& destination_bounds, std::optional<std::size_t> bet_index,
		VkExtent2D extent, DriftClock::time_point time_point) {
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
				if (animation->bet_index && _bet_validator(animation->index, *animation->bet_index, true)) {
					PlayChipPlaced();
					_placed_chips.push_back({ animation->index, *animation->bet_index });
				}
				animation = _drifting_chips.erase(animation);
			} else {
				++animation;
			}
		}
	}

	void ChipLayout::PlaceChip(std::size_t index, std::size_t bet_index) {
		if (index >= _sprites.size()) {
			throw std::out_of_range("Chip index is outside the palette");
		}

		if (_bet_validator(index, bet_index, true)) {
			PlayChipPlaced();
			_placed_chips.push_back({ index, bet_index });
		}
	}

	void ChipLayout::ClearTableChips() noexcept {
		_placed_chips.clear();
		// TODO: Chips drifting should return to bankroll
		_drifting_chips.clear();
	}

	std::size_t ChipLayout::ChipIndexToValue(std::size_t index) {
		switch (index) {
			case 0:
				return std::to_underlying(ChipDenomination::Chip1);
			case 1:
				return std::to_underlying(ChipDenomination::Chip5);
			case 2:
				return std::to_underlying(ChipDenomination::Chip25);
			case 3:
				return std::to_underlying(ChipDenomination::Chip50);
			case 4:
				return std::to_underlying(ChipDenomination::Chip100);
			default:
				std::unreachable();
		}
	}

	void ChipLayout::PlayChipPlaced() {
		std::filesystem::path path("assets/sounds/effects/chip.wav");

		if (std::filesystem::exists(path)) {
			const ma_result result = ma_engine_play_sound(&_audio_engine, path.c_str(), NULL);
			if (result != MA_SUCCESS) {
				throw std::runtime_error(ma_result_description(result));
			}

			return;
		}

		std::cerr << "Chip placement sound file not found: " << path << std::endl;
	}

	void ChipLayout::PlayChipsWin() {
		std::filesystem::path path("assets/sounds/effects/win.wav");

		if (std::filesystem::exists(path)) {
			const ma_result result = ma_engine_play_sound(&_audio_engine, path.c_str(), NULL);
			if (result != MA_SUCCESS) {
				throw std::runtime_error(ma_result_description(result));
			}

			return;
		}

		std::cerr << "Chip placement sound file not found: " << path << std::endl;
	}

	std::size_t ChipLayout::ResolveWinningBets(const GameModel& model, Pocket winning_pocket,
		const std::vector<BetSpot>& bet_spots, float display_height, VkExtent2D extent,
		DriftClock::time_point time_point, std::optional<std::size_t> dragged_chip_index,
		const Rect& dragged_chip_bounds) {
		if (extent.width == 0 || extent.height == 0) {
			throw std::invalid_argument("Cannot resolve wager chips with a zero-sized extent");
		}

		const std::size_t pocket_index = std::to_underlying(winning_pocket);
		if (pocket_index >= 38) {
			throw std::invalid_argument("Winning pocket is outside the roulette pocket range");
		}

		const auto is_winning_bet = [&](std::size_t bet_index) {
			if (bet_index >= bet_spots.size()) {
				throw std::runtime_error("Wager chip refers to a missing table bet spot");
			}

			return bet_spots[bet_index].pockets.test(pocket_index);
		};

		std::size_t winnings = 0;
		for (std::size_t index = 0; index < _placed_chips.size(); ++index) {
			const PlacedChip& chip = _placed_chips[index];
			if (!is_winning_bet(chip.bet_index)) {
				// Bankroll already reduced in BetValidateCallback
				continue;
			}

			winnings += model.CalculatePayout(bet_spots[chip.bet_index].type, ChipIndexToValue(chip.index));

			const BetSpot& spot = bet_spots[chip.bet_index];
			Sprite& sprite = *_sprites[chip.index];
			const Rect start_bounds =
				dragged_chip_index == index && dragged_chip_bounds.width > 0.0F ?
					dragged_chip_bounds :
					sprite.GetDisplayBoundsAt(
						spot.hit_bounds.x + spot.hit_bounds.width * 0.5F,
						spot.hit_bounds.y + spot.hit_bounds.height * 0.5F,
						display_height);
			StartDrift(chip.index, start_bounds, sprite.GetDisplayBounds(extent),
				std::nullopt, extent, time_point);
		}

		if (winnings > 0) {
			PlayChipsWin();
		}
		_placed_chips.clear();

		for (auto animation = _drifting_chips.begin(); animation != _drifting_chips.end();) {
			if (!animation->bet_index) {
				++animation;
				continue;
			}
			if (!is_winning_bet(*animation->bet_index)) {
				animation = _drifting_chips.erase(animation);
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
			++animation;
		}

		return winnings;
	}

	Rect ChipLayout::GetPlacedChipBounds(std::size_t chip_index, float display_height,
		const std::vector<Rect>& wager_bounds) const {
		const PlacedChip& chip = _placed_chips.at(chip_index);
		if (chip.bet_index >= wager_bounds.size()) {
			throw std::runtime_error("Placed chip wager is missing from the table layout");
		}

		const Rect& target = wager_bounds[chip.bet_index];
		return _sprites[chip.index]->GetDisplayBoundsAt(
			target.x + target.width * 0.5F,
			target.y + target.height * 0.5F,
			display_height);
	}

	std::size_t ChipLayout::GetPlacedChipIndex(std::size_t chip_index) const {
		return _placed_chips.at(chip_index).index;
	}

	void ChipLayout::StartPlacedChipDrift(std::size_t chip_index, const Rect& start_bounds,
		const Rect& destination_bounds, std::optional<std::size_t> bet_index,
		VkExtent2D extent, DriftClock::time_point time_point) {
		const PlacedChip chip = _placed_chips.at(chip_index);
		StartDrift(chip.index, start_bounds, destination_bounds, bet_index, extent, time_point);
		// Remove from the spot the chip came FROM, not the drop target
		if (_bet_validator(chip.index, chip.bet_index, false)) {
			_placed_chips.erase(_placed_chips.begin() + static_cast<std::ptrdiff_t>(chip_index));
		}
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
} // namespace roulette
