/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file GameModel.hpp
 * @brief GameModel class declaration
 */

#ifndef GAME_MODEL_HPP
#define GAME_MODEL_HPP

#include "TableLayout.hpp" // BetType
#include "chip.hpp"        // Bet

#include <cstddef>         // std::size_t
#include <unordered_map>   // std::unordered_map
#include <vector>          // std::vector

namespace roulette {
	class GameModel {
	public:
		/** @brief Default construtor */
		GameModel();

		/** @brief Destructor */
		~GameModel() = default;

		/** @brief Copy constructor is disabled */
		GameModel(const GameModel&) = delete;

		/** @brief Copy assignment is disabled */
		GameModel& operator=(const GameModel&) = delete;

		/** @brief Move constructor is disabled */
		GameModel(GameModel&&) = delete;

		/** @brief Move assignment is disabled */
		GameModel& operator=(GameModel&&) = delete;

		/**
		 * @brief Modify bankroll by given amount
		 *
		 * @param delta Amount by which to modify (can be positive, zero or negative)
		 */
		void UpdateBankroll(long delta);

		/**
		 * @brief Get the limit of a bet type
		 *
		 * @param bet Bet type for which to get limit
		 * @return std::size_t
		 */
		[[nodiscard]] std::size_t GetBetLimit(BetType bet) const;

		/**
		 * @brief Get payout factor for winning bet type
		 *
		 * @param bet Bet type for which to get payout
		 * @return std::size_t
		 */
		[[nodiscard]] std::size_t GetPayout(BetType bet) const;

		/**
		 * @brief Calcuates total payout per bet type with amount bet
		 *
		 * This includes both the bet placed plus amount won
		 *
		 * @param bet Bet type for which to calculate payout
		 * @param amount Amout bet on bet type
		 * @return std::size_t
		 */
		[[nodiscard]] std::size_t CalculatePayout(BetType bet, std::size_t amount) const;

		void PlaceChip(Bet chip);

		void RemoveChip(std::vector<Bet>::const_iterator iter);

		void ClearPlacedChips() noexcept;

		/** @brief Gets the index of a placed chip */
		[[nodiscard]] std::size_t GetPlacedChipIndex(std::size_t chip_index) const;

		/** @brief Gets the chips currently committed to wager spots */
		[[nodiscard]] const auto& GetPlacedChips() const noexcept {
			return _placed_chips;
		}

		/** @brief Gets count of chips currently committed to wager spots */
		[[nodiscard]] std::size_t GetPlacedChipCount() const noexcept {
			return _placed_chips.size();
		}

		/** @brief Get current bankroll */
		[[nodiscard]] std::size_t GetBankroll() const noexcept {
			return _bankroll;
		}

		/** @brief Get current bankroll */
		[[nodiscard]] std::string GetBankrollString() const noexcept {
			return std::to_string(_bankroll);
		}

		/** @brief returns table wide maximum bet */
		[[nodiscard]] constexpr std::size_t GetTableMax() const noexcept {
			return _table_max;
		}

		/** @brief returns table wide minimum bet */
		[[nodiscard]] constexpr std::size_t GetTableMin() const noexcept {
			return _table_min;
		}

	private:
		static constexpr std::size_t _max_buy_in = 5'000;     ///< Maximum buy-in
		static constexpr std::size_t _table_min = 1;          ///< Table wide minimum bet (needs to be lowest denomination chip)
		static constexpr std::size_t _table_max = 1'000;      ///< Table wide maximum bet (20% of max bankroll)

		std::size_t _bankroll;                                ///< Player bankroll
		std::unordered_map<BetType, std::size_t> _bet_limits; ///< Limit per bet type
		std::unordered_map<BetType, std::size_t> _payouts;    ///< Payout per bet type

		std::vector<Bet> _placed_chips;                       ///< Chips that have reached wager spots
	};
} // namespace roulette

#endif // GAME_MODEL_HPP
