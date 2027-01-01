/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file game.cpp
 * @brief Game class definition
 */

#include "pch.hpp"            // Precompiled header

#include "game.hpp"           // Main header

#include "VulkanRenderer.hpp" // VulkanRenderer
#include "bet.hpp"            // Bet
#include "window.hpp"         // Window

#include <miniaudio.h>        // ma_engine, ma_engine_play_sound

#include <algorithm>          // std::find_if, std::min
#include <cmath>              // std::isfinite
#include <iostream>           // std::cerr, std::endl
#include <optional>           // std::nullopt
#include <random>             // std::random_device, std::mt19937, std::uniform_int_distribution
#include <stdexcept>          // std::invalid_argument, std::runtime_error
#include <utility>            // std::move
#include <variant>            // std::get_if

namespace roulette {
	namespace {
		/**
		 * @brief Restricts chip bounds to the central area used for wager hit testing
		 * @param bounds Full chip bounds in framebuffer pixels
		 * @return Central hit-test bounds
		 */
		Rect GetChipHitBounds(const Rect& bounds) {
			constexpr float chip_hit_ratio = 0.6F;                   ///< Fraction of the chip bounds used for hit testing
			const float hit_width = bounds.width * chip_hit_ratio;   ///< Hit-test width in framebuffer pixels
			const float hit_height = bounds.height * chip_hit_ratio; ///< Hit-test height in framebuffer pixels
			return Rect{
				bounds.x + (bounds.width - hit_width) * 0.5F,
				bounds.y + (bounds.height - hit_height) * 0.5F,
				hit_width,
				hit_height
			};
		}
	} // namespace

	Game::Game(Window& window, VulkanRenderer& renderer, ma_engine& audio_engine) :
		_window(window),
		_audio_engine(audio_engine) {
		if (!std::isfinite(ChipLayout::default_drop_speed) ||
			ChipLayout::default_drop_speed <= 0.0F ||
			!std::isfinite(ChipLayout::default_return_speed) ||
			ChipLayout::default_return_speed <= 0.0F) {
			throw std::invalid_argument("Chip drift speeds must be positive and finite");
		}

		const auto& table_config = _table_layout.GetConfig();
		VulkanContext& context = renderer.GetContext();
		SpritePipeline& pipeline = renderer.GetSpritePipeline();
		SpriteDescriptor& descriptor = renderer.GetSpriteDescriptor();

		_wheel_controller.emplace(context, descriptor, pipeline,
			WheelDefinition::DefaultFor(table_config.double_zero ? WheelLayout::American : WheelLayout::European));

		_chip_layout.emplace(context, descriptor, pipeline,
			std::bind(&Game::OnPlaceRequested, this, std::placeholders::_1, std::placeholders::_2),
			std::bind(&Game::OnRemoveRequested, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3),
			std::bind(&Game::OnMoveRequested, this, std::placeholders::_1, std::placeholders::_2));

		_table_layout.Rebuild(0, 0); // TODO: It works, but is it correct?
		_model.MapIdsToBetSpots(_table_layout.GetBetSpots());
	}

	bool Game::IsSpinEnabled() const noexcept {
		return _model.GetTotalChipsPlaced() > 0 && !_wheel_controller->IsSpinning() && !_chip_layout->HasDriftingChips();
	}

	bool Game::IsUndoEnabled() const noexcept {
		return _model.CanUndo() && !_wheel_controller->IsSpinning() && !_chip_layout->HasDriftingChips();
	}

	bool Game::IsRedoEnabled() const noexcept {
		return _model.CanRedo() && !_wheel_controller->IsSpinning() && !_chip_layout->HasDriftingChips();
	}

	bool Game::IsRebetEnabled() const noexcept {
		return _model.CanRebet() && !_wheel_controller->IsSpinning() && !_chip_layout->HasDriftingChips();
	}

	bool Game::IsClearEnabled() const noexcept {
		return IsSpinEnabled();
	}

