/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file RouletteGridLayout.hpp
 * @brief RouletteGridLayout class declaration
 */

#ifndef ROULETTE_GRID_LAYOUT_HPP
#define ROULETTE_GRID_LAYOUT_HPP

#include "NumberCell.hpp" // NumberCell

#include <cstddef>        // std::size_t
#include <optional>       // std::optional
#include <vector>         // std::vector

namespace roulette {
	/**
	 * @brief Value used for the double zero pocket (00) in the cell list
	 */
	inline constexpr int double_zero_pocket = -1;

	/**
	 * @brief Layout settings for the roulette table grid.
	 */
	struct LayoutConfig {
		float margin_x = 16.0F;     ///< Horizontal margin between the window edge and the grid, in pixels
		float margin_y = 16.0F;     ///< Vertical margin between the window edge and the grid, in pixels
		float gap = 4.0F;           ///< Spacing between adjacent cells, in pixels
		bool american_zero = false; ///< false: single zero only, true: zero and double zero
	};

	/**
	 * @brief Arranges the roulette number cells into the table grid
	 *
	 * Owns the list of NumberCell objects and computes their bounds for a given window size
	 * Numbers 1 to 36 are placed in a 3-row by 12-column grid, with the zero column on the left
	 * Cell bounds are only valid after Rebuild() has been called, which CellAt() relies on
	 */
	class RouletteGridLayout {
	public:
		/**
		 * @brief Constructs the layout and creates the cells
		 *
		 * Cell bounds are empty until Rebuild() is called
		 * @param config Layout settings to use
		 */
		explicit RouletteGridLayout(LayoutConfig config = { });

		/**
		 * @brief Recomputes the bounds of every cell for a window size
		 *
		 * Negative sizes produced by small windows are clamped to zero
		 * @param window_width Width of the window in pixels
		 * @param window_height Height of the window in pixels
		 */
		void rebuild(float window_width, float window_height);

		/**
		 * @brief Replaces the layout settings and recreates the cells
		 *
		 * Bounds are recomputed for the most recent window size passed to Rebuild()
		 * @param config New layout settings
		 */
		void SetConfig(LayoutConfig config);

		/**
		 * @brief Gets the current layout settings
		 * @return Const reference to the layout settings
		 */
		[[nodiscard]] inline const LayoutConfig& GetConfig() const noexcept {
			return _config;
		}

		/**
		 * @brief Gets all cells in the layout
		 * @return Const reference to the cell list
		 */
		[[nodiscard]] inline const std::vector<NumberCell>& GetCells() const noexcept {
			return _cells;
		}

		/**
		 * @brief Finds the cell under a mouse position
		 * @param mouse_x X coordinate of the mouse, in pixels
		 * @param mouse_y Y coordinate of the mouse, in pixels
		 * @return Index of the first cell that contains the point,
		 *         or an empty optional if none does
		 *         or if Rebuild() has not been called yet
		 */
		[[nodiscard]] std::optional<std::size_t> CellAt(float mouse_x, float mouse_y) const;

		/**
		 * @brief Checks whether a number is red on a roulette wheel
		 * @param number Pocket number
		 * @return true if the number is red, false if it is black or a green pocket
		 */
		[[nodiscard]] static bool IsRed(int number) noexcept;

	private:
		/**
		 * @brief Creates the NumberCell objects for the current configuration
		 */
		void BuildCells();

		LayoutConfig _config;           ///< Current layout settings
		std::vector<NumberCell> _cells; ///< All cells on the table
		float _window_width = 0.0F;     ///< Width passed to the last Rebuild() call, in pixels
		float _window_height = 0.0F;    ///< Height passed to the last Rebuild() call, in pixels
		bool _laid_out = false;         ///< true once Rebuild() has computed the cell bounds
	};
} // namespace roulette

#endif // ROULETTE_GRID_LAYOUT_HPP
