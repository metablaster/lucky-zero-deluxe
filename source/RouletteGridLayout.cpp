/*
 * Lucky Zero Deluxe - a roulette game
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

#include <utility>                // std::to_underlying

namespace roulette {
	namespace {
		constexpr int number_column_count = 12;
		constexpr int number_row_count = 3;
		constexpr int lower_bet_row_count = 2;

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

	void RouletteGridLayout::rebuild(float window_width, float window_height) {
		_window_width = window_width;
		_window_height = window_height;
		_laid_out = true;

		// One zero column, 12 number columns, and one payout column
		constexpr int total_columns = number_column_count + 2;
		constexpr int total_rows = number_row_count + lower_bet_row_count;

		const float usable_width = std::max(0.0F, window_width - 2.0F * _config.margin_x);
		const float usable_height = std::max(0.0F, window_height - 2.0F * _config.margin_y);

		const float cell_width = std::max(
			0.0F,
			(usable_width - _config.gap * static_cast<float>(total_columns - 1)) /
				static_cast<float>(total_columns));
		const float cell_height = std::max(
			0.0F,
			(usable_height - _config.gap * static_cast<float>(total_rows - 1)) /
				static_cast<float>(total_rows));

		const float number_table_height =
			cell_height * static_cast<float>(number_row_count) + _config.gap * static_cast<float>(number_row_count - 1);
		const float half_zero_height = std::max(0.0F, (number_table_height - _config.gap) / 2.0F);
		const float number_grid_x = _config.margin_x + cell_width + _config.gap;
		const float number_grid_width =
			cell_width * static_cast<float>(number_column_count) + _config.gap * static_cast<float>(number_column_count - 1);
		const float column_bet_width =
			std::max(0.0F, (number_grid_width - 2.0F * _config.gap) / 3.0F);
		const float outside_bet_width =
			std::max(0.0F, (number_grid_width - 5.0F * _config.gap) / 6.0F);

		auto ColumnX = [&](int col) {
			return _config.margin_x + static_cast<float>(col) * (cell_width + _config.gap);
		};

		auto RowY = [&](int row) {
			return _config.margin_y + static_cast<float>(row) * (cell_height + _config.gap);
		};

		auto SetColumnBetBounds = [&](TableCell& cell, int index) {
			cell.SetBounds(Rect{
				number_grid_x + static_cast<float>(index) * (column_bet_width + _config.gap),
				RowY(number_row_count),
				column_bet_width,
				cell_height });
		};

		auto SetPayoutBounds = [&](TableCell& cell, int row) {
			cell.SetBounds(Rect{
				ColumnX(number_column_count + 1),
				RowY(row),
				cell_width,
				cell_height });
		};

		auto SetOutsideBetBounds = [&](TableCell& cell, int index) {
			cell.SetBounds(Rect{
				number_grid_x + static_cast<float>(index) * (outside_bet_width + _config.gap),
				RowY(number_row_count + 1),
				outside_bet_width,
				cell_height });
		};

		for (auto& cell : _cells) {
			if (const auto* pocket = std::get_if<Pocket>(&cell.GetId())) {
				if (*pocket == Pocket::Zero) {
					const float height = _config.american_zero ? half_zero_height : number_table_height;
					cell.SetBounds(Rect{ ColumnX(0), _config.margin_y, cell_width, height });
				} else if (*pocket == Pocket::DoubleZero) {
					cell.SetBounds(Rect{
						ColumnX(0),
						_config.margin_y + half_zero_height + _config.gap,
						cell_width,
						half_zero_height });
				} else {
					const int number = static_cast<int>(std::to_underlying(*pocket));
					cell.SetBounds(Rect{
						ColumnX(ColumnOf(number) + 1),
						RowY(RowOf(number)),
						cell_width,
						cell_height });
				}
				continue;
			}

			switch (std::get<BetCell>(cell.GetId())) {
				case BetCell::FirstDozen:
					SetColumnBetBounds(cell, 0);
					break;
				case BetCell::SecondDozen:
					SetColumnBetBounds(cell, 1);
					break;
				case BetCell::ThirdDozen:
					SetColumnBetBounds(cell, 2);
					break;
				case BetCell::FirstColumn:
					SetPayoutBounds(cell, 0);
					break;
				case BetCell::SecondColumn:
					SetPayoutBounds(cell, 1);
					break;
				case BetCell::ThirdColumn:
					SetPayoutBounds(cell, 2);
					break;
				case BetCell::Low:
					SetOutsideBetBounds(cell, 0);
					break;
				case BetCell::Even:
					SetOutsideBetBounds(cell, 1);
					break;
				case BetCell::Red:
					SetOutsideBetBounds(cell, 2);
					break;
				case BetCell::Black:
					SetOutsideBetBounds(cell, 3);
					break;
				case BetCell::Odd:
					SetOutsideBetBounds(cell, 4);
					break;
				case BetCell::High:
					SetOutsideBetBounds(cell, 5);
					break;
			}
		}
	}

	void RouletteGridLayout::SetConfig(LayoutConfig config) {
		_config = config;
		// The pocket list depends on american_zero, so rebuild the cell list too
		BuildCells();

		if (_laid_out) {
			rebuild(_window_width, _window_height);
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
			_cells.emplace_back(static_cast<Pocket>(number), color, Rect{ });
		}

		_cells.emplace_back(Pocket::Zero, CellColor::Green, Rect{ });

		if (_config.american_zero) {
			_cells.emplace_back(Pocket::DoubleZero, CellColor::Green, Rect{ });
		}

		_cells.emplace_back(BetCell::FirstColumn, CellColor::Green, Rect{ });
		_cells.emplace_back(BetCell::SecondColumn, CellColor::Green, Rect{ });
		_cells.emplace_back(BetCell::ThirdColumn, CellColor::Green, Rect{ });
		_cells.emplace_back(BetCell::FirstDozen, CellColor::Green, Rect{ });
		_cells.emplace_back(BetCell::SecondDozen, CellColor::Green, Rect{ });
		_cells.emplace_back(BetCell::ThirdDozen, CellColor::Green, Rect{ });
		_cells.emplace_back(BetCell::Low, CellColor::Green, Rect{ });
		_cells.emplace_back(BetCell::Even, CellColor::Green, Rect{ });
		_cells.emplace_back(BetCell::Red, CellColor::Green, Rect{ });
		_cells.emplace_back(BetCell::Black, CellColor::Green, Rect{ });
		_cells.emplace_back(BetCell::Odd, CellColor::Green, Rect{ });
		_cells.emplace_back(BetCell::High, CellColor::Green, Rect{ });
	}
} // namespace roulette
