/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file NumberCell.cpp
 * @brief NumberCell class definition
 */

#include "pch.hpp"        // Precompiled header

#include "NumberCell.hpp" // Main header

namespace roulette {
	NumberCell::NumberCell(int number, CellColor color, Rect bounds) :
		_number(number),
		_color(color),
		_bounds(bounds) { }

	bool NumberCell::HitTest(float mouse_x, float mouse_y) const noexcept {
		return _bounds.contains(mouse_x, mouse_y);
	}

	CellInstance NumberCell::ToInstance() const noexcept {
		CellInstance inst{ };
		inst.position[0] = _bounds.x;
		inst.position[1] = _bounds.y;
		inst.size[0] = _bounds.width;
		inst.size[1] = _bounds.height;
		inst.number = static_cast<int32_t>(_number);

		switch (_color) {
			case CellColor::Red:
				inst.color[0] = 0.70;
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
		if (_hovered) inst.flags |= std::to_underlying(CellFlags::Hovered);
		if (_winning) inst.flags |= std::to_underlying(CellFlags::Winning);
		return inst;
	}
} // namespace roulette
