/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file NumberCell.hpp
 * @brief NumberCell class declaration
 */

#ifndef NUMBER_CELL_HPP
#define NUMBER_CELL_HPP

#include <cstdint> // uint32_t

namespace roulette {
	/**
	 * @brief Color of a roulette number cell
	 */
	enum class CellColor : uint8_t {
		Red,   ///< Red pocket
		Black, ///< Black pocket
		Green  ///< Green pocket (zero)
	};

	/**
	 * @brief Axis-aligned rectangle in layout coordinates
	 *
	 * The origin is the top-left corner and the rectangle covers
	 * [x, x + width) horizontally and [y, y + height) vertically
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
		 * @return true if the point is inside the half-open bounds, false otherwise
		 */
		[[nodiscard]] bool contains(float px, float py) const noexcept {
			return px >= x && px < x + width && py >= y && py < y + height;
		}
	};

	/**
	 * @brief Per-instance data uploaded to the GPU as the instance vertex buffer
	 *
	 * This is a plain-data struct. Its layout must match the instance attributes
	 * in the pipeline configuration
	 */
	struct CellInstance {
		float position[2]; ///< Top-left position of the cell
		float size[2];     ///< Width and height of the cell
		float color[4];    ///< RGBA color, components in the range [0, 1]
		uint32_t flags;    ///< Bit set of CellFlags (bit 0: hovered, bit 1: winning)
		int32_t number;    ///< Pocket number; -1 represents the double-zero pocket
	};

	/**
	 * @brief Bit flags stored in CellInstance::flags
	 */
	enum class CellFlags : uint32_t {
		Hovered = 1U << 0,
		Winning = 1U << 1
	};

	/**
	 * @brief A single number cell on the roulette table
	 *
	 * Holds the pocket number, its color, its layout bounds, and the
	 * interaction state (hovered and winning) used when rendering
	 */
	class NumberCell {
	public:
		/**
		 * @brief Default constructor is deleted, a cell must always have a number, color, and bounds
		 */
		NumberCell() = delete;

		/**
		 * @brief Constructs a cell with the given number, color, and bounds
		 * @param number Pocket number shown on the cell
		 * @param color Color of the cell
		 * @param bounds Layout rectangle of the cell
		 */
		NumberCell(int number, CellColor color, Rect bounds);

		/**
		 * @brief NumberCell destructor
		 */
		~NumberCell() = default;

		/**
		 * @brief Gets the pocket number
		 * @return The number of this cell
		 */
		[[nodiscard]] inline int GetNumber() const noexcept {
			return _number;
		}

		/**
		 * @brief Gets the color of the cell
		 * @return The CellColor of this cell
		 */
		[[nodiscard]] inline CellColor GetColor() const noexcept {
			return _color;
		}

		/**
		 * @brief Gets the layout bounds of the cell
		 * @return Const reference to the bounds
		 */
		[[nodiscard]] inline const Rect& GetBounds() const noexcept {
			return _bounds;
		}

		/**
		 * @brief Sets the layout bounds of the cell
		 * @param bounds New layout rectangle
		 */
		inline void SetBounds(const Rect& bounds) noexcept {
			_bounds = bounds;
		}

		/**
		 * @brief Sets the hover state of the cell
		 * @param hovered true if the cell is hovered, false otherwise
		 */
		inline void SetHovered(bool hovered) noexcept {
			_hovered = hovered;
		}

		/**
		 * @brief Sets the winning state of the cell
		 * @param winning true if this cell is the winning cell, false otherwise
		 */
		inline void SetWinning(bool winning) noexcept {
			_winning = winning;
		}

		/**
		 * @brief Checks whether the cell is hovered
		 * @return true if hovered, false otherwise
		 */
		[[nodiscard]] inline bool IsHovered() const noexcept {
			return _hovered;
		}

		/**
		 * @brief Checks whether the cell is the winning cell
		 * @return true if winning, false otherwise
		 */
		[[nodiscard]] inline bool IsWinning() const noexcept {
			return _winning;
		}

		/**
		 * @brief Tests whether a mouse position falls inside the cell
		 * @param mouse_x X coordinate of the mouse
		 * @param mouse_y Y coordinate of the mouse
		 * @return true if the point is inside the cell bounds, false otherwise
		 */
		[[nodiscard]] bool HitTest(float mouse_x, float mouse_y) const noexcept;

		/**
		 * @brief Builds the GPU instance data for this cell
		 * @return CellInstance with position, size, color, flags, and pocket number filled in
		 */
		[[nodiscard]] CellInstance ToInstance() const noexcept;

	private:
		int _number;           ///< Pocket number
		CellColor _color;      ///< Cell color
		Rect _bounds;          ///< Layout rectangle
		bool _hovered = false; ///< Hover state
		bool _winning = false; ///< Winning state
	};
} // namespace roulette

#endif // NUMBER_CELL_HPP
