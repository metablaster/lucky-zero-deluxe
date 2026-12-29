/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file log.hpp
 * @brief Log class declaration
 */

#ifndef LOG_HPP
#define LOG_HPP

#include <fstream>         // std::ofstream
#include <source_location> // std::source_location
#include <string>          // std::string
#include <string_view>     // std::string_view

namespace roulette {
	/**
	 * @class Log
	 * @brief Logging class
	 */
	class Log {
	public:
		/** @brief Default constructor is disabled */
		Log() = delete;

		/**
		 * @brief Construct a new Log object
		 *
		 * @param filename Log file name
		 */
		Log(const std::string& filename);

		/** @brief Log destructor */
		~Log();

		/** @brief Copy constructor is disabled */
		Log(const Log&) = delete;

		/** @brief Copy assignment is disabled */
		Log& operator=(const Log&) = delete;

		/** @brief Move constructor is disabled */
		Log(Log&&) = delete;

		/** @brief Move assignment is disabled */
		Log& operator=(Log&&) = delete;

		/**
		 * @brief Writes message to log file
		 *
		 * @param label Message label, e.g. ERROR, WARNING, INFO etc.
		 * @param message The actual message to log
		 * @param location Used to log filename, line and function name
		 */
		void write(const std::string_view label, const std::string_view message,
			const char* function, const std::source_location location = std::source_location::current());

	private:
		/**
		 * @brief Gets the formated date and time
		 *
		 * @return std::string
		 */
		[[nodiscard]] static std::string timestamp();

		std::ofstream file; ///< file handle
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