	void Game::SpinWheel() {
		_model.CapturePreviousRoundBets();

		int result = _wheel_controller->GetConfig().debug_spin_number;
		if (result == -1) {
			const int end = _table_layout.GetConfig().double_zero ? 37 : 36;
			static std::random_device random_device;
			static std::mt19937 generator(random_device());
			std::uniform_int_distribution<int> distribution(0, end);
			result = distribution(generator);
		}

#ifdef ROULETTE_DEBUG
		std::cout << "Spinning wheel to land on pocket " << result << std::endl;
#endif

		_wheel_controller->Spin(result);
		PlaySpinSound();

		_table_layout.SetWinningPocket(std::nullopt);
		_spin_result = static_cast<Pocket>(result);
		_winning_highlight_active = false;
		_wager_interaction_locked = true;
		_dragged_chip_index.reset();
		_dragged_placed_chip_index.reset();
		_dragged_chip_bounds = { };
		_sprite_controller.Reset(glfwGetMouseButton(_window.GetHandle(), GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
		_table_layout.SetHoveredBet(std::nullopt);
		_model.ClearUndo();
		_model.ClearRedo();
	}

	void Game::UndoBet() {
		auto cmd = _model.Undo();

		if (!cmd.has_value()) {
			return;
		}

		switch (cmd->action) {
			case GameModel::BetAction::Place:
				DriftPlacedChipToPalette(cmd->bet);
				break;
			case GameModel::BetAction::Remove:
				DriftPaletteChipToWager(cmd->bet);
				break;
			case GameModel::BetAction::Move:
				MoveChipOnTable({ cmd->bet.index, cmd->bet.bet_index }, cmd->from_index);
				break;
			default:
				std::unreachable();
		}
	}

	void Game::RedoBet() {
		auto cmd = _model.Redo();

		if (!cmd.has_value()) {
			return;
		}

		switch (cmd->action) {
			case GameModel::BetAction::Place:
				DriftPaletteChipToWager(cmd->bet);
				break;
			case GameModel::BetAction::Remove:
				DriftPlacedChipToPalette(cmd->bet);
				break;
			case GameModel::BetAction::Move:
				MoveChipOnTable({ cmd->bet.index, cmd->from_index }, cmd->bet.bet_index);
				break;
			default:
				std::unreachable();
		}
	}

	void Game::ClearBets() {
		_pending_rebet_bets.clear();
		static_cast<void>(_chip_layout->ClearDrifts());

		const std::vector<Bet> chips_to_return = _model.GetPlacedChips();
		_replaying_history = true;
		for (const Bet& bet : chips_to_return) {
			DriftPlacedChipToPalette(bet);
		}
		_model.ClearUndo();
		_model.ClearRedo();
		if (!_chip_layout->HasDriftingChips()) {
			_replaying_history = false;
		}

		_dragged_chip_index.reset();
		_dragged_placed_chip_index.reset();
		_dragged_chip_bounds = { };
		_sprite_controller.Reset();
		_table_layout.SetHoveredBet(std::nullopt);
		_wager_interaction_locked = _chip_layout->HasDriftingChips();
	}

	bool Game::Rebet() {
		if (_wheel_controller->IsSpinning() || _chip_layout->HasDriftingChips()) {
			return false;
		}

		const auto& previous_bets = _model.GetPreviousRoundBets();
		if (previous_bets.empty()) {
			return false;
		}

		std::size_t rebet_total = 0;
		for (const Bet& bet : previous_bets) {
			rebet_total += ChipIndexToValue(bet.index);
		}

		if (rebet_total > _model.GetBankroll() + _model.GetTotalChipsPlaced()) {
			return false;
		}

		const std::vector<Bet> bets_to_repeat = previous_bets;
		ClearBets();
		_pending_rebet_bets = bets_to_repeat;
		_wager_interaction_locked = true;
		return true;
	}

	void Game::SetTableLayout(LayoutConfig config) {
		_pending_table_layout = std::move(config);
	}

	void Game::SetWheelDefinition(WheelDefinition definition) {
		_pending_wheel_definition = std::move(definition);
	}

	bool Game::OnPlaceRequested(std::size_t chip_index, std::size_t bet_index) {
		const std::size_t value = ChipIndexToValue(chip_index);

		if (!CanPlaceChip(chip_index, bet_index)) {
			return false;
		}

		const auto& spot = _table_layout.GetBetSpots().at(bet_index);

		_model.UpdateBankroll(-value);
		_model.AddChipsToSpot(spot, value);
		_model.PlaceChip({ chip_index, bet_index }, !_replaying_history);
		PlayChipPlaced();

#ifdef ROULETTE_DEBUG
		std::cout << "Chip " << std::to_string(value) << " placed" << std::endl;
		std::cout << "Total bets " << std::to_string(_model.GetTotalChipsPlaced()) << std::endl;
		std::cout << "Total chips " << std::to_string(_model.GetPlacedChipCount()) << std::endl;
#endif
		return true;
	}

	void Game::OnRemoveRequested(std::size_t chip_index, std::size_t bet_index, std::size_t chip_id) {
		std::size_t value = ChipIndexToValue(chip_index);
		const auto& spot = _table_layout.GetBetSpots().at(bet_index);

		_model.UpdateBankroll(value);
		_model.RemoveChipsFromSpot(spot, value);
		_model.RemoveChip({ chip_index, bet_index }, chip_id, !_replaying_history);

#ifdef ROULETTE_DEBUG
		std::cout << "Chip " << std::to_string(value) << " removed" << std::endl;
		std::cout << "Total bets " << std::to_string(_model.GetTotalChipsPlaced()) << std::endl;
		std::cout << "Total chips " << std::to_string(_model.GetPlacedChipCount()) << std::endl;
#endif
	}

	bool Game::OnMoveRequested(const Bet& bet, std::size_t to_index) {
		if (bet.bet_index == to_index) {
			return true; // Dropped on the same spot, nothing to do
		}

		const BetSpot& source = _table_layout.GetBetSpots().at(bet.bet_index);
		const BetSpot& destination = _table_layout.GetBetSpots().at(to_index);
		const std::size_t value = ChipIndexToValue(bet.index);
		const std::size_t limit = _model.GetBetLimit(destination.type);
		const auto existing = _model.GetChipsPlacedAtSpot(destination);
		if (existing && *existing + value > limit) {
			_limit_tooltip_info = std::make_pair(
				ImVec2(destination.hit_bounds.x, destination.hit_bounds.y),
				"Maximum bet on this cell is " + std::to_string(limit));
			_limit_tooltip_expiry = TooltipClock::now() + _tooltip_duration;
			return false;
		}

		_model.RemoveChipsFromSpot(source, value);
		_model.AddChipsToSpot(destination, value);
		_model.MoveChip(bet, to_index, !_replaying_history);
		return true;
	}

	bool Game::CanPlaceChip(std::size_t chip_index, std::size_t to_index) {
		if (chip_index >= _chip_layout->GetSpriteCount()) {
			throw std::out_of_range("Chip index is outside the palette");
		}

		const std::size_t value = ChipIndexToValue(chip_index);
		const auto& spot = _table_layout.GetBetSpots().at(to_index);

		if (value > _model.GetBankroll()) {
			_limit_tooltip_info = std::make_pair(
				ImVec2(spot.hit_bounds.x, spot.hit_bounds.y),
				"Bankroll is too low to make this bet");
			_limit_tooltip_expiry = TooltipClock::now() + _tooltip_duration;
			return false;
		}

		auto limit = _model.GetBetLimit(spot.type);
		auto existing_chips = _model.GetChipsPlacedAtSpot(spot);
		if (existing_chips && *existing_chips + value > limit) {
			_limit_tooltip_info = std::make_pair(
				ImVec2(spot.hit_bounds.x, spot.hit_bounds.y),
				"Maximum bet on this cell is " + std::to_string(limit));
			_limit_tooltip_expiry = TooltipClock::now() + _tooltip_duration;
			return false;
		}

		auto total_chips = _model.GetTotalChipsPlaced();
		auto table_max = _model.GetTableMax();
		if (total_chips + value > table_max) {
			_limit_tooltip_info = std::make_pair(
				ImVec2(spot.hit_bounds.x, spot.hit_bounds.y),
				"Table limit exceeded: " + std::to_string(table_max));
			_limit_tooltip_expiry = TooltipClock::now() + _tooltip_duration;
			return false;
		}

		return true;
	}

	Rect Game::GetPlacedChipBounds(std::size_t chip_index, float display_height,
		const std::vector<Rect>& wager_bounds) const {
		const Bet& chip = _model.GetPlacedChips().at(chip_index);
		if (chip.bet_index >= wager_bounds.size()) {
			throw std::runtime_error("Placed chip wager is missing from the table layout");
		}

		const Rect& target = wager_bounds[chip.bet_index];
		// clang-format off
		return _chip_layout->GetSprite(chip.index).GetDisplayBoundsAt(
			target.x + target.width * 0.5F, target.y + target.height * 0.5F, display_height);
		// clang-format on
	}

	void Game::UpdateFrame(VkExtent2D extent) {
		_frame_extent = extent;
		ApplyPendingWheelDefinition();
		// TODO: Only if window size changed?
		_table_layout.Rebuild(static_cast<float>(extent.width), static_cast<float>(extent.height));

		const auto& bet_spots = _table_layout.GetBetSpots();
		_wager_bounds.clear();
		_wager_bounds.reserve(bet_spots.size());
		for (const BetSpot& bet_spot : bet_spots) {
			_wager_bounds.push_back(bet_spot.hit_bounds);
		}

		const auto one_pocket = std::find_if(_table_layout.GetCells().begin(),
			_table_layout.GetCells().end(), [](const TableCell& cell) {
			const auto* pocket = std::get_if<Pocket>(&cell.GetId());
			return pocket != nullptr && *pocket == Pocket::One;
		});

		if (one_pocket == _table_layout.GetCells().end()) {
			throw std::runtime_error("Roulette layout does not contain pocket 1");
		}

		const Rect& pocket_bounds = one_pocket->GetBounds();
		_chip_display_height = ChipLayout::chip_scale * std::min(pocket_bounds.width, pocket_bounds.height);

		_chip_layout->Layout(
			static_cast<float>(extent.width),
			static_cast<float>(extent.height),
			_table_layout.GetConfig().margin_bottom,
			_chip_display_height, extent);

		_wheel_controller->Layout(extent, _table_layout.GetConfig().margin_right);
		_wheel_controller->Update(WheelController::Clock::now());

		if (_spin_result && !_winning_highlight_active && _wheel_controller->HasBallLanded()) {
			PlaySpinResult(*_spin_result);
			_table_layout.SetWinningPocket(_spin_result);
			_winning_highlight_active = true;
		}

		if (_wager_interaction_locked || _chip_layout->HasDriftingChips()) {
			_table_layout.SetHoveredBet(std::nullopt);
		} else {
			UpdateChipDrag(extent);
		}

		const auto drift_time = ChipLayout::DriftClock::now();
		_chip_layout->AdvanceDrifts(drift_time, extent, _wager_bounds);
		if (_replaying_history && !_chip_layout->HasDriftingChips()) {
			_replaying_history = false;
		}

		if (!_pending_rebet_bets.empty() && !_chip_layout->HasDriftingChips()) {
			for (const Bet& bet : _pending_rebet_bets) {
				const BetSpot& spot = bet_spots.at(bet.bet_index);
				const Rect start_bounds = _chip_layout->GetSprite(bet.index).GetDisplayBounds(extent);
				_chip_layout->StartDrift(
					bet.index, bet.bet_index, start_bounds, spot.hit_bounds, extent, drift_time);
			}

			_pending_rebet_bets.clear();
		}

		if (_spin_result && _winning_highlight_active && _table_layout.IsWinningHighlightComplete()) {
			const std::size_t pocket_index = std::to_underlying(*_spin_result);
			if (pocket_index >= 38) {
				throw std::invalid_argument("Winning pocket is outside the roulette pocket range");
			}

			const auto is_winning_bet = [&](std::size_t bet_index) {
				if (bet_index >= bet_spots.size()) {
					throw std::runtime_error("Wager chip refers to a missing table bet spot");
				}

				return bet_spots[bet_index].pockets.test(pocket_index);
			};

			_last_spin_loses = 0;
			_last_net_winnings = 0;
			_last_spin_wining_bets = 0;
			std::vector<Bet> winning_bets;
			const auto& chips = _model.GetPlacedChips();
			for (std::size_t index = 0; index < chips.size(); ++index) {
				const Bet& chip = chips[index];
				const std::size_t chip_value = ChipIndexToValue(chip.index);
				if (is_winning_bet(chip.bet_index)) {
					winning_bets.push_back({ chip.index, chip.bet_index });
					_last_spin_wining_bets += chip_value;
					_last_net_winnings += _model.CalculatePayout(bet_spots[chip.bet_index].type, chip_value) - chip_value;
				} else {
					_last_spin_loses += chip_value;
				}
			}

			if (_last_net_winnings > 0) {
				_model.UpdateBankroll(_last_net_winnings + _last_spin_wining_bets);
				PlayChipsWin();
			}

			_chip_layout->DriftWinningBets(winning_bets, bet_spots, _chip_display_height,
				extent, drift_time, _dragged_placed_chip_index, _dragged_chip_bounds);

			// _chip_layout->DriftLosingBets();

			_dragged_chip_index.reset();
			_dragged_placed_chip_index.reset();
			_dragged_chip_bounds = { };
			_sprite_controller.Reset(glfwGetMouseButton(_window.GetHandle(), GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
			_table_layout.SetHoveredBet(std::nullopt);
			_table_layout.SetWinningPocket(std::nullopt);
			_spin_result.reset();
			_winning_highlight_active = false;

			_model.ClearPlacedChips();
			_model.ClearChipsBySpot();
		}

		if (_wager_interaction_locked && !_spin_result && !_chip_layout->HasDriftingChips()) {
			_wager_interaction_locked = false;
			_sprite_controller.Reset(glfwGetMouseButton(_window.GetHandle(), GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
		}
	}

	void Game::ApplyPendingTableLayout() {
		if (!_pending_table_layout) {
			return;
		}

		LayoutConfig config = std::move(*_pending_table_layout);
		_pending_table_layout.reset();

		if (_table_layout.SetConfig(config)) {
			ClearBets(); // Clear bets before variables reset

			// Wager spots are no longer valid
			_model.MapIdsToBetSpots(_table_layout.GetBetSpots());

			WheelLayout layout = _wheel_controller->GetLayout();
			if ((config.double_zero && layout == WheelLayout::European) ||
				(!config.double_zero && layout == WheelLayout::American)) {
				WheelDefinition definition =
					config.double_zero ?
						WheelDefinition::DefaultFor(WheelLayout::American) :
						WheelDefinition::DefaultFor(WheelLayout::European);
				_wheel_controller->SetWheel(std::move(definition));
			}

			_model.ClearUndo();
			_model.ClearRedo();
			ResetInteractionAndAnimations();
		}
	}

	void Game::ApplyPendingWheelDefinition() {
		if (!_pending_wheel_definition) {
			return;
		}

		WheelDefinition definition = std::move(*_pending_wheel_definition);
		_pending_wheel_definition.reset();

		const bool american_layout = definition.layout == WheelLayout::American;
		_wheel_controller->SetWheel(std::move(definition));

		auto table_config = _table_layout.GetConfig();
		if (table_config.double_zero != american_layout) {
			table_config.double_zero = american_layout;
			static_cast<void>(_table_layout.SetConfig(table_config));
			ClearBets(); // Clear bets before variables reset

			// Wager spots are no longer valid
			_model.MapIdsToBetSpots(_table_layout.GetBetSpots());
		}

		_model.ClearUndo();
		_model.ClearRedo();
		ResetInteractionAndAnimations();
	}

	void Game::ResetInteractionAndAnimations() {
		_spin_result.reset();
		_winning_highlight_active = false;
		_wager_interaction_locked = false;
		_table_layout.SetWinningPocket(std::nullopt);

		// TODO: Duplication of ClearBets()
		_dragged_chip_index.reset();
		_dragged_placed_chip_index.reset();
		_dragged_chip_bounds = { };
		_sprite_controller.Reset(glfwGetMouseButton(_window.GetHandle(), GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
		_replaying_history = false;
	}

	void Game::UpdateChipDrag(VkExtent2D extent) {
		double cursor_x_window = 0.0;
		double cursor_y_window = 0.0;
		glfwGetCursorPos(_window.GetHandle(), &cursor_x_window, &cursor_y_window);

		int window_width = 0;
		int window_height = 0;
		glfwGetWindowSize(_window.GetHandle(), &window_width, &window_height);
		const bool pressed = glfwGetMouseButton(_window.GetHandle(), GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;

		if (window_width == 0 || window_height == 0 || extent.width == 0 || extent.height == 0) {
			_dragged_chip_index.reset();
			_dragged_placed_chip_index.reset();
			_dragged_chip_bounds = { };
			_sprite_controller.Reset(pressed);
			_table_layout.SetHoveredBet(std::nullopt);
			return;
		}

		const float ndc_x = static_cast<float>(2.0 * cursor_x_window / window_width - 1.0);
		const float ndc_y = static_cast<float>(2.0 * cursor_y_window / window_height - 1.0);
		const float cursor_x = (ndc_x + 1.0F) * 0.5F * static_cast<float>(extent.width);
		const float cursor_y = (ndc_y + 1.0F) * 0.5F * static_cast<float>(extent.height);

		std::vector<SpriteTarget> targets;
		targets.reserve(ChipLayout::chip_count + _model.GetPlacedChipCount());
		for (std::size_t index = 0; index < ChipLayout::chip_count; ++index) {
			Sprite& sprite = _chip_layout->GetSprite(index);
			targets.push_back({ index, &sprite, sprite.GetDisplayBounds(extent), true, true, true });
		}
		for (std::size_t index = 0; index < _model.GetPlacedChipCount(); ++index) {
			const std::size_t denomination = _model.GetPlacedChipIndex(index);
			Sprite& sprite = _chip_layout->GetSprite(denomination);
			targets.push_back({ ChipLayout::chip_count + index, &sprite,
				GetPlacedChipBounds(index, _chip_display_height, _wager_bounds),
				true, true, true });
		}

		const SpriteControllerFrame interaction = _sprite_controller.Update(
			targets, cursor_x, cursor_y, pressed, ImGui::GetIO().WantCaptureMouse);
		const SpriteInteractionEvent* event = interaction.event ? &*interaction.event : nullptr;
		if (event && event->type == SpriteInteractionEvent::Type::Pressed) {
			if (event->target_id < ChipLayout::chip_count) {
				if (_selected_chip_index != event->target_id) {
					PlayChipSelected();
					_selected_chip_index = event->target_id;
				}
			}
			_drag_anchor_x =
				2.0F * (event->bounds.x + event->bounds.width * 0.5F) / static_cast<float>(extent.width) - 1.0F - ndc_x;
			_drag_anchor_y =
				2.0F * (event->bounds.y + event->bounds.height * 0.5F) / static_cast<float>(extent.height) - 1.0F - ndc_y;
		} else if (event && event->type == SpriteInteractionEvent::Type::DragStarted) {
			if (event->target_id < ChipLayout::chip_count) {
				_dragged_chip_index = event->target_id;
			} else {
				_dragged_placed_chip_index = event->target_id - ChipLayout::chip_count;
			}
		}

		std::optional<std::size_t> hovered_bet;
		if (_dragged_chip_index || _dragged_placed_chip_index) {
			const std::size_t denomination =
				_dragged_placed_chip_index ?
					_model.GetPlacedChipIndex(*_dragged_placed_chip_index) :
					*_dragged_chip_index;
			Sprite& sprite = _chip_layout->GetSprite(denomination);
			const float center_x = cursor_x + _drag_anchor_x * 0.5F * static_cast<float>(extent.width);
			const float center_y = cursor_y + _drag_anchor_y * 0.5F * static_cast<float>(extent.height);
			_dragged_chip_bounds = sprite.GetDisplayBoundsAt(
				center_x, center_y, _chip_display_height);
			hovered_bet = _table_layout.BetSpotAt(GetChipHitBounds(_dragged_chip_bounds));

			if (event && event->type == SpriteInteractionEvent::Type::DragReleased) {
				const Rect destination_bounds =
					hovered_bet ?
						_table_layout.GetBetSpots()[*hovered_bet].hit_bounds :
						sprite.GetDisplayBounds(extent);
				if (_dragged_placed_chip_index) {
					// Drag drop already placed chip (either to another spot or back to palette)
					const Rect source_bounds = GetPlacedChipBounds(
						*_dragged_placed_chip_index, _chip_display_height, _wager_bounds);
					_chip_layout->StartPlacedChipDrift(
						*_dragged_placed_chip_index, hovered_bet, source_bounds, _dragged_chip_bounds,
						destination_bounds, _model, extent, ChipLayout::DriftClock::now());
					_dragged_placed_chip_index.reset();
				} else {
					if (hovered_bet && !CanPlaceChip(*_dragged_chip_index, *hovered_bet)) {
						hovered_bet.reset();
					}
					// Drag drop from palette
					_chip_layout->StartDrift(
						*_dragged_chip_index, hovered_bet, _dragged_chip_bounds,
						destination_bounds, extent, ChipLayout::DriftClock::now());
					_dragged_chip_index.reset();
				}
				_dragged_chip_bounds = { };
			}
		}

		const bool drag_released = event && event->type == SpriteInteractionEvent::Type::DragReleased;
		const bool clicked_placed_chip =
			event &&
			event->type == SpriteInteractionEvent::Type::Clicked &&
			event->target_id >= ChipLayout::chip_count;

		// Placement by clicking
		if (!_dragged_chip_index &&
			!_dragged_placed_chip_index &&
			!drag_released &&
			!interaction.target_active &&
			_selected_chip_index &&
			!ImGui::GetIO().WantCaptureMouse) {
			hovered_bet = _table_layout.BetSpotAt(cursor_x, cursor_y);
			if (((interaction.just_pressed && event == nullptr) || clicked_placed_chip) && hovered_bet) {
				static_cast<void>(OnPlaceRequested(*_selected_chip_index, *hovered_bet));
			}
		} else if (!_dragged_chip_index && !_dragged_placed_chip_index && !drag_released) {
			hovered_bet.reset();
		}

		_table_layout.SetHoveredBet(hovered_bet);
	}

	void Game::DriftPlacedChipToPalette(const Bet& bet) {
		const auto& chips = _model.GetPlacedChips();
		const auto found = std::find_if(chips.rbegin(), chips.rend(), [&bet](const Bet& chip) {
			return chip.index == bet.index && chip.bet_index == bet.bet_index;
		});
		if (found == chips.rend()) {
			throw std::logic_error("Chip to return is not placed on the table");
		}

		const std::size_t chip_id = static_cast<std::size_t>(std::distance(chips.begin(), found.base())) - 1;

		// Bounds must be read before the chip leaves the model
		const Rect start_bounds = GetPlacedChipBounds(chip_id, _chip_display_height, _wager_bounds);
		const Rect destination_bounds = _chip_layout->GetSprite(bet.index).GetDisplayBounds(_frame_extent);

		_replaying_history = true;
		OnRemoveRequested(bet.index, bet.bet_index, chip_id);

		_chip_layout->StartDrift(bet.index, std::nullopt, start_bounds, destination_bounds,
			_frame_extent, ChipLayout::DriftClock::now());
	}

	void Game::DriftPaletteChipToWager(const Bet& bet) {
		const BetSpot& spot = _table_layout.GetBetSpots().at(bet.bet_index);
		const Rect start_bounds = _chip_layout->GetSprite(bet.index).GetDisplayBounds(_frame_extent);

		_replaying_history = true;
		if (!OnPlaceRequested(bet.index, bet.bet_index)) {
			_replaying_history = false;
			return;
		}

		_wager_interaction_locked = true;
		const std::size_t chip_id = _model.GetPlacedChipCount() - 1;
		_chip_layout->StartDrift(bet.index, bet.bet_index, start_bounds, spot.hit_bounds,
			_frame_extent, ChipLayout::DriftClock::now(), chip_id);
	}

	void Game::MoveChipOnTable(const Bet& bet, std::size_t to_index) {
		const auto& chips = _model.GetPlacedChips();
		const auto found = std::find_if(chips.rbegin(), chips.rend(), [&](const Bet& chip) {
			return chip.index == bet.index && chip.bet_index == bet.bet_index;
		});
		if (found == chips.rend()) {
			throw std::logic_error("Chip to move is not placed on the source spot");
		}

		const std::size_t chip_id = static_cast<std::size_t>(std::distance(chips.begin(), found.base())) - 1;
		const Rect start_bounds = GetPlacedChipBounds(chip_id, _chip_display_height, _wager_bounds);
		const Rect destination_bounds = _table_layout.GetBetSpots().at(to_index).hit_bounds;

		_replaying_history = true;
		if (!OnMoveRequested(bet, to_index)) {
			_replaying_history = false;
			return;
		}

		_wager_interaction_locked = true;
		_chip_layout->StartDrift(bet.index, to_index, start_bounds, destination_bounds,
			_frame_extent, ChipLayout::DriftClock::now(), chip_id);
	}

	void Game::PlaySpinResult(Pocket pocket) {
		std::filesystem::path path("assets/sounds/numbers/");
		audio_settings.use_male_narator ? path.append("male/") : path.append("female/");
		path.append(std::to_string(std::to_underlying(pocket)) + ".wav");

		PlaySound(path);
	}

	void Game::PlaySpinSound() {
		PlaySound("assets/sounds/effects/spin.wav");
	}

	void Game::PlayChipSelected() {
		PlaySound("assets/sounds/effects/choose.wav");
	}

	void Game::PlayChipPlaced() {
		PlaySound("assets/sounds/effects/chip.wav");
	}

	void Game::PlayChipsWin() {
		PlaySound("assets/sounds/effects/win.wav");
	}

	void Game::PlaySound(std::filesystem::path path) {
		if (std::filesystem::exists(path)) {
			const ma_result result = ma_engine_play_sound(&_audio_engine, path.c_str(), NULL);
			if (result != MA_SUCCESS) {
				throw std::runtime_error(ma_result_description(result));
			}
		} else {
			throw std::runtime_error("Audio file not found: " + path.string());
		}
	}
} // namespace roulette
