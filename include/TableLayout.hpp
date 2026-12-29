/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file TableLayout.hpp
 * @brief TableLayout class declaration
 */

#ifndef TABLE_LAYOUT_HPP
#define TABLE_LAYOUT_HPP

#include "TableCell.hpp" // TableCell

#include <bitset>        // std::bitset
#include <cstddef>       // std::size_t
#include <cstdint>       // std::uint8_t
#include <optional>      // std::optional
#include <unordered_map> // std::unordered_map
#include <vector>        // std::vector

namespace roulette {
	/**
	 * @brief Layout settings for the roulette table
	 */
	struct LayoutConfig {
		float margin_left = 16.0F;    ///< Margin between the left window edge and table, in pixels
		float margin_right = 400.0F;  ///< Margin between the right window edge and table, in pixels
		float margin_top = 32.0F;     ///< Margin between the top window edge and table, in pixels
		float margin_bottom = 120.0F; ///< Margin between the bottom window edge and table, in pixels
		float gap = 2.0F;             ///< Spacing between adjacent cells, in pixels
		bool double_zero = false;     ///< false: single zero only, true: zero and double zero
	};

	/** @brief Category of roulette wager represented by a hit-test spot */
	enum class BetType : std::uint8_t {
		Straight, ///< One pocket
		Split,    ///< Two neighboring pockets
		Corner,   ///< Four neighboring number pockets
		Street,   ///< Three neighboring pockets in one street
		SixLine,  ///< Two adjacent streets
		Trio,     ///< Three-number bet including zero
		Basket,   ///< American five-number bet
		Dozen,    ///< One of the three groups of twelve numbers
		Column,   ///< One of the three table columns
		EvenMoney ///< Low/high, even/odd, or red/black
	};

	/**
	 * @brief A distinct wager target and the pockets covered by that wager
	 *
	 * Hit bounds are separate from the visible cell bounds.
	 * The pocket bitset uses Pocket's underlying values as indices,
	 * display_cell is set for labeled dozen, column, and outside-bet regions.
	 */
	struct BetSpot {
		BetType type;                               ///< Wager category
		Rect hit_bounds;                            ///< Pointer hit region, independent of drawn pocket rectangles
		std::bitset<38> pockets;                    ///< Roulette pockets covered by this wager
		std::optional<OutsideBetCell> display_cell; ///< Associated visible non-number cell, if any
	};

	/**
	 * @brief Arranges roulette pockets and outside bets cells on the table
	 *
	 * Places pockets 1 to 36 in a 3-row by 12-column grid, with zero pockets to
	 * the left, column payout markers to the right, and the rest of outside bets below.
	 * Cell bounds are only valid after rebuild() has been called.
	 */
	class TableLayout {
	public:
		/**
		 * @brief Constructs the layout and creates the cells
		 *
		 * Cell bounds are empty until rebuild() is called
		 * @param config Layout settings to use
		 */
		explicit TableLayout(LayoutConfig config = { });

		/** @brief TableLayout destructor */
		~TableLayout() = default;

		/** @brief Copy constructor is disabled */
		TableLayout(const TableLayout&) = delete;

		/** @brief Copy assignment is disabled */
		TableLayout& operator=(const TableLayout&) = delete;

		/** @brief Move constructor is disabled */
		TableLayout(TableLayout&&) = delete;

		/** @brief Move assignment is disabled */
		TableLayout& operator=(TableLayout&&) = delete;

		/**
		 * @brief Recomputes the bounds of every cell for a window size
		 *
		 * Negative sizes produced by small windows are clamped to zero
		 * @param window_width Width of the window in pixels
		 * @param window_height Height of the window in pixels
		 */
		void Rebuild(float window_width, float window_height);

		/**
		 * @brief Replaces the layout settings and recreates the cells
		 *
		 * Bounds are recomputed for the most recent window size passed to rebuild()
		 * @param config New layout settings
		 */
		void SetConfig(LayoutConfig config);

		/**
		 * @brief Finds the visible table cell under a mouse position
		 *
		 * Use BetSpotAt() to find a wager target spanning one or more pockets
		 *
		 * @param mouse_x X coordinate of the mouse, in pixels
		 * @param mouse_y Y coordinate of the mouse, in pixels
		 * @return Index of the first cell that contains the point,
		 *         or an empty optional if none does
		 *         or if rebuild() has not been called yet
		 */
		[[nodiscard]] std::optional<std::size_t> CellAt(float mouse_x, float mouse_y) const;

