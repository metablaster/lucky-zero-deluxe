/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */
/**
 * @file RouletteGridLayout.cpp
 * @brief RouletteGridLayout class definition
 */
#include "pch.hpp"                // Precompiled header

#include "RouletteGridLayout.hpp" // Main header

namespace roulette {
	namespace {
		constexpr int column_count = 12; // number columns, excluding the zero column
		constexpr int row_count = 3;

		// Row 0 (top): 3, 6, ..., 36
		// Row 1 (middle): 2, 5, ..., 35
		// Row 2 (bottom): 1, 4, ..., 34
		int RowOf(int number) noexcept {
			switch (number % 3) {
				case 0:
					return 0;
				case 2:
					return 1;
				default:
					return 2; // number % 3 == 1
			}
		}

		int ColumnOf(int number) noexcept {
			return (number - 1) / 3; // 0-based number column
		}
	} // namespace

	RouletteGridLayout::RouletteGridLayout(LayoutConfig config) :
		_config(config) {
		BuildCells();
	}

	void RouletteGridLayout::SetConfig(LayoutConfig config) {
		_config = config;
		// The number of cells depends on american_zero, so the cell list is rebuilt too
		BuildCells();

		if (_laid_out) {
			rebuild(_window_width, _window_height);
		}
	}

	void RouletteGridLayout::rebuild(float window_width, float window_height) {
		_window_width = window_width;
		_window_height = window_height;
		_laid_out = true;

		// 13 columns total: one zero column plus 12 number columns
		constexpr int total_columns = column_count + 1;

		const float usable_width = std::max(0.0F, window_width - 2.0F * _config.margin_x);
		const float usable_height = std::max(0.0F, window_height - 2.0F * _config.margin_y);

		const float cell_width = std::max(
			0.0F, (usable_width - _config.gap * static_cast<float>(total_columns - 1)) / static_cast<float>(total_columns));
		const float cell_height = std::max(
			0.0F, (usable_height - _config.gap * static_cast<float>(row_count - 1)) / static_cast<float>(row_count));

		// Height of one half of the zero column when split for the "00" pocket.
		const float half_height = std::max(0.0F, (usable_height - _config.gap) / 2.0F);

		auto ColumnX = [&](int col) {
			return _config.margin_x + static_cast<float>(col) * (cell_width + _config.gap);
		};

		auto RowY = [&](int row) {
			return _config.margin_y + static_cast<float>(row) * (cell_height + _config.gap);
		};

		for (auto& cell : _cells) {
			const int number = cell.GetNumber();

			if (number >= 1) {
				cell.SetBounds(Rect{
					ColumnX(ColumnOf(number) + 1),
					RowY(RowOf(number)),
					cell_width,
					cell_height });
			} else if (number == 0) {
				if (_config.american_zero) {
					// Top half of the zero column
					cell.SetBounds(Rect{ ColumnX(0), _config.margin_y, cell_width, half_height });
				} else {
					// Single zero spans all three rows
					cell.SetBounds(Rect{ ColumnX(0), _config.margin_y, cell_width, usable_height });
				}
			} else if (number == double_zero_pocket) {
				// Bottom half of the zero column
				cell.SetBounds(Rect{
					ColumnX(0),
					_config.margin_y + half_height + _config.gap,
					cell_width,
					half_height });
			}
		}
	}

	std::optional<std::size_t> RouletteGridLayout::CellAt(float mouse_x, float mouse_y) const {
		// Nothing has been positioned yet, so no cell can be hit
		if (!_laid_out) {
			return std::nullopt;
		}

		for (std::size_t i = 0; i < _cells.size(); ++i) {
			if (_cells[i].HitTest(mouse_x, mouse_y)) {
				return i;
			}
		}

		return std::nullopt;
	}

	bool RouletteGridLayout::IsRed(int number) noexcept {
		switch (number) {
			case 1:
			case 3:
			case 5:
			case 7:
			case 9:
			case 12:
			case 14:
			case 16:
			case 18:
			case 19:
			case 21:
			case 23:
			case 25:
			case 27:
			case 30:
			case 32:
			case 34:
			case 36:
				return true;
			default:
				return false;
		}
	}

	void RouletteGridLayout::BuildCells() {
		_cells.clear();

		for (int number = 1; number <= 36; ++number) {
			const CellColor color = IsRed(number) ? CellColor::Red : CellColor::Black;
			_cells.emplace_back(number, color, Rect{ });
		}

		_cells.emplace_back(0, CellColor::Green, Rect{ });

		if (_config.american_zero) {
			_cells.emplace_back(double_zero_pocket, CellColor::Green, Rect{ });
		}
	}
} // namespace roulette
