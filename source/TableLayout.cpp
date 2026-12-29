/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file TableLayout.cpp
 * @brief TableLayout class definition
 */

#include "pch.hpp"          // Precompiled header

#include "TableLayout.hpp"  // Main header

#include <algorithm>        // std::min, std::max, std::ranges::all_of, std::fill, std::find_if
#include <array>            // std::array
#include <initializer_list> // initializer-list range loops
#include <limits>           // std::numeric_limits
#include <optional>         // std::nullopt
#include <ranges>           // std::ranges
#include <utility>          // std::to_underlying, std::unreachable
#include <variant>          // std::get_if

namespace roulette {
	namespace {
		constexpr int number_column_count = 12;     ///< Count of columns in the numbered pocket grid
		constexpr int number_row_count = 3;         ///< Count of rows in the numbered pocket grid
		constexpr int lower_bet_row_count = 2;      ///< Count of rows for the outside bets below the number grid
		constexpr float hit_test_tolerance = 0.01F; ///< Pixel tolerance for floating-point hit-boundary comparisons

		/**
		 * @brief Maps a roulette number to its zero-based visual grid row
		 *
		 * Row 0 contains 3, 6, ..., 36;
		 * row 1 contains 2, 5, ..., 35;
		 * row 2 contains 1, 4, ..., 34.
		 * @param number Roulette number in the range [1, 36]
		 * @return Visual row index in the range [0, 2]
		 */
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

		/**
		 * @brief Maps a roulette number to its zero-based visual grid column
		 * @param number Roulette number in the range [1, 36]
		 * @return Visual column index in the range [0, 11]
		 */
		int ColumnOf(int number) noexcept {
			return (number - 1) / 3;
		}

		/**
		 * @brief Gets the hit-test precedence for a wager type
		 *
		 * Lower values are more specific and take precedence over higher values
		 * @param type Wager type being tested
		 * @return Precedence value for the wager type
		 */
		std::uint8_t HitTestPriority(BetType type) noexcept {
			switch (type) {
				case BetType::Basket:
					return 0;
				case BetType::Trio:
					return 1;
				case BetType::Corner:
					return 2;
				case BetType::SixLine:
					return 3;
				case BetType::Street:
					return 4;
				case BetType::Split:
					return 5;
				case BetType::Straight:
					return 6;
				case BetType::Dozen:
					return 7;
				case BetType::Column:
					return 8;
				case BetType::EvenMoney:
					return 9;
				default:
					std::unreachable();
			}
		}
	} // namespace

	TableLayout::TableLayout(LayoutConfig config) :
		_config(config) {
		BuildCells();
	}

