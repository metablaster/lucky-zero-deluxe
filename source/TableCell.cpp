/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file TableCell.cpp
 * @brief TableCell class definition
 */

#include "pch.hpp"       // Precompiled header

#include "TableCell.hpp" // Main header

#include <chrono>        // std::chrono
#include <string>        // std::string, std::to_string
#include <utility>       // std::move, std::unreachable
#include <variant>       // std::get, std::get_if

namespace roulette {
	namespace {
		// Total time the winning highlight blinks
		constexpr auto winning_blink_duration = std::chrono::seconds{ 3 };
		// Duration of each visible or hidden blink phase
		constexpr auto winning_blink_phase = std::chrono::milliseconds{ 250 };
	} // namespace

	TableCell::TableCell(CellId id, CellColor color, Rect bounds) :
		_id(std::move(id)),
		_color(color),
		_bounds(bounds) { }

	std::string TableCell::GetLabel() const {
		if (const auto* pocket = std::get_if<Pocket>(&_id)) {
			if (*pocket == Pocket::DoubleZero) {
				return "00";
			}

			return std::to_string(std::to_underlying(*pocket));
		}

		switch (std::get<OutsideBetCell>(_id)) {
			case OutsideBetCell::FirstDozen:
				return "1st 12";
			case OutsideBetCell::SecondDozen:
				return "2nd 12";
			case OutsideBetCell::ThirdDozen:
				return "3rd 12";
			case OutsideBetCell::FirstColumn:
			case OutsideBetCell::SecondColumn:
			case OutsideBetCell::ThirdColumn:
				return "2 to 1";
			case OutsideBetCell::Low:
				return "1 to 18";
			case OutsideBetCell::Even:
				return "EVEN";
			case OutsideBetCell::Red:
				return "";
			case OutsideBetCell::Black:
				return "";
			case OutsideBetCell::Odd:
				return "ODD";
			case OutsideBetCell::High:
				return "19 to 36";
			default:
				std::unreachable();
		}
	}

	void TableCell::SetWinning(bool winning) noexcept {
		if (winning && !_winning) {
			_winning_started = std::chrono::steady_clock::now();
		}

		_winning = winning;
	}

	bool TableCell::IsWinningAnimationComplete() const noexcept {
		return _winning &&
			   std::chrono::steady_clock::now() -
			   _winning_started >= winning_blink_duration;
	}

	bool TableCell::HitTest(float mouse_x, float mouse_y) const noexcept {
		return _bounds.contains(mouse_x, mouse_y);
	}

	CellInstance TableCell::ToInstance() const noexcept {
		CellInstance inst{ };
		inst.position[0] = _bounds.x;
		inst.position[1] = _bounds.y;
		inst.size[0] = _bounds.width;
		inst.size[1] = _bounds.height;

		switch (_color) {
			case CellColor::Red:
				inst.color[0] = 0.70F;
				inst.color[1] = 0.02F;
				inst.color[2] = 0.03F;
				break;
			case CellColor::Black:
				inst.color[0] = 0.0F;
				inst.color[1] = 0.0F;
				inst.color[2] = 0.0F;
				break;
			case CellColor::Green:
				inst.color[0] = 0.0F;
				inst.color[1] = 0.34F;
				inst.color[2] = 0.12F;
				break;
		}

		inst.color[3] = 1.0F;
		inst.flags = 0;

		if (_hovered) {
			inst.flags |= std::to_underlying(CellFlags::Hovered);
		}

		if (_winning) {
			const auto elapsed = std::chrono::steady_clock::now() - _winning_started;
			if (elapsed < winning_blink_duration) {
				const auto elapsed_ms =
					std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();

				if ((elapsed_ms / winning_blink_phase.count()) % 2 != 0) {
					inst.flags |= std::to_underlying(CellFlags::Winning);
				}
			}
		}

		if (const auto* bet_cell = std::get_if<OutsideBetCell>(&_id)) {
			if (*bet_cell == OutsideBetCell::Red) {
				inst.flags |= std::to_underlying(CellFlags::RedDiamond);
			} else if (*bet_cell == OutsideBetCell::Black) {
				inst.flags |= std::to_underlying(CellFlags::BlackDiamond);
			}
		}

		return inst;
	}
} // namespace roulette
