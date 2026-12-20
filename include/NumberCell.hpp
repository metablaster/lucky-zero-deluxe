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
	enum class CellColor : uint8_t {
		Red,
		Black,
		Green
	};

	struct Rect {
		float x = 0.0F;
		float y = 0.0F;
		float width = 0.0F;
		float height = 0.0F;

		bool contains(float px, float py) const {
			return px >= x && px < x + width && py >= y && py < y + height;
		}
	};

	// Plain-data struct uploaded to the GPU as the per-instance vertex buffer.
	// Layout must match the instance attributes in the pipeline configuration.
	struct CellInstance {
		float position[2];
		float size[2];
		float color[4];
		uint32_t flags; // bit 0: hovered, bit 1: winning
	};

	enum class CellFlags : uint32_t {
		Hovered = 1U << 0,
		Winning = 1U << 1
	};

	class NumberCell {
	public:
		NumberCell() = delete;

		NumberCell(int number, CellColor color, Rect bounds);

		~NumberCell() = default;

		inline int number() const {
			return _number;
		}

		inline CellColor GetColor() const {
			return _color;
		}

		inline const Rect& GetBounds() const {
			return _bounds;
		}

		inline void SetBounds(const Rect& bounds) {
			_bounds = bounds;
		}

		inline void SetHovered(bool hovered) {
			_hovered = hovered;
		}

		inline void SetWinning(bool winning) {
			_winning = winning;
		}

		inline bool IsHovered() const {
			return _hovered;
		}

		inline bool IsWinning() const {
			return _winning;
		}

		bool HitTest(float mouse_x, float mouse_y) const;

		CellInstance ToInstance() const;

	private:
		int _number;
		CellColor _color;
		Rect _bounds;
		bool _hovered = false;
		bool _winning = false;
	};
} // namespace roulette

#endif // NUMBER_CELL_HPP
