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

#include "pch.hpp" // Precompiled header

#include "RouletteGridLayout.hpp" // Main header

namespace roulette {
	constexpr int kColumns = 12; // number columns, excluding the zero column
	constexpr int kRows = 3;

	// Row 0 (top):    3, 6, ..., 36
	// Row 1 (middle): 2, 5, ..., 35
	// Row 2 (bottom): 1, 4, ..., 34
	int rowOf(int n) {
		switch (n % 3) {
			case 0:
				return 0;
			case 2:
				return 1;
			default:
				return 2; // n % 3 == 1
		}
	}

	int columnOf(int n) {
		return (n - 1) / 3; // 0-based number column
	}

	RouletteGridLayout::RouletteGridLayout(LayoutConfig config) :
		_config(config) {
		BuildCells();
	}

	bool RouletteGridLayout::IsRed(int n) {
		switch (n) {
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
		for (int n = 1; n <= 36; ++n) {
			CellColor color = IsRed(n) ? CellColor::Red : CellColor::Black;
			_cells.emplace_back(n, color, Rect{ });
		}

		if (_config.american_zero) {
			_cells.emplace_back(0, CellColor::Green, Rect{ });
			_cells.emplace_back(-1, CellColor::Green, Rect{ }); // -1 represents "00"
		} else {
			_cells.emplace_back(0, CellColor::Green, Rect{ });
		}
	}

	void RouletteGridLayout::rebuild(float window_width, float window_height) {
		// 13 columns total: one zero column plus 12 number columns.
		const int totalColumns = kColumns + 1;
		const float usableW = window_width - 2.0F * _config.margin_x;
		const float usableH = window_height - 2.0F * _config.margin_y;

		const float cellW = (usableW - _config.gap * (totalColumns - 1)) / totalColumns;
		const float cellH = (usableH - _config.gap * (kRows - 1)) / kRows;

		auto columnX = [&](int col) {
			return _config.margin_x + col * (cellW + _config.gap);
		};
		auto rowY = [&](int row) {
			return _config.margin_y + row * (cellH + _config.gap);
		};

		for (auto& cell : _cells) {
			const int n = cell.number();
			if (n >= 1) {
				cell.SetBounds(Rect{
					columnX(columnOf(n) + 1),
					rowY(rowOf(n)),
					cellW,
					cellH });
			} else if (n == 0) {
				if (_config.american_zero) {
					// Top half of the zero column.
					const float halfH = (usableH - _config.gap) / 2.0F;
					cell.SetBounds(Rect{ columnX(0), _config.margin_y, cellW, halfH });
				} else {
					// Single zero spans all three rows.
					cell.SetBounds(Rect{ columnX(0), _config.margin_y, cellW, usableH });
				}
			} else { // n == -1, the "00" cell
				const float halfH = (usableH - _config.gap) / 2.0F;
				cell.SetBounds(Rect{
					columnX(0),
					_config.margin_y + halfH + _config.gap,
					cellW,
					halfH });
			}
		}
	}

	std::optional<size_t> RouletteGridLayout::CellAt(float mouse_x, float mouse_y) const {
		for (size_t i = 0; i < _cells.size(); ++i) {
			if (_cells[i].HitTest(mouse_x, mouse_y)) {
				return i;
			}
		}
		return std::nullopt;
	}
} // namespace roulette
