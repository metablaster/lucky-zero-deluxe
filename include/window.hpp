/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file window.hpp
 * @brief Window class declaration
 */

#ifndef WINDOW_HPP
#define WINDOW_HPP

#include "ChipLayout.hpp"       // ChipLayout
#include "FontRenderer.hpp"     // FontRenderer
#include "FrameRenderer.hpp"    // FrameRenderer
#include "QuadMesh.hpp"         // QuadMesh
#include "SpriteController.hpp" // SpriteController
#include "SpritePipeline.hpp"   // SpritePipeline
#include "TableLayout.hpp"      // TableLayout, Rect, Pocket
#include "TableRenderer.hpp"    // TableRenderer
#include "VulkanContext.hpp"    // VulkanContext
#include "WheelController.hpp"  // WheelController, WheelDefinition
#include "pipeline.hpp"         // Pipeline
#include "swapchain.hpp"        // Swapchain

#include <vulkan/vulkan.h>      // Vulkan API

#include <cstddef>              // std::size_t
#include <optional>             // std::optional
#include <string>               // std::string
#include <vector>               // std::vector

struct GLFWwindow;

namespace roulette {
	/**
	 * @brief Owns the GLFW window and the UI, and runs the main loop
	 *
	 * Vulkan device setup is delegated to VulkanContext, swapchain management to
	 * Swapchain and per-frame rendering to FrameRenderer.
	 * Window handles input, ImGui and the event loop
	 */
	class Window {
	public:
		static constexpr float default_chip_drift_speed = ChipLayout::default_drop_speed;    ///< Compatibility alias for drop speed
		static constexpr float default_chip_return_speed = ChipLayout::default_return_speed; ///< Default invalid-drop return speed

		/**
		 * @brief Creates the window and all Vulkan and UI state
		 * @param width Initial client width in pixels
		 * @param height Initial client height in pixels
		 * @param title Window title
		 * @throw std::invalid_argument if chip or wheel animation settings are invalid
		 * @throw std::runtime_error or vkException on initialization failure
		 */
		Window(int width, int height, const std::string& title);

		/** @brief Releases all resources in dependency order */
		~Window();

		/**
		 * @brief Copy constructor disabled
		 */
		Window(const Window&) = delete;

		/**
		 * @brief Copy assignment disabled
		 */
		Window& operator=(const Window&) = delete;

		static constexpr int min_width = 1'400; ///< Minimum window width in pixels
		static constexpr int min_height = 600;  ///< Minimum window height in pixels

		/**
		 * @brief Set the Window icon
		 *
		 * @param path Path to the icon image file (PNG, JPEG, etc.),
		 * 			   can be relative to the current working directory or absolute
		 * @return true if the icon was successfully loaded and set, otherwise false
		 */
		bool SetWindowIcon(const std::string& path);

		/** @brief Returns the value of the close flag of this window */
		[[nodiscard]] int ShouldClose();

		/** @brief Returns underlaying GLFW window handle */
		[[nodiscard]] GLFWwindow* GetHandle() const noexcept {
			return _window;
		}

		/** @brief Processes all pending events of this window */
		void PollEvents();

		[[nodiscard]] bool ConsumeFramebufferResized() noexcept;

		void RequestClose() noexcept;

	private:
		/** @brief Marks the swapchain as needing recreation */
		void OnResize();

		static void FramebufferResizeCallback(GLFWwindow* window, int width, int height);

		/** @brief GLFW error callback */
		static void glfwErrorCallback(int code, const char* description);

		/** @brief Releases all resources, safe to call more than once */
		void Destroy();

		/*
		 * Declared in dependency order, Destroy() releases them in reverse
		 */

		GLFWwindow* _window = nullptr;     ///< Window the swapchain presents to
		bool _framebuffer_resized = false; ///< Whether the window was resized
	};
} // namespace roulette

#endif // WINDOW_HPP
