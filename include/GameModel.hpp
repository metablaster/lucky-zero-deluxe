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
#include "bet.hpp"         // Bet

#include <cstddef>         // std::size_t
#include <optional>        // std::optional
#include <unordered_map>   // std::unordered_map
#include <vector>          // std::vector

namespace roulette {
	/**
	 * @brief Game state
	 *
	 * Used for managing bankroll, bets, payout, table limits and undo/redo actions.
	 * Game state doesn't know anything about other game components like
	 * the table layout, wheel, or chips.
	 */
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

		/** @brief Unique ID corresponding to a BetSpot */
		using BetSpotId = std::uint64_t;

		/**
		 * @brief Get the BetSpot unique Id
		 *
		 * This ID survives table rebuilds
		 *
		 * @param pockets BetSpot::pockets
		 * @return BetSpotId
		 */
		[[nodiscard]] BetSpotId GetBetSpotId(const std::bitset<38>& pockets);

		/**
		 * @brief Map unique BetSpotId to every BetSpot
		 *
		 * The map is independed of BetSpot instances.
		 * Must remap when table layout changes.
		 */
		void MapIdsToBetSpots(const std::vector<BetSpot>& bet_spots);

		/**
		 * @brief Add chips bet spot
		 *
		 * @param spot Bet spot to which to add chips
		 * @param amount Amount of chips to add
		 * @throw std::out_of_range if bet spot does not exist
		 */
		void AddChipsToSpot(const BetSpot& spot, std::size_t amount);

		/**
		 * @brief Remove chips from bet spot that were previously added
		 *
		 * @param spot Bet spot from which to remove chips
		 * @param amount Amount of chips to remove from bet spot
		 * @throw std::out_of_range if bet spot does not exist
		 * @throw std::runtime_error if trying to remove more chips than what the bet spot contains
		 */
		void RemoveChipsFromSpot(const BetSpot& spot, std::size_t amount);

		/**
		 * @brief Get current amount of chips placed at bet spot
		 *
		 * @param spot Bet spot from which to get current amount of chips
		 * @return Amount of chips or std::nullopt if spot does not exist
		 */
		[[nodiscard]] std::optional<std::size_t> GetChipsPlacedAtSpot(const BetSpot& spot);

		/** @brief Returns the total value of all chips placed on table */
		[[nodiscard]] std::size_t GetTotalChipsPlaced() const noexcept;

		/**
		 * @brief Reset chips placed of all bet spots to zero
		 *
		 * This should be called after every spin
		 */
		void ClearChipsBySpot();

		/**
		 * @brief Add a chip to a bet spot
		 *
		 * @param bet Chip that was placed
		 * @param record_history Whether to add this placement to undo history
		 */
		void PlaceChip(const Bet& bet, bool record_history = true);

		/**
		 * @brief Remove a chip from a bet spot
		 *
		 * @param bet Chip that was removed
		 * @param chip_id Index of the chip to remove
		 * @param record_history Whether to add this removal to undo history
		 */
		void RemoveChip(const Bet& bet, std::size_t chip_id, bool record_history = true);

		/**
		 * @brief Move a chip between bet spots and optionally record the change
		 *
		 * @param bet Chip that is being moved
		 * @param to_index Index into the target wager bounds
		 * @param record_history Whether to add this move to undo history
		 */
		void MoveChip(const Bet& bet, std::size_t to_index, bool record_history = true);

		/** @brief Save the current wagers as the previous round for rebet */
		void CapturePreviousRoundBets();

		/** @brief Gets the wagers saved from the previous round */
		[[nodiscard]] const std::vector<Bet>& GetPreviousRoundBets() const noexcept {
			return _previous_round_bets;
		}

		/**
		 * @brief Clear all placed chips
		 *
		 * This should be called after every spin
		 */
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

		/** @brief Get total amount bet */
		[[nodiscard]] std::size_t GetTotalBetAmount() const noexcept {
			return _total_bet;
		}

		/** @brief Get total bet as a string */
		[[nodiscard]] std::string GetTotalBetString() const noexcept {
			return std::to_string(GetTotalBetAmount());
		}

		[[nodiscard]] std::size_t GetMaxBuyIn() const noexcept {
			return _max_buy_in;
		}

		/** @brief returns table wide maximum bet */
		[[nodiscard]] constexpr std::size_t GetTableMax() const noexcept {
			return _table_max;
		}

		/** @brief returns table wide minimum bet */
		[[nodiscard]] constexpr std::size_t GetTableMin() const noexcept {
			return _table_min;
		}

		// TODO: For friend only
		/** @brief Gets count of chips currently committed to wager spots */
		[[nodiscard]] auto& GetChipsBySpot() noexcept {
			return _chips_by_spot;
		}

		/** @brief Check if undo is possible */
		[[nodiscard]] bool CanUndo() const noexcept {
			return _undo.size() > 0;
		}

		/** @brief Check if redo is possible */
		[[nodiscard]] bool CanRedo() const noexcept {
			return _redo.size() > 0;
		}

		/** @brief Check if rebet is possible */
		[[nodiscard]] bool CanRebet() const noexcept {
			return _previous_round_bets.size() > 0;
		}

		/** @brief Clear undo history */
		void ClearUndo() noexcept {
			_undo.clear();
		}

		/** @brief Clear redo history */
		void ClearRedo() noexcept {
			_redo.clear();
		}

		/** @brief Undo/Redo bet actions */
		enum class BetAction {
			Place,  ///< From palette to wager
			Remove, ///< From wager to palette
			Move    ///< From wager to wager
		};

		/** @brief Command for Undo/Redo bet actions */
		struct BetCommand {
			BetAction action;                 ///< Action performed
			Bet bet;                          ///< For Move, bet.bet_index is the destination spot
			const std::size_t from_index = 0; ///< Source bet index, only used by Move
		};

		/** @brief Undo the last bet action */
		[[nodiscard]] std::optional<BetCommand> Undo();

		/** @brief Redo the last undone bet action */
		[[nodiscard]] std::optional<BetCommand> Redo();

	private:
		static constexpr std::size_t _max_buy_in = 5'000;          ///< Maximum buy-in
		static constexpr std::size_t _table_min = 1;               ///< Table wide minimum bet (needs to be lowest denomination chip)
		static constexpr std::size_t _table_max = 1'000;           ///< Table wide maximum bet (20% of max bankroll)

		std::size_t _bankroll;                                     ///< Player bankroll
		std::size_t _total_bet = 0;                                ///< Total amount bet on table
		std::unordered_map<BetType, std::size_t> _bet_limits;      ///< Limit per bet type
		std::unordered_map<BetType, std::size_t> _payouts;         ///< Payout per bet type

		std::vector<Bet> _placed_chips;                            ///< Chips that have reached wager spots
		std::vector<Bet> _previous_round_bets;                     ///< Wagers captured when the previous round was spun
		std::unordered_map<BetSpotId, std::size_t> _chips_by_spot; ///< Keeps track of total chips placed per bet spot on table
		std::vector<BetCommand> _undo;                             ///< Undo history, bets available to undo
		std::vector<BetCommand> _redo;                             ///< Redo history, bets available to redo
	};
} // namespace roulette

#endif // GAME_MODEL_HPP
