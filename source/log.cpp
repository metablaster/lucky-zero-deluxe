/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file log.cpp
 * @brief Log class definition
 */

#include "pch.hpp" // Precompiled header

#include "log.hpp" // Main header

#ifdef __linux__
	#include <pwd.h>    // getpwuid
	#include <time.h>   // localtime_r
	#include <unistd.h> // getuid
#endif

#include <chrono>          // std::chrono
#include <cstdlib>         // std::getenv
#include <ctime>           // std::time_t, std::tm
#include <filesystem>      // std::filesystem
#include <iomanip>         // std::put_time
#include <iostream>        // std::cerr, std::endl
#include <source_location> // std::source_location
#include <sstream>         // std::ostringstream

namespace roulette {
	Log log = Log("roulette.log");

	Log::Log(const std::string& filename) {
#ifdef ROULETTE_NDEBUG
		std::filesystem::path home_dir;

	#ifdef __linux__
		if (const char* home = std::getenv("HOME")) {
			home_dir = home;
		} else if (passwd* entry = getpwuid(getuid()); entry && entry->pw_dir) {
			home_dir = entry->pw_dir;
		}
	#elif defined _WIN32
		if (const char* home = std::getenv("HOME")) {
			home_dir = home;
		} else if (const char* user_profile = std::getenv("USERPROFILE")) {
			home_dir = user_profile;
		}
	#endif
#endif // ROULETTE_NDEBUG
		std::filesystem::path log_path{ filename };
#ifdef ROULETTE_NDEBUG
		if (log_path.is_relative()) {
			if (home_dir.empty()) {
				std::cerr << "Could not determine home directory" << std::endl;
				return;
			}

			log_path = home_dir / ".roulette" / log_path;
			std::filesystem::create_directories(log_path.parent_path());
		}
#endif // ROULETTE_NDEBUG
		file.open(log_path, std::ios::binary);

		if (file.fail()) {
			std::cerr << "Failed to open log file " << log_path << std::endl;
		}
	}

	Log::~Log() {
		file.close();
	}

	void Log::write(const std::string_view label, const std::string_view message,
		const char* function, const std::source_location location) {
		file << label << Log::timestamp() << " "
			 << std::filesystem::path(location.file_name()).filename().string()
			 << " (" << location.line() << ':' << location.column() << ") "
			 << function << ": "
			 << message << std::endl;
	}

	std::string Log::timestamp() {
		const auto now = std::chrono::system_clock::now();
		const std::time_t time = std::chrono::system_clock::to_time_t(now);

		std::tm local{ };
		if (localtime_r(&time, &local) == nullptr) {
			return { };
		}

		std::ostringstream stream;
		stream << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
		return stream.str();
	}
} // namespace roulette
