/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file exception.hpp
 * @brief vkException class declaration
 */

#ifndef EXCEPTION_HPP
#define EXCEPTION_HPP

#include <vulkan/vulkan.h> // VkResult

#include <string>          // std::string

namespace roulette {
	/**
	 * @class vkException
	 * @brief Custom exception class for VkResult
	 */
	class vkException {
	private:
		std::string _message; ///< Exception message

	public:
		/** @brief Destructor */
		~vkException() = default;

		/** @brief Default constructor */
		vkException() = delete;

		/** @brief Construct from VkResult */
		vkException(const std::string& message, const VkResult& result);

		/** @brief Copy constructor */
		vkException(const vkException& other) = default;

		/** @brief Move constructor */
		vkException(vkException&& other) = default;

		/** @brief Copy assignment */
		vkException& operator=(const vkException&) = default;

		/** @brief Move assignment */
		vkException& operator=(vkException&&) = default;

		/** @brief Get the error string */
		[[nodiscard]] inline const std::string& message() const {
			return _message;
		}
	};
} // namespace roulette

#endif // EXCEPTION_HPP
