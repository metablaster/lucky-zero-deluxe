/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file version.hpp
 * @brief Project version
 */

#ifndef VERSION_HPP
#define VERSION_HPP

namespace roulette {
	inline static constexpr unsigned MAJOR = 0;
	inline static constexpr unsigned MINOR = 1;
	inline static constexpr unsigned REVISION = 0;
	inline static constexpr unsigned PATCH = 0;

	[[nodiscard]] inline static std::string GetVersionString() {
		std::string version = "v" + std::to_string(MAJOR) + "." + std::to_string(MINOR) + "." + std::to_string(REVISION);
		if (PATCH > 0) {
			version += " patch " + std::to_string(PATCH);
		}

		return version;
	};
} // namespace roulette

#endif // VERSION_HPP
