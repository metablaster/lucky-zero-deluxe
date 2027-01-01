/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file GameModel.cpp
 * @brief GameModel class definition
 */

#include "pch.hpp"       // Precompiled header

#include "GameModel.hpp" // Main header

#include <algorithm>     // std::find_if
#include <iostream>      // std::cout, std::endl
#include <limits>        // std::numeric_limits
#include <stdexcept>     // std::invalid_argument

namespace roulette {
	GameModel::GameModel() :
		_bankroll(_max_buy_in),
		_bet_limits{
			{ BetType::Straight, 40 },
			{ BetType::Split, 80 },
			{ BetType::Corner, 160 },
			{ BetType::Street, 120 },
			{ BetType::SixLine, 240 },
			{ BetType::Trio, 120 },
			{ BetType::Basket, 240 },
			{ BetType::Dozen, 480 },
			{ BetType::Column, 480 },
			{ BetType::EvenMoney, 800 } // 80% of table max
		},
		_payouts{
			{ BetType::Straight, 35 },
			{ BetType::Split, 17 },
			{ BetType::Corner, 8 },
			{ BetType::Street, 11 },
			{ BetType::SixLine, 5 },
			{ BetType::Trio, 11 },
			{ BetType::Basket, 6 },
			{ BetType::Dozen, 2 },
			{ BetType::Column, 2 },
			{ BetType::EvenMoney, 1 }
		} {
	}

	void GameModel::UpdateBankroll(long delta) {
		if (delta == 0) {
			return;
		}

#ifdef ROULETTE_DEBUG
		std::cout << "Updating bankroll by " << std::to_string(delta) << std::endl;
#endif

		if (delta > 0) {
			const auto amount = static_cast<std::size_t>(delta);
			static constexpr auto max = std::numeric_limits<std::size_t>::max();
			const auto available = max - _bankroll;

			if (amount > available) {
				const auto lost = amount - available;
				std::cout << "Bankroll limit reached " << lost << " will be lost" << std::endl;
				_bankroll = max;
				return;
			}

			_bankroll += amount;
			return;
		}

		// Avoid directly negating delta, which could overflow for LONG_MIN
		const auto amount = static_cast<std::size_t>(-(delta + 1)) + 1;

		if (amount > _bankroll) {
			throw std::invalid_argument("Cannot reduce bankroll below zero");
		}

		_bankroll -= amount;
	}

	std::size_t GameModel::GetBetLimit(BetType bet) const {
		auto iter = _bet_limits.find(bet);

		if (iter != _bet_limits.end()) {
			return iter->second;
		}

		throw std::invalid_argument("Invalid bet type");
	}

	std::size_t GameModel::GetPayout(BetType bet) const {
		auto iter = _payouts.find(bet);

		if (iter != _payouts.end()) {
			return iter->second;
		}

		throw std::invalid_argument("Invalid bet type");
	}

	std::size_t GameModel::CalculatePayout(BetType bet, std::size_t amount) const {
		const std::size_t payout = GetPayout(bet) * amount + amount;

#ifdef ROULETTE_DEBUG
		std::cout << "Won " << std::to_string(payout) << " chips" << std::endl;
#endif

		return payout;
	}

	GameModel::BetSpotId GameModel::GetBetSpotId(const std::bitset<38>& pockets) {
		// Every BetSpot covers unique set of pockets
		return pockets.to_ullong();
	}

	void GameModel::MapIdsToBetSpots(const std::vector<BetSpot>& bet_spots) {
		if (bet_spots.empty()) {
			throw std::invalid_argument("Bet spots are empty");
		}

		if (!_chips_by_spot.empty()) {
			throw std::logic_error("Attempt to map ID's to bet spots on non empty container");
		}

		for (const auto& spot : bet_spots) {
			_chips_by_spot.emplace(GetBetSpotId(spot.pockets), 0);
		}
	}

	void GameModel::AddChipsToSpot(const BetSpot& spot, std::size_t amount) {
		_chips_by_spot.at(GetBetSpotId(spot.pockets)) += amount;
		_total_bet += amount;
	}

	void GameModel::RemoveChipsFromSpot(const BetSpot& spot, std::size_t amount) {
		auto& chips = _chips_by_spot.at(GetBetSpotId(spot.pockets));

		if (amount > chips) {
			throw std::runtime_error("Attempt to remove more chips from bet spot than what a spot currently contains");
		}

		chips -= amount;
		_total_bet -= amount;
	}

	std::optional<std::size_t> GameModel::GetChipsPlacedAtSpot(const BetSpot& spot) {
		const auto id = GetBetSpotId(spot.pockets);

		if (_chips_by_spot.contains(id)) {
			return _chips_by_spot.at(id);
		}

		return std::nullopt;
	}

	std::size_t GameModel::GetTotalChipsPlaced() const noexcept {
		std::size_t total = 0;

		for (const auto& [id, amount] : _chips_by_spot) {
			total += amount;
		}

		return total;
	}

	void GameModel::ClearChipsBySpot() {
		std::ranges::fill(_chips_by_spot | std::views::values, 0);
		_total_bet = 0;
	}

	void GameModel::PlaceChip(const Bet& bet, bool record_history) {
		_placed_chips.push_back(bet);
		if (record_history) {
			_undo.push_back({ BetAction::Place, bet });
			_redo.clear();
		}
	}

	void GameModel::RemoveChip(const Bet& bet, std::size_t chip_id, bool record_history) {
		_placed_chips.erase(_placed_chips.begin() + static_cast<std::ptrdiff_t>(chip_id));
		if (record_history) {
			_undo.push_back({ BetAction::Remove, bet });
			_redo.clear();
		}
	}

	void GameModel::MoveChip(const Bet& bet, std::size_t to_index, bool record_history) {
		const auto found = std::find_if(_placed_chips.rbegin(), _placed_chips.rend(), [&bet](const Bet& chip) {
			return chip.index == bet.index && chip.bet_index == bet.bet_index;
		});
		if (found == _placed_chips.rend()) {
			throw std::logic_error("Chip to move is not placed on the source spot");
		}

		found->bet_index = to_index;
		if (record_history) {
			_undo.push_back({ BetAction::Move, { bet.index, to_index }, bet.bet_index });
			_redo.clear();
		}
	}

	void GameModel::CapturePreviousRoundBets() {
		_previous_round_bets = _placed_chips;
	}

	void GameModel::ClearPlacedChips() noexcept {
		_placed_chips.clear();
	}

	std::size_t GameModel::GetPlacedChipIndex(std::size_t chip_index) const {
		return _placed_chips.at(chip_index).index;
	}

	std::optional<GameModel::BetCommand> GameModel::Undo() {
		if (_undo.empty()) {
			return std::nullopt;
		}

		BetCommand cmd = _undo.back();
		_undo.pop_back();
		_redo.push_back(cmd);
		return cmd;
	}

	std::optional<GameModel::BetCommand> GameModel::Redo() {
		if (_redo.empty()) {
			return std::nullopt;
		}

		BetCommand cmd = _redo.back();
		_redo.pop_back();
		_undo.push_back(cmd);
		return cmd;
	}
} // namespace roulette
