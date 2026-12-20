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

#include <optional>       // std::optional
#include <vector>         // std::vector

namespace roulette {
	struct LayoutConfig {
		float margin_x = 16.0F;
		float margin_y = 16.0F;
		float gap = 4.0F;
		bool american_zero = false; // false: single zero, true: 0 and 00
	};

	class RouletteGridLayout {
	public:
		explicit RouletteGridLayout(LayoutConfig config = { });

		// Recomputes every cell rectangle for the given window size.
		void rebuild(float window_width, float window_height);

		inline const std::vector<NumberCell>& GetCells() const {
			return _cells;
		}

		std::optional<size_t> CellAt(float mouse_x, float mouse_y) const;

		static bool IsRed(int n);

	private:
		void BuildCells();

		LayoutConfig _config;
		std::vector<NumberCell> _cells;
	};
} // namespace roulette

#endif // ROULETTE_GRID_LAYOUT_HPP
