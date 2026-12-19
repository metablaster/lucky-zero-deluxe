/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file log.hpp
 * @brief Log class declaration
 */

#ifndef LOG_HPP
#define LOG_HPP

#include "dynamic.hpp"     // ROULETTE_EXPORT

#include <fstream>         // std::ofstream
#include <source_location> // std::source_location
#include <string>          // std::string_view

namespace roulette {
	/**
	 * @class Log
	 * @brief Logging class
	 */
	class ROULETTE_EXPORT Log {
	private:
		/**
		 * @brief file handle
		 */
		std::ofstream file;

		/**
		 * @brief Gets the formated date and time
		 *
		 * @return std::string
		 */
		static std::string timestamp();

	public:
		/**
		 * @brief Writes message to log file
		 *
		 * @param label Message label, e.g. ERROR, WARNING, INFO etc.
		 * @param message The actual message to log
		 * @param location Used to log filename, line and function name
		 */
		void write(const std::string_view label, const std::string_view message,
			const char* function, const std::source_location location = std::source_location::current());

		/**
		 * @brief Construct a new Log object
		 *
		 * @param filename Log file name
		 */
		Log(const std::string& filename);

		/**
		 * @brief Destroy the Log object
		 */
		~Log();
	};

	/**
	 * @brief Log object used to write to log file
	 */
	extern Log log;

	/**
	 * @brief Macro to write error message to log file
	 * @param message Message to write
	 */
#define log_error(message) roulette::log.write("ERROR: ", message, __func__);

	/**
	 * @brief Macro to write warning message to log file
	 * @param message Message to write
	 */
#define log_warning(message) roulette::log.write("WARNING: ", message, __func__);

	/**
	 * @brief Macro to write info message to log file
	 * @param message Message to write
	 */
#define log_info(message) roulette::log.write("INFO: ", message, __func__);
} // namespace roulette

#endif // LOG_HPP
