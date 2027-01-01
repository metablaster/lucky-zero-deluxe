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

#include "ChipLayout.hpp" // ChipLayout

#include <string>         // std::string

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
		static constexpr int min_width = 1'400; ///< Minimum window width in pixels
		static constexpr int min_height = 550;  ///< Minimum window height in pixels

		/** @brief Default constructor is disabled */
		Window() = delete;

		/**
		 * @brief Creates the window and all Vulkan and UI state
		 * @param width Initial client width in pixels
		 * @param height Initial client height in pixels
		 * @param title Window title
		 * @throw std::invalid_argument if chip or wheel animation settings are invalid
		 * @throw std::runtime_error or vkException on initialization failure
		 */
		Window(const std::string& title, int width = min_width, int height = min_height);

		/** @brief Releases all resources in dependency order */
		~Window();

		/** @brief Copy constructor is disabled */
		Window(const Window&) = delete;

		/** @brief Copy assignment is disabled */
		Window& operator=(const Window&) = delete;

		/** @brief Move constructor is disabled */
		Window(Window&&) = delete;

		/** @brief Move assignment is disabled */
		Window& operator=(Window&&) = delete;

		/**
		 * @brief Set the Window icon
		 *
		 * @param path Path to the icon image file (PNG, JPEG, etc.),
		 * 			   can be relative to the current working directory or absolute
		 * @return true if the icon was successfully loaded and set, otherwise false
		 */
		bool SetWindowIcon(const std::string& path);

		/** @brief Returns the value of the close flag of this window */
		[[nodiscard]] int ShouldClose() const noexcept;

		/** @brief Processes all pending events of this window */
		void PollEvents() noexcept;

		[[nodiscard]] bool ConsumeFramebufferResized() noexcept;

		/** @brief Requests the window to be closed */
		void RequestClose() noexcept;

		/** @brief Enters full-screen mode */
		void EnterFullScreen();

		/** @brief Exits full-screen mode */
		static void ExitFullScreen(GLFWwindow* window);

		/** @brief Returns whether the window is in full-screen mode */
		[[nodiscard]] bool IsFullScreen() const noexcept {
			return _is_full_screen;
		}

		/** @brief Returns underlaying GLFW window handle */
		[[nodiscard]] GLFWwindow* GetHandle() const noexcept {
			return _window;
		}

	private:
		/** @brief Marks the swapchain as needing recreation */
		void OnResize() noexcept;

		/** @brief GLFW framebuffer resize callback */
		static void FramebufferResizeCallback(GLFWwindow* window, int width, int height);

		/** @brief GLFW error callback */
		static void glfwErrorCallback(int code, const char* description);

		/** @brief GLFW keyboard input callback */
		static void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);

		/** @brief Releases owned resources in reverse dependency order, safe to call more than once */
		void Destroy() noexcept;

		/*
		 * Declared in dependency order, Destroy() releases owned members in reverse
		 */

	private:
		GLFWwindow* _window = nullptr;     ///< Window the swapchain presents to
		bool _framebuffer_resized = false; ///< Whether the window was resized
		int saved_x = 0;                   ///< Window X position to restore from full screen
		int saved_y = 0;                   ///< Window Y position to restore from full screen
		int saved_width = 0;               ///< Window width to restore from full screen
		int saved_height = 0;              ///< Window heigh to restore from full screen
		bool _is_full_screen = false;      ///< Status whether window is in full screen
	};
} // namespace roulette

#endif // WINDOW_HPP
