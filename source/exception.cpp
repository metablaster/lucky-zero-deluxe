/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file exception.hpp
 * @brief vkException class definition
 */

#include "pch.hpp"                        // Precompiled header

#include "exception.hpp"                  // Main header

#include <vulkan/vk_enum_string_helper.h> // string_VkResult

#include <source_location>                // std::source_location

namespace roulette {
	vkException::vkException(const std::string& message, const VkResult& result, const std::source_location location) {
		_message = std::string(message) + " " + string_VkResult(result) + " " + location.function_name();
	}
} // namespace roulette
