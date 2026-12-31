/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file bet.hpp
 * @brief Chip and Bet data declarations
 */

#ifndef BET_HPP
#define BET_HPP

#include <cstdint> // std::size_t

namespace roulette {
	/** @brief A chip index copy committed to a specific wager target */
	struct Bet {
		std::size_t index;     ///< Palette chip index
		std::size_t bet_index; ///< Index into the current wager bounds
	};

	enum class ChipDenomination : std::size_t {
		Chip1   = 1,  ///< $1 chip
		Chip5   = 5,  ///< $5 chip
		Chip25  = 25, ///< $25 chip
		Chip50  = 50, ///< $50 chip
		Chip100 = 100 ///< $100 chip
	};

	/**
	 * @brief Convert chip palette index to its denomination
	 *
	 * @param index Chip palette index
	 * @return ChipDenomination
	 */
	[[nodiscard]] std::size_t ChipIndexToValue(std::size_t index);
} // namespace roulette

#endif // BET_HPP
