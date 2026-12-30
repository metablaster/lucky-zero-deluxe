/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file TableCell.hpp
 * @brief TableCell class declaration
 */

#ifndef TABLE_CELL_HPP
#define TABLE_CELL_HPP

#include <chrono>  // std::chrono::steady_clock
#include <cstdint> // std::uint32_t, std::uint8_t
#include <string>  // std::string
#include <variant> // std::variant

namespace roulette {
	/**
	 * @brief Roulette pocket, with numeric pockets matching their underlying value
	 *
	 * With exception of double zero which is encoded as 37
	 */
	enum class Pocket : std::uint8_t {
		Zero        = 0,  ///< Single-zero pocket
		One         = 1,  ///< Pocket 1
		Two         = 2,  ///< Pocket 2
		Three       = 3,  ///< Pocket 3
		Four        = 4,  ///< Pocket 4
		Five        = 5,  ///< Pocket 5
		Six         = 6,  ///< Pocket 6
		Seven       = 7,  ///< Pocket 7
		Eight       = 8,  ///< Pocket 8
		Nine        = 9,  ///< Pocket 9
		Ten         = 10, ///< Pocket 10
		Eleven      = 11, ///< Pocket 11
		Twelve      = 12, ///< Pocket 12
		Thirteen    = 13, ///< Pocket 13
		Fourteen    = 14, ///< Pocket 14
		Fifteen     = 15, ///< Pocket 15
		Sixteen     = 16, ///< Pocket 16
		Seventeen   = 17, ///< Pocket 17
		Eighteen    = 18, ///< Pocket 18
		Nineteen    = 19, ///< Pocket 19
		Twenty      = 20, ///< Pocket 20
		TwentyOne   = 21, ///< Pocket 21
		TwentyTwo   = 22, ///< Pocket 22
		TwentyThree = 23, ///< Pocket 23
		TwentyFour  = 24, ///< Pocket 24
		TwentyFive  = 25, ///< Pocket 25
		TwentySix   = 26, ///< Pocket 26
		TwentySeven = 27, ///< Pocket 27
		TwentyEight = 28, ///< Pocket 28
		TwentyNine  = 29, ///< Pocket 29
		Thirty      = 30, ///< Pocket 30
		ThirtyOne   = 31, ///< Pocket 31
		ThirtyTwo   = 32, ///< Pocket 32
		ThirtyThree = 33, ///< Pocket 33
		ThirtyFour  = 34, ///< Pocket 34
		ThirtyFive  = 35, ///< Pocket 35
		ThirtySix   = 36, ///< Pocket 36
		DoubleZero  = 37  ///< Double-zero pocket, displayed as "00"
	};

	/**
	 * @brief Non-number cells displayed on the roulette table
	 */
	enum class OutsideBetCell : std::uint8_t {
		FirstDozen,   ///< The first dozen (1-12), "1st 12" payout marker
		SecondDozen,  ///< The second dozen (13-24), "2nd 12" payout marker
		ThirdDozen,   ///< The third dozen (25-36), "3rd 12" payout marker
		FirstColumn,  ///< The first column (1,4,7,...,34), "2 to 1" payout marker
		SecondColumn, ///< The second column (2,5,8,...,35), "2 to 1" payout marker
		ThirdColumn,  ///< The third column (3,6,9,...,36), "2 to 1" payout marker
		Low,          ///< 1 to 18, "1 to 18" payout marker
		Even,         ///< Even numbers, "EVEN" payout marker
		Red,          ///< Red pocket, red diamond payout marker
		Black,        ///< Black pocket, black diamond payout marker
		Odd,          ///< Odd numbers, "ODD" payout marker
		High          ///< 19 to 36, "19 to 36" payout marker
	};

	/** @brief Typed identity for a pocket or a non-number table cell */
	using CellId = std::variant<Pocket, OutsideBetCell>;

	/** @brief Background color category used when rendering a table cell */
	enum class CellColor : std::uint8_t {
		Red,   ///< Red pocket color
		Black, ///< Black pocket color
		Green  ///< Green pocket or table-felt color
	};

	/**
	 * @brief Axis-aligned rectangle in layout coordinates
	 *
	 * The origin is the top-left corner, the rectangle covers
	 * [x, x + width] horizontally and [y, y + height] vertically.
	 */
	struct Rect {
		float x = 0.0F;      ///< Left edge
		float y = 0.0F;      ///< Top edge
		float width = 0.0F;  ///< Horizontal extent
		float height = 0.0F; ///< Vertical extent

		/**
		 * @brief Tests whether a point lies inside the rectangle
		 * @param px X coordinate of the point
		 * @param py Y coordinate of the point
		 * @return true if the point is inside the bounds, false otherwise
		 */
		[[nodiscard]] bool contains(float px, float py) const noexcept {
			return px >= x && px < x + width && py >= y && py < y + height;
		}
	};

	/**
	 * @brief Per-instance data uploaded to the GPU as the instance vertex buffer
	 *
	 * This plain-data struct layout must match the instance attributes in the pipeline
	 */
	struct CellInstance {
		float position[2];   ///< Top-left position of the cell
		float size[2];       ///< Width and height of the cell
		float color[4];      ///< RGBA color, components in the range [0, 1]
		std::uint32_t flags; ///< Bit set of CellFlags (bits 0-1: state, bits 2-3: red/black diamond)
	};

