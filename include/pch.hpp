/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file pch.hpp
 * @brief This is a precompiled header file
 * Files listed below are compiled only once, improving build performance for future builds
 * This also affects intelliSense performance, including code completion and code browsing features
 * However, files listed here are ALL re-compiled if any one of them is updated between builds
 * Do not add files here that you will be updating frequently as this negates the performance advantage
 */

#ifndef PCH_HPP
#define PCH_HPP

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>                       // window.hpp
#include <imgui/backends/imgui_impl_glfw.h>   // window.cpp
#include <imgui/backends/imgui_impl_vulkan.h> // window.cpp
#include <imgui/imgui.h>                      // window.cpp
// #include <vulkan/vulkan.h>                    // Vulkan API's

#ifdef __linux__
	#include <pwd.h>    // log.cpp (getpwuid)
	#include <time.h>   // log.cpp (localtime_r)
	#include <unistd.h> // log.cpp (getuid), software.cpp (access)
#endif

#include <vulkan/vk_enum_string_helper.h> // exception.cpp (string_VkResult)

// #define VMA_IMPLEMENTATION (defined in pch.cpp)
#include "vk_mem_alloc.h" // VmaAllocator

// #define STB_IMAGE_IMPLEMENTATION (if not linking to stb lib)
#include <stb/stb_image.h> // window.cpp
// #define STB_RECT_PACK_IMPLEMENTATION (if not linking to stb lib)
#include <stb/stb_rect_pack.h> // FontRenderer.cpp
// #define STB_TRUETYPE_IMPLEMENTATION (if not linking to stb lib)
#include <stb/stb_truetype.h> // FontRenderer.cpp

#include <algorithm>          // window.cpp (std::clamp)
#include <array>              // RouletteGridLayout.cpp (std::array)
#include <bitset>             // RouletteGridLayout.hpp (std::bitset)
#include <cassert>            // window.cpp (assert)
#include <chrono>             // log.cpp
#include <cmath>              // ImageRenderer.cpp (std::abs)
#include <cstddef>            // texture.cpp (std::size_t)
#include <cstdint>            // window.cpp (UINT32_MAX)
#include <cstdlib>            // log.cpp
#include <cstring>            // window.cpp (memcpy)
#include <ctime>              // log.cpp
#include <filesystem>         // log.cpp pipeline.cpp
#include <fstream>            // log.cpp, window.cpp (ReadFile)
#include <functional>         // FrameRenderer.hpp (std::function)
#include <initializer_list>   // RouletteGridLayout.cpp (initializer-list range loops)
#include <iomanip>            // log.cpp
#include <iostream>           // log.cpp
#include <iterator>           // VulkanContext.cpp (std::istreambuf_iterator)
#include <limits>             // Swapchain.cpp (std::numeric_limits)
#include <memory>             // ImageRenderer (std::unique_ptr)
#include <optional>           // VulkanContext.cpp (std::optional)
#include <set>                // VulkanContext.cpp (std::set)
#include <source_location>    // log.cpp
#include <sstream>            // log.cpp
#include <stdexcept>          // pipeline.cpp
#include <string>             // log.cpp (std::string)
#include <string_view>        // FontRenderer.hpp (std::string_view)
#include <system_error>       // VulkanContext.cpp (std::error_code)
#include <utility>            // window.hpp (std::optional)
#include <variant>            // TableCell.hpp (std::variant)
#include <vector>             // GridRenderer.cpp (std::vector)

#pragma GCC diagnostic pop

#endif // PCH_HPP
