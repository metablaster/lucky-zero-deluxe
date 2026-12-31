/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file chip.cpp
 * @brief Chip data defintions
 */

#include "pch.hpp"  // Precompiled header

#include "chip.hpp" // Main header

#include <utility>  // std::to_underlying

namespace roulette {
	std::size_t ChipIndexToValue(std::size_t index) {
		switch (index) {
			case 0:
				return std::to_underlying(ChipDenomination::Chip1);
			case 1:
				return std::to_underlying(ChipDenomination::Chip5);
			case 2:
				return std::to_underlying(ChipDenomination::Chip25);
			case 3:
				return std::to_underlying(ChipDenomination::Chip50);
			case 4:
				return std::to_underlying(ChipDenomination::Chip100);
			default:
				std::unreachable();
		}
	}
} // namespace roulette