	/** @brief Bit flags stored in CellInstance::flags */
	enum class CellFlags : std::uint32_t {
		Hovered      = 1U << 0, ///< Cell is under the chip icon and should be highlighted
		Winning      = 1U << 1, ///< Cell is in the highlighted phase of its win animation
		RedDiamond   = 1U << 2, ///< Render a red diamond marker in this cell
		BlackDiamond = 1U << 3  ///< Render a black diamond marker in this cell
	};

	/**
	 * @brief A pocket or betting area displayed on the roulette table
	 *
	 * Stores the typed cell identity, display color, layout bounds, and interaction state
	 */
	class TableCell {
	public:
		using seconds = std::chrono::seconds;
		using milliseconds = std::chrono::milliseconds;

		static constexpr seconds min_winning_blink_duration = seconds{ 1 };              ///< Minimum total time the winning highlight blinks
		static constexpr seconds max_winning_blink_duration = seconds{ 10 };             ///< Maximum total time the winning highlight blinks
		static constexpr seconds default_winning_blink_duration = seconds{ 3 };          ///< Default total time the winning highlight blinks

		static constexpr milliseconds min_winning_blink_phase = milliseconds{ 50 };      ///< Minimum duration of each visible or hidden blink phase
		static constexpr milliseconds max_winning_blink_phase = milliseconds{ 1'000 };   ///< Maximum duration of each visible or hidden blink phase
		static constexpr milliseconds default_winning_blink_phase = milliseconds{ 250 }; ///< Default duration of each visible or hidden blink phase

		/** @brief Default constructor is disabled */
		TableCell() = delete;

		/**
		 * @brief Constructs a table cell
		 * @param id Pocket or betting-cell identity
		 * @param color Background color category
		 * @param bounds Layout rectangle
		 */
		TableCell(CellId id, CellColor color, Rect bounds);

		/** @brief Default destructor */
		~TableCell() = default;

		/** @brief Copy constructor is disabled */
		TableCell(const TableCell&) = delete;

		/** @brief Copy assignment is disabled */
		TableCell& operator=(const TableCell&) = delete;

		/** @brief Move constructor */
		TableCell(TableCell&&) = default;

		/** @brief Move assignment */
		TableCell& operator=(TableCell&&) = default;

		/** @brief Gets the display label for this pocket or betting cell */
		[[nodiscard]] std::string GetLabel() const;

		/**
		 * @brief Sets the winning state and starts or stops its finite blink animation
		 * @param winning true to start the animation if inactive, false to stop it
		 */
		void SetWinning(bool winning) noexcept;

		/** @brief Checks whether this cell's winning blink duration has elapsed */
		[[nodiscard]] bool IsWinningAnimationComplete() const noexcept;

		/**
		 * @brief Tests whether a mouse position falls inside the cell
		 * @param mouse_x X coordinate of the mouse
		 * @param mouse_y Y coordinate of the mouse
		 * @return true if the point is inside the cell bounds, false otherwise
		 */
		[[nodiscard]] bool HitTest(float mouse_x, float mouse_y) const noexcept;

		/**
		 * @brief Builds the GPU instance data for this cell
		 * @return CellInstance with position, size, color, and flags filled in
		 */
		[[nodiscard]] CellInstance ToInstance() const noexcept;

		/** @brief Gets the typed identity of this cell */
		[[nodiscard]] const CellId& GetId() const noexcept {
			return _id;
		}

		/** @brief Gets the color category of this cell */
		[[nodiscard]] CellColor GetColor() const noexcept {
			return _color;
		}

		/** @brief Gets the layout bounds of this cell */
		[[nodiscard]] const Rect& GetBounds() const noexcept {
			return _bounds;
		}

		/** @brief Sets the layout bounds of this cell */
		void SetBounds(const Rect& bounds) noexcept {
			_bounds = bounds;
		}

		/** @brief Sets whether this cell is hovered */
		void SetHovered(bool hovered) noexcept {
			_hovered = hovered;
		}

		/** @brief Checks whether this cell is hovered */
		[[nodiscard]] bool IsHovered() const noexcept {
			return _hovered;
		}

		/** @brief Checks whether this cell is marked as winning */
		[[nodiscard]] bool IsWinning() const noexcept {
			return _winning;
		}

		[[nodiscard]] static seconds GetWinningBlinkDuration() noexcept {
			return _winning_blink_duration;
		}

		[[nodiscard]] static milliseconds GetWinningBlinkPhase() noexcept {
			return _winning_blink_phase;
		}

		static void SetWinningBlinkDuration(seconds seconds) noexcept {
			_winning_blink_duration = seconds;
		}

		static void SetWinningBlinkPhase(milliseconds milliseconds) noexcept {
			_winning_blink_phase = milliseconds;
		}

	private:
		CellId _id;                                                ///< Typed pocket or betting-cell identity
		CellColor _color;                                          ///< Background color category
		Rect _bounds;                                              ///< Layout rectangle
		bool _hovered = false;                                     ///< Hover state
		bool _winning = false;                                     ///< Winning state
		std::chrono::steady_clock::time_point _winning_started{ }; ///< Start time of the current win animation

		static seconds _winning_blink_duration;                    ///< Total time the winning highlight blinks
		static milliseconds _winning_blink_phase;                  ///< Duration of each visible or hidden blink phase
	};
} // namespace roulette

#endif // TABLE_CELL_HPP