		/**
		 * @brief Finds the wager target under a mouse position
		 * @param mouse_x X coordinate of the mouse, in pixels
		 * @param mouse_y Y coordinate of the mouse, in pixels
		 * @return Index of the most-specific matching bet spot, or empty if none matches
		 */
		[[nodiscard]] std::optional<std::size_t> BetSpotAt(float mouse_x, float mouse_y) const noexcept;

		/**
		 * @brief Finds the most-specific wager target overlapped by a rectangle
		 *
		 * Split, street, and six-line bets require at least half the rectangle's
		 * width and height to overlap their hit region.
		 * Street and six-line bets are only available along the bottom edge of
		 * the number grid and must reach the gap below it.
		 * Standard corner bets require overlap with all four pocket cells,
		 * Zero-containing corner bets, American trios, and basket bets instead require
		 * the chip to cover their target center.
		 *
		 * @param hit_bounds Rectangle in layout pixels
		 * @return Index of the most-specific overlapping bet spot, or empty if none overlaps
		 */
		[[nodiscard]] std::optional<std::size_t> BetSpotAt(const Rect& hit_bounds) const noexcept;

		/**
		 * @brief Highlights every pocket and label covered by one wager target
		 * @param bet_index Index to highlight, or empty to clear all hover highlights
		 */
		void SetHoveredBet(std::optional<std::size_t> bet_index) noexcept;

		/**
		 * @brief Highlights a winning pocket and the outside bets covering it
		 * @param pocket Winning pocket, or empty to clear winning highlights
		 */
		void SetWinningPocket(std::optional<Pocket> pocket) noexcept;

		/** @brief Checks whether all active winning-cell blink animations have elapsed */
		[[nodiscard]] bool IsWinningHighlightComplete() const noexcept;

		/**
		 * @brief Checks whether a number is red on a roulette wheel
		 * @param number Pocket number
		 * @return true if the number is red, false if it is black or a green pocket
		 */
		[[nodiscard]] static bool IsRed(int number) noexcept;

		/**
		 * @brief Map unique BetSpotId to every BetSpot
		 *
		 * The map is independed of BetSpot instances.
		 * Must remap when table layout changes.
		 */
		void MapIdsToBetSpots();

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

		/** @brief Returns the total chips placed on table */
		[[nodiscard]] std::size_t GetTotalChipsPlaced();

		/**
		 * @brief Reset chips placed of all bet spots to zero
		 *
		 * This should be called after every spin
		 */
		void ClearChipsBySpot();

		/**
		 * @brief Gets the current layout settings
		 * @return Const reference to the layout settings
		 */
		[[nodiscard]] const LayoutConfig& GetConfig() const noexcept {
			return _config;
		}

		/**
		 * @brief Gets all pockets and outside bet cells in the layout
		 * @return Const reference to the cell list
		 */
		[[nodiscard]] const std::vector<TableCell>& GetCells() const noexcept {
			return _cells;
		}

		/**
		 * @brief Gets all wager targets and their covered pockets
		 * @return Const reference to the bet spot list
		 */
		[[nodiscard]] const std::vector<BetSpot>& GetBetSpots() const noexcept {
			return _bet_spots;
		}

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
		[[nodiscard]] BetSpotId GetBetSpotId(const std::bitset<38>& pockets) const {
			// Every BetSpot covers unique set of pockets
			return pockets.to_ullong();
		}

	private:
		/** @brief Creates the pocket and betting-cell objects for the configuration */
		void BuildCells();

		/** @brief Recreates wager hit regions from the current cell bounds */
		void BuildBetSpots();

		LayoutConfig _config;                                      ///< Current layout settings
		std::vector<TableCell> _cells;                             ///< All visible cells on the table
		std::vector<BetSpot> _bet_spots;                           ///< Hit regions and pocket sets for every wager
		float _window_width = 0.0F;                                ///< Width passed to the last rebuild() call, in pixels
		float _window_height = 0.0F;                               ///< Height passed to the last rebuild() call, in pixels
		bool _laid_out = false;                                    ///< true once rebuild() has computed the cell bounds
		std::unordered_map<BetSpotId, std::size_t> _chips_by_spot; ///< Keeps track of chips placed per bet spot on table
	};
} // namespace roulette

#endif // TABLE_LAYOUT_HPP