	void TableLayout::Rebuild(float window_width, float window_height) {
		_window_width = window_width;
		_window_height = window_height;

		// One zero column, 12 number columns, and one payout column
		constexpr int total_columns = number_column_count + 2;
		constexpr int total_rows = number_row_count + lower_bet_row_count;

		const float usable_width = std::max(0.0F, window_width - _config.margin_left - _config.margin_right);
		const float usable_height = std::max(0.0F, window_height - _config.margin_top - _config.margin_bottom);

		const float cell_width = std::max(0.0F,
			(usable_width - _config.gap * static_cast<float>(total_columns - 1)) /
				static_cast<float>(total_columns));
		const float cell_height = std::max(0.0F,
			(usable_height - _config.gap * static_cast<float>(total_rows - 1)) /
				static_cast<float>(total_rows));

		const float number_table_height =
			cell_height * static_cast<float>(number_row_count) + _config.gap * static_cast<float>(number_row_count - 1);
		const float half_zero_height = std::max(0.0F, (number_table_height - _config.gap) / 2.0F);
		const float number_grid_x = _config.margin_left + cell_width + _config.gap;
		const float number_grid_width =
			cell_width * static_cast<float>(number_column_count) + _config.gap * static_cast<float>(number_column_count - 1);
		const float column_bet_width =
			std::max(0.0F, (number_grid_width - 2.0F * _config.gap) / 3.0F);
		const float outside_bet_width =
			std::max(0.0F, (number_grid_width - 5.0F * _config.gap) / 6.0F);

		auto ColumnX = [&](int column) {
			return _config.margin_left + static_cast<float>(column) * (cell_width + _config.gap);
		};

		auto RowY = [&](int row) {
			return _config.margin_top + static_cast<float>(row) * (cell_height + _config.gap);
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
					const float height = _config.double_zero ? half_zero_height : number_table_height;
					cell.SetBounds(Rect{ ColumnX(0), _config.margin_top, cell_width, height });
				} else if (*pocket == Pocket::DoubleZero) {
					cell.SetBounds(Rect{
						ColumnX(0),
						_config.margin_top + half_zero_height + _config.gap,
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

			switch (std::get<OutsideBetCell>(cell.GetId())) {
				case OutsideBetCell::FirstDozen:
					SetColumnBetBounds(cell, 0);
					break;
				case OutsideBetCell::SecondDozen:
					SetColumnBetBounds(cell, 1);
					break;
				case OutsideBetCell::ThirdDozen:
					SetColumnBetBounds(cell, 2);
					break;
				case OutsideBetCell::FirstColumn:
					SetPayoutBounds(cell, 0);
					break;
				case OutsideBetCell::SecondColumn:
					SetPayoutBounds(cell, 1);
					break;
				case OutsideBetCell::ThirdColumn:
					SetPayoutBounds(cell, 2);
					break;
				case OutsideBetCell::Low:
					SetOutsideBetBounds(cell, 0);
					break;
				case OutsideBetCell::Even:
					SetOutsideBetBounds(cell, 1);
					break;
				case OutsideBetCell::Red:
					SetOutsideBetBounds(cell, 2);
					break;
				case OutsideBetCell::Black:
					SetOutsideBetBounds(cell, 3);
					break;
				case OutsideBetCell::Odd:
					SetOutsideBetBounds(cell, 4);
					break;
				case OutsideBetCell::High:
					SetOutsideBetBounds(cell, 5);
					break;
				default:
					std::unreachable();
			}
		}

		BuildBetSpots();
		_laid_out = true;
	}

	void TableLayout::SetConfig(LayoutConfig config) {
		_config = config;

		// The pocket list depends on double_zero, so rebuild the cell list too
		BuildCells();

		if (_laid_out) {
			Rebuild(_window_width, _window_height);

			// Wager spots are not longer valid
			ClearChipsBySpot();
			MapIdsToBetSpots();
		}
	}

	std::optional<std::size_t> TableLayout::CellAt(float mouse_x, float mouse_y) const {
		if (_laid_out) {
			for (std::size_t index = 0; index < _cells.size(); ++index) {
				if (_cells[index].HitTest(mouse_x, mouse_y)) {
					return index;
				}
			}
		}

		// Nothing has been positioned yet, so no cell can be hit
		return std::nullopt;
	}

	std::optional<std::size_t> TableLayout::BetSpotAt(float mouse_x, float mouse_y) const noexcept {
		std::optional<std::size_t> best_index;
		std::uint8_t best_priority = std::numeric_limits<std::uint8_t>::max();

		for (std::size_t index = 0; index < _bet_spots.size(); ++index) {
			const BetSpot& spot = _bet_spots[index];
			const std::uint8_t priority = HitTestPriority(spot.type);

			if (spot.hit_bounds.contains(mouse_x, mouse_y) && priority < best_priority) {
				best_index = index;
				best_priority = priority;
			}
		}

		return best_index;
	}

	std::optional<std::size_t> TableLayout::BetSpotAt(const Rect& hit_bounds) const noexcept {
		std::optional<std::size_t> best_index;
		std::uint8_t best_priority = std::numeric_limits<std::uint8_t>::max();

		float best_overlap_area = 0.0F;
		// Any non zero cell is valid for the purposes of determining the bottom of the number table, so find the first one
		const auto one_pocket = std::find_if(_cells.begin(), _cells.end(), [](const TableCell& cell) {
			const auto* pocket = std::get_if<Pocket>(&cell.GetId());
			return pocket != nullptr && *pocket == Pocket::One;
		});

		if (one_pocket == _cells.end()) {
			return std::nullopt;
		}

		// The line splitting the number table from the lower outside bets
		const float number_table_bottom =
			one_pocket->GetBounds().y + one_pocket->GetBounds().height;

		// Lambda to determine if two rectangles overlap
		const auto overlaps = [](const Rect& first, const Rect& second) {
			// clang-format off
			return std::min(first.x + first.width, second.x + second.width) > std::max(first.x, second.x) &&
				std::min(first.y + first.height, second.y + second.height) > std::max(first.y, second.y);
			// clang-format on
		};

		for (std::size_t index = 0; index < _bet_spots.size(); ++index) {
			const BetSpot& spot = _bet_spots[index];
			const float overlap_width =
				std::min(hit_bounds.x + hit_bounds.width, spot.hit_bounds.x + spot.hit_bounds.width) -
				std::max(hit_bounds.x, spot.hit_bounds.x);
			const float overlap_height =
				std::min(hit_bounds.y + hit_bounds.height, spot.hit_bounds.y + spot.hit_bounds.height) -
				std::max(hit_bounds.y, spot.hit_bounds.y);

			if (overlap_width <= 0.0F || overlap_height <= 0.0F) {
				continue;
			}

			const float overlap_area = overlap_width * overlap_height;
			const bool is_lower_edge_bet =
				(spot.type == BetType::Street || spot.type == BetType::SixLine) &&
				spot.hit_bounds.y +
				spot.hit_bounds.height >= number_table_bottom -
				hit_test_tolerance;

			if (is_lower_edge_bet) {
				if (hit_bounds.y + hit_bounds.height <= number_table_bottom) {
					continue;
				}
			}

			if ((spot.type == BetType::Split || spot.type == BetType::Street || spot.type == BetType::SixLine) &&
				(overlap_width + hit_test_tolerance < hit_bounds.width * 0.5F || overlap_height + hit_test_tolerance < hit_bounds.height * 0.5F)) {
				continue;
			}

			const bool is_zero_point_bet =
				(spot.type == BetType::Corner && spot.pockets.test(std::to_underlying(Pocket::Zero))) ||
				(_config.double_zero && spot.type == BetType::Trio) ||
				spot.type == BetType::Basket;

			if (is_zero_point_bet) {
				const float target_x = spot.hit_bounds.x + spot.hit_bounds.width * 0.5F;
				const float target_y = spot.hit_bounds.y + spot.hit_bounds.height * 0.5F;
				// clang-format off
				if (target_x < hit_bounds.x || target_x > hit_bounds.x + hit_bounds.width ||
					target_y < hit_bounds.y || target_y > hit_bounds.y + hit_bounds.height) {
					continue;
				}
				// clang-format on
			} else if (spot.type == BetType::Corner) {
				const bool overlaps_all_pockets = std::ranges::all_of(_cells, [&](const TableCell& cell) {
					const auto* pocket = std::get_if<Pocket>(&cell.GetId());
					return pocket == nullptr || !spot.pockets.test(std::to_underlying(*pocket)) || overlaps(hit_bounds, cell.GetBounds());
				});

				if (!overlaps_all_pockets) {
					continue;
				}
			}

			const std::uint8_t priority = HitTestPriority(spot.type);
			if (priority < best_priority || (priority == best_priority && overlap_area > best_overlap_area)) {
				best_index = index;
				best_priority = priority;
				best_overlap_area = overlap_area;
			}
		}

		return best_index;
	}

	void TableLayout::SetHoveredBet(std::optional<std::size_t> bet_index) noexcept {
		if (!bet_index || *bet_index >= _bet_spots.size()) {
			for (TableCell& cell : _cells) {
				cell.SetHovered(false);
			}

			return;
		}

		const BetSpot& spot = _bet_spots[*bet_index];
		for (TableCell& cell : _cells) {
			bool hovered = false;

			if (const auto* pocket = std::get_if<Pocket>(&cell.GetId())) {
				hovered = spot.pockets.test(std::to_underlying(*pocket));
			} else if (spot.display_cell.has_value()) {
				const auto* bet = std::get_if<OutsideBetCell>(&cell.GetId());
				hovered = bet != nullptr && *bet == *spot.display_cell;
			}

			cell.SetHovered(hovered);
		}
	}

	void TableLayout::SetWinningPocket(std::optional<Pocket> pocket) noexcept {
		for (TableCell& cell : _cells) {
			cell.SetWinning(false);
		}

		if (!pocket) {
			return;
		}

		const std::size_t pocket_index = std::to_underlying(*pocket);
		for (TableCell& cell : _cells) {
			const auto* cell_pocket = std::get_if<Pocket>(&cell.GetId());
			if (cell_pocket != nullptr && *cell_pocket == *pocket) {
				cell.SetWinning(true);
				break;
			}
		}

		const int number = static_cast<int>(pocket_index);
		if (number < 1 || number > 36) {
			return;
		}

		for (const BetSpot& spot : _bet_spots) {
			if (!spot.display_cell || !spot.pockets.test(pocket_index)) {
				continue;
			}

			for (TableCell& cell : _cells) {
				const auto* bet_cell = std::get_if<OutsideBetCell>(&cell.GetId());
				if (bet_cell != nullptr && *bet_cell == *spot.display_cell) {
					cell.SetWinning(true);
					break;
				}
			}
		}
	}

	bool TableLayout::IsWinningHighlightComplete() const noexcept {
		bool found_winning_cell = false;
		for (const TableCell& cell : _cells) {
			if (!cell.IsWinning()) {
				continue;
			}

			found_winning_cell = true;
			if (!cell.IsWinningAnimationComplete()) {
				return false;
			}
		}

		return found_winning_cell;
	}

	bool TableLayout::IsRed(int number) noexcept {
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

	void TableLayout::MapIdsToBetSpots() {
		if (_chips_by_spot.empty()) {
			Rebuild(_window_width, _window_height);

			for (const auto& spot : _bet_spots) {
				_chips_by_spot.emplace(GetBetSpotId(spot.pockets), 0);
			}
		}
	}

	void TableLayout::AddChipsToSpot(const BetSpot& spot, std::size_t amount) {
		_chips_by_spot.at(GetBetSpotId(spot.pockets)) += amount;
	}

	void TableLayout::RemoveChipsFromSpot(const BetSpot& spot, std::size_t amount) {
		auto& chips = _chips_by_spot.at(GetBetSpotId(spot.pockets));

		if (amount > chips) {
			throw std::runtime_error("Attempt to remove more chips from bet spot than what a spot currently contains");
		}

		chips -= amount;
	}

	std::optional<std::size_t> TableLayout::GetChipsPlacedAtSpot(const BetSpot& spot) {
		const auto id = GetBetSpotId(spot.pockets);

		if (_chips_by_spot.contains(id)) {
			return _chips_by_spot.at(id);
		}

		return std::nullopt;
	}

	std::size_t TableLayout::GetTotalChipsPlaced() {
		std::size_t total = 0;

		for (const auto& [id, amount] : _chips_by_spot) {
			total += amount;
		}

		return total;
	}

	void TableLayout::ClearChipsBySpot() {
		std::ranges::fill(_chips_by_spot | std::views::values, 0);
	}

	void TableLayout::BuildCells() {
		_cells.clear();

		for (int number = 1; number <= 36; ++number) {
			const CellColor color = IsRed(number) ? CellColor::Red : CellColor::Black;
			_cells.emplace_back(static_cast<Pocket>(number), color, Rect{ });
		}

		_cells.emplace_back(Pocket::Zero, CellColor::Green, Rect{ });

		if (_config.double_zero) {
			_cells.emplace_back(Pocket::DoubleZero, CellColor::Green, Rect{ });
		}

		_cells.emplace_back(OutsideBetCell::FirstColumn, CellColor::Green, Rect{ });
		_cells.emplace_back(OutsideBetCell::SecondColumn, CellColor::Green, Rect{ });
		_cells.emplace_back(OutsideBetCell::ThirdColumn, CellColor::Green, Rect{ });
		_cells.emplace_back(OutsideBetCell::FirstDozen, CellColor::Green, Rect{ });
		_cells.emplace_back(OutsideBetCell::SecondDozen, CellColor::Green, Rect{ });
		_cells.emplace_back(OutsideBetCell::ThirdDozen, CellColor::Green, Rect{ });
		_cells.emplace_back(OutsideBetCell::Low, CellColor::Green, Rect{ });
		_cells.emplace_back(OutsideBetCell::Even, CellColor::Green, Rect{ });
		_cells.emplace_back(OutsideBetCell::Red, CellColor::Green, Rect{ });
		_cells.emplace_back(OutsideBetCell::Black, CellColor::Green, Rect{ });
		_cells.emplace_back(OutsideBetCell::Odd, CellColor::Green, Rect{ });
		_cells.emplace_back(OutsideBetCell::High, CellColor::Green, Rect{ });
	}

	void TableLayout::BuildBetSpots() {
		_bet_spots.clear();
		_bet_spots.reserve(256);

		std::array<const TableCell*, 38> pocket_cells{ };
		std::array<std::array<const TableCell*, number_column_count>, number_row_count> number_cells{ };
		for (const TableCell& cell : _cells) {
			if (const auto* pocket = std::get_if<Pocket>(&cell.GetId())) {
				const std::size_t pocket_index = std::to_underlying(*pocket);
				pocket_cells[pocket_index] = &cell;

				const int number = static_cast<int>(std::to_underlying(*pocket));
				if (number >= 1 && number <= 36) {
					number_cells[RowOf(number)][ColumnOf(number)] = &cell;
				}
			}
		}

		const Rect& standard_bounds = pocket_cells[std::to_underlying(Pocket::One)]->GetBounds();
		const float hit_size = std::max(0.0F, std::min(standard_bounds.width, standard_bounds.height) * 0.45F);

		auto TargetAt = [&](float center_x, float center_y) {
			return Rect{
				center_x - hit_size * 0.5F,
				center_y - hit_size * 0.5F,
				hit_size,
				hit_size
			};
		};

		auto VerticalLineAt = [&](float center_x, float top, float bottom) {
			return Rect{
				center_x - hit_size * 0.5F,
				top,
				hit_size,
				std::max(0.0F, bottom - top)
			};
		};

		auto HorizontalLineAt = [&](float left, float right, float center_y) {
			return Rect{
				left,
				center_y - hit_size * 0.5F,
				std::max(0.0F, right - left),
				hit_size
			};
		};

		auto AddSpot = [&](BetType type, Rect bounds, std::optional<OutsideBetCell> display_cell) -> BetSpot& {
			_bet_spots.push_back(BetSpot{ type, bounds, { }, display_cell });
			return _bet_spots.back();
		};

		auto AddPocket = [](BetSpot& spot, Pocket pocket) {
			spot.pockets.set(std::to_underlying(pocket));
		};

		auto GetPocket = [&](int row, int column) {
			return std::get<Pocket>(number_cells[row][column]->GetId());
		};

		for (const TableCell* cell : pocket_cells) {
			if (cell == nullptr) {
				continue;
			}

			const Rect& bounds = cell->GetBounds();
			const float inset_x = std::min(hit_size, bounds.width * 0.25F);
			const float inset_y = std::min(hit_size, bounds.height * 0.25F);
			BetSpot& spot = AddSpot(BetType::Straight,
				Rect{ bounds.x + inset_x, bounds.y + inset_y,
					std::max(0.0F, bounds.width - 2.0F * inset_x),
					std::max(0.0F, bounds.height - 2.0F * inset_y) },
				std::nullopt);
			AddPocket(spot, std::get<Pocket>(cell->GetId()));
		}

		for (int row = 0; row < number_row_count; ++row) {
			for (int column = 0; column < number_column_count; ++column) {
				const Rect& bounds = number_cells[row][column]->GetBounds();
				const Pocket pocket = GetPocket(row, column);

				if (column + 1 < number_column_count) {
					const Rect& right_bounds = number_cells[row][column + 1]->GetBounds();
					const float top = std::max(bounds.y, right_bounds.y);
					const float bottom = std::min(bounds.y + bounds.height, right_bounds.y + right_bounds.height);
					BetSpot& spot = AddSpot(BetType::Split,
						VerticalLineAt((bounds.x + bounds.width + right_bounds.x) * 0.5F, top, bottom),
						std::nullopt);
					AddPocket(spot, pocket);
					AddPocket(spot, GetPocket(row, column + 1));
				}

				if (row + 1 < number_row_count) {
					const Rect& lower_bounds = number_cells[row + 1][column]->GetBounds();
					const float left = std::max(bounds.x, lower_bounds.x);
					const float right = std::min(bounds.x + bounds.width, lower_bounds.x + lower_bounds.width);
					BetSpot& spot = AddSpot(BetType::Split,
						HorizontalLineAt(left, right,
							(bounds.y + bounds.height + lower_bounds.y) * 0.5F),
						std::nullopt);
					AddPocket(spot, pocket);
					AddPocket(spot, GetPocket(row + 1, column));
				}
			}
		}

		for (int row = 0; row + 1 < number_row_count; ++row) {
			for (int column = 0; column + 1 < number_column_count; ++column) {
				const Rect& upper_left = number_cells[row][column]->GetBounds();
				const Rect& upper_right = number_cells[row][column + 1]->GetBounds();
				const Rect& lower_left = number_cells[row + 1][column]->GetBounds();

				BetSpot& spot = AddSpot(BetType::Corner,
					TargetAt((upper_left.x + upper_left.width + upper_right.x) * 0.5F,
						(upper_left.y + upper_left.height + lower_left.y) * 0.5F),
					std::nullopt);
				AddPocket(spot, GetPocket(row, column));
				AddPocket(spot, GetPocket(row, column + 1));
				AddPocket(spot, GetPocket(row + 1, column));
				AddPocket(spot, GetPocket(row + 1, column + 1));
			}
		}

		for (int column = 0; column < number_column_count; ++column) {
			const Rect& top_bounds = number_cells[0][column]->GetBounds();
			const Rect& bottom_bounds = number_cells[number_row_count - 1][column]->GetBounds();
			// Make street and adjacent six-line hit ranges meet without using the full pocket edge
			const float street_hit_width = std::clamp(
				bottom_bounds.width + _config.gap - hit_size,
				hit_size, bottom_bounds.width);
			const float center_x = top_bounds.x + top_bounds.width * 0.5F;

			const float bottom_edge = bottom_bounds.y + bottom_bounds.height;
			BetSpot& spot = AddSpot(BetType::Street,
				HorizontalLineAt(center_x - street_hit_width * 0.5F,
					center_x + street_hit_width * 0.5F, bottom_edge),
				std::nullopt);

			for (int row = 0; row < number_row_count; ++row) {
				AddPocket(spot, GetPocket(row, column));
			}
		}

		for (int column = 0; column + 1 < number_column_count; ++column) {
			const Rect& left_bounds = number_cells[0][column]->GetBounds();
			const Rect& right_bounds = number_cells[0][column + 1]->GetBounds();
			const Rect& bottom_bounds = number_cells[number_row_count - 1][column]->GetBounds();
			const float center_x = (left_bounds.x + left_bounds.width + right_bounds.x) * 0.5F;

			const float bottom_edge = bottom_bounds.y + bottom_bounds.height;
			BetSpot& spot = AddSpot(
				BetType::SixLine, TargetAt(center_x, bottom_edge), std::nullopt);

			for (int row = 0; row < number_row_count; ++row) {
				AddPocket(spot, GetPocket(row, column));
				AddPocket(spot, GetPocket(row, column + 1));
			}
		}

		const TableCell* zero_cell = pocket_cells[std::to_underlying(Pocket::Zero)];
		const TableCell* double_zero_cell = pocket_cells[std::to_underlying(Pocket::DoubleZero)];

		if (zero_cell != nullptr) {
			const Rect& zero_bounds = zero_cell->GetBounds();
			for (const TableCell* zero_pocket : { zero_cell, double_zero_cell }) {
				if (zero_pocket == nullptr) {
					continue;
				}

				const Rect& zero_pocket_bounds = zero_pocket->GetBounds();
				for (int row = 0; row < number_row_count; ++row) {
					const Rect& number_bounds = number_cells[row][0]->GetBounds();
					const float overlap_top = std::max(zero_pocket_bounds.y, number_bounds.y);
					const float overlap_bottom = std::min(
						zero_pocket_bounds.y + zero_pocket_bounds.height,
						number_bounds.y + number_bounds.height);

					if (overlap_bottom <= overlap_top) {
						continue;
					}

					BetSpot& spot = AddSpot(BetType::Split,
						VerticalLineAt(
							(zero_pocket_bounds.x + zero_pocket_bounds.width + number_bounds.x) * 0.5F,
							overlap_top, overlap_bottom),
						std::nullopt);
					AddPocket(spot, std::get<Pocket>(zero_pocket->GetId()));
					AddPocket(spot, GetPocket(row, 0));
				}
			}

			const Rect& first_number_bounds = number_cells[0][0]->GetBounds();
			const float zero_edge_x = (zero_bounds.x + zero_bounds.width + first_number_bounds.x) * 0.5F;
			// clang-format off
			const float upper_trio_y =
				(number_cells[0][0]->GetBounds().y + number_cells[1][0]->GetBounds().y +
					number_cells[0][0]->GetBounds().height) * 0.5F;
			const float lower_trio_y =
				(number_cells[1][0]->GetBounds().y + number_cells[2][0]->GetBounds().y +
					number_cells[1][0]->GetBounds().height) * 0.5F;
			// clang-format on

			if (double_zero_cell == nullptr) {
				BetSpot& zero_one_two =
					AddSpot(BetType::Trio, TargetAt(zero_edge_x, lower_trio_y), std::nullopt);
				AddPocket(zero_one_two, Pocket::Zero);
				AddPocket(zero_one_two, Pocket::One);
				AddPocket(zero_one_two, Pocket::Two);

				BetSpot& zero_two_three =
					AddSpot(BetType::Trio, TargetAt(zero_edge_x, upper_trio_y), std::nullopt);
				AddPocket(zero_two_three, Pocket::Zero);
				AddPocket(zero_two_three, Pocket::Two);
				AddPocket(zero_two_three, Pocket::Three);

				const TableCell* first_dozen_cell = nullptr;
				for (const TableCell& cell : _cells) {
					const auto* bet = std::get_if<OutsideBetCell>(&cell.GetId());
					if (bet != nullptr && *bet == OutsideBetCell::FirstDozen) {
						first_dozen_cell = &cell;
						break;
					}
				}

				if (first_dozen_cell != nullptr) {
					const Rect& one_bounds = pocket_cells[std::to_underlying(Pocket::One)]->GetBounds();
					const Rect& first_dozen_bounds = first_dozen_cell->GetBounds();
					const float corner_y =
						(one_bounds.y + one_bounds.height + first_dozen_bounds.y) * 0.5F;

					// The first-four target straddles the table corner; its lower-left quadrant is outside the felt.
					BetSpot& first_four = AddSpot(BetType::Corner, TargetAt(zero_edge_x, corner_y), std::nullopt);
					AddPocket(first_four, Pocket::Zero);
					AddPocket(first_four, Pocket::One);
					AddPocket(first_four, Pocket::Two);
					AddPocket(first_four, Pocket::Three);
				}
			} else {
				const Rect& double_zero_bounds = double_zero_cell->GetBounds();
				BetSpot& zero_double_zero_split = AddSpot(BetType::Split,
					HorizontalLineAt(
						std::max(zero_bounds.x, double_zero_bounds.x),
						std::min(zero_bounds.x + zero_bounds.width,
							double_zero_bounds.x + double_zero_bounds.width),
						(zero_bounds.y + zero_bounds.height + double_zero_bounds.y) * 0.5F),
					std::nullopt);
				AddPocket(zero_double_zero_split, Pocket::Zero);
				AddPocket(zero_double_zero_split, Pocket::DoubleZero);

				BetSpot& zero_two_three =
					AddSpot(BetType::Trio, TargetAt(zero_edge_x, upper_trio_y), std::nullopt);
				AddPocket(zero_two_three, Pocket::Zero);
				AddPocket(zero_two_three, Pocket::Two);
				AddPocket(zero_two_three, Pocket::Three);

				const float zero_double_zero_y =
					(zero_bounds.y + zero_bounds.height + double_zero_bounds.y) * 0.5F;
				BetSpot& zero_double_zero_two =
					AddSpot(BetType::Trio, TargetAt(zero_edge_x, zero_double_zero_y), std::nullopt);
				AddPocket(zero_double_zero_two, Pocket::Zero);
				AddPocket(zero_double_zero_two, Pocket::DoubleZero);
				AddPocket(zero_double_zero_two, Pocket::Two);

				BetSpot& double_zero_one_two =
					AddSpot(BetType::Trio, TargetAt(zero_edge_x, lower_trio_y), std::nullopt);
				AddPocket(double_zero_one_two, Pocket::DoubleZero);
				AddPocket(double_zero_one_two, Pocket::One);
				AddPocket(double_zero_one_two, Pocket::Two);

				const Rect& one_bounds = number_cells[number_row_count - 1][0]->GetBounds();
				const float basket_y = one_bounds.y + one_bounds.height + _config.gap * 0.5F;
				BetSpot& basket = AddSpot(BetType::Basket, TargetAt(zero_edge_x, basket_y), std::nullopt);
				AddPocket(basket, Pocket::Zero);
				AddPocket(basket, Pocket::DoubleZero);
				AddPocket(basket, Pocket::One);
				AddPocket(basket, Pocket::Two);
				AddPocket(basket, Pocket::Three);
			}
		}

		const auto IsCovered = [&](OutsideBetCell bet, int number) {
			switch (bet) {
				case OutsideBetCell::FirstDozen:
					return number >= 1 && number <= 12;
				case OutsideBetCell::SecondDozen:
					return number >= 13 && number <= 24;
				case OutsideBetCell::ThirdDozen:
					return number >= 25 && number <= 36;
				case OutsideBetCell::FirstColumn:
					return RowOf(number) == 0;
				case OutsideBetCell::SecondColumn:
					return RowOf(number) == 1;
				case OutsideBetCell::ThirdColumn:
					return RowOf(number) == 2;
				case OutsideBetCell::Low:
					return number <= 18;
				case OutsideBetCell::Even:
					return number % 2 == 0;
				case OutsideBetCell::Red:
					return IsRed(number);
				case OutsideBetCell::Black:
					return !IsRed(number);
				case OutsideBetCell::Odd:
					return number % 2 != 0;
				case OutsideBetCell::High:
					return number >= 19;
				default:
					std::unreachable();
			}
		};

		const auto TypeOf = [](OutsideBetCell bet) {
			switch (bet) {
				case OutsideBetCell::FirstDozen:
				case OutsideBetCell::SecondDozen:
				case OutsideBetCell::ThirdDozen:
					return BetType::Dozen;
				case OutsideBetCell::FirstColumn:
				case OutsideBetCell::SecondColumn:
				case OutsideBetCell::ThirdColumn:
					return BetType::Column;
				default:
					return BetType::EvenMoney;
			}
		};

		for (const TableCell& cell : _cells) {
			const auto* bet = std::get_if<OutsideBetCell>(&cell.GetId());
			if (bet == nullptr) {
				continue;
			}

			BetSpot& spot = AddSpot(TypeOf(*bet), cell.GetBounds(), *bet);
			for (int number = 1; number <= 36; ++number) {
				if (IsCovered(*bet, number)) {
					AddPocket(spot, static_cast<Pocket>(number));
				}
			}
		}
	}
} // namespace roulette
