/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file dynamic.hpp
 * @brief Shared library export macros
 */

#ifndef DYNAMIC_HPP
#define DYNAMIC_HPP

#ifdef __linux__

	#ifdef COMPILE_ROULETTE_SHARED
		#define ROULETTE_EXPORT __attribute__((visibility("default")))
		#define ROULETTE_LOCAL __attribute__((visibility("hidden")))
	#else
		#define ROULETTE_EXPORT
		#define ROULETTE_LOCAL
	#endif // COMPILE_ROULETTE_SHARED

#elif defined _WIN32

	#ifdef COMPILE_ROULETTE_SHARED
		#define ROULETTE_EXPORT __declspec(dllexport)
	#elif defined(LINK_ROULETTE)
		#define ROULETTE_EXPORT __declspec(dllimport)
	#else  // Not dealing with dynamic library
		#define ROULETTE_EXPORT
	#endif // COMPILE_ROULETTE_SHARED

	#define ROULETTE_LOCAL

#endif

#endif // DYNAMIC_HPP
