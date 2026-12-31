/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file window.cpp
 * @brief Window class definition
 */

#include "pch.hpp"       // Precompiled header

#include "window.hpp"    // Main header

#include "exception.hpp" // vkException

#ifndef GLFW_INCLUDE_VULKAN
	#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>    // GLFW API
#include <stb/stb_image.h> // stbi_load, stbi_image_free

#include <cmath>           // std::isfinite
#include <iostream>        // std::cerr, std::endl
#include <stdexcept>       // std::invalid_argument, std::runtime_error

namespace roulette {
	Window::Window(const std::string& title, int width, int height) {
		if (!std::isfinite(ChipLayout::default_drop_speed) ||
			ChipLayout::default_drop_speed <= 0.0F ||
			!std::isfinite(ChipLayout::default_return_speed) ||
			ChipLayout::default_return_speed <= 0.0F) {
			throw std::invalid_argument("Chip drift speeds must be positive and finite");
		}

		glfwSetErrorCallback(Window::glfwErrorCallback);

		if (glfwVulkanSupported() != GLFW_TRUE) {
			Destroy();
			throw std::runtime_error("Vulkan loader or ICD not found");
		}

		// Tell GLFW not to create an OpenGL context
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

		_window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
		if (_window == nullptr) {
			Destroy();
			throw std::runtime_error("Failed to create GLFW window");
		}

		glfwSetWindowUserPointer(_window, this);
		glfwSetFramebufferSizeCallback(_window, FramebufferResizeCallback);
		// glfwSetFramebufferSizeCallback(_window, [](GLFWwindow* window, int, int) {
		// 	static_cast<Window*>(glfwGetWindowUserPointer(window))->OnResize();
		// });

		SetWindowIcon("assets/icons/roulette_32x32.png");

		glfwSetWindowSizeLimits(_window,
			min_width, min_height, // minimum width, height
			GLFW_DONT_CARE,        // maximum width (no limit)
			GLFW_DONT_CARE);       // maximum height (no limit)

		glfwSetKeyCallback(_window, Window::KeyCallback);
	}

	Window::~Window() {
		Destroy();
	}

	bool Window::SetWindowIcon(const std::string& path) {
		int img_width, img_height, channels;
		stbi_uc* pixels = stbi_load(path.c_str(), &img_width, &img_height, &channels, 4); // Force RGBA

		if (pixels == nullptr) {
			std::cerr << "Failed to load window icon: " << stbi_failure_reason() << std::endl;
			return false;
		} else {
			GLFWimage icon;
			icon.width = img_width;
			icon.height = img_height;
			icon.pixels = pixels;
			glfwSetWindowIcon(_window, 1, &icon);
			stbi_image_free(pixels);
			return true;
		}
	}

	int Window::ShouldClose() const noexcept {
		return glfwWindowShouldClose(_window);
	}

	void Window::PollEvents() noexcept {
		glfwPollEvents();
	}

	bool Window::ConsumeFramebufferResized() noexcept {
		const bool resized = _framebuffer_resized;
		_framebuffer_resized = false;
		return resized;
	}

	void Window::RequestClose() noexcept {
		glfwSetWindowShouldClose(_window, GLFW_TRUE);
	}

	void Window::OnResize() noexcept {
		_framebuffer_resized = true;
	}

	void Window::FramebufferResizeCallback(GLFWwindow* window, int, int) {
		auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
		self->_framebuffer_resized = true;
	}

	void Window::glfwErrorCallback(int code, const char* description) {
		// Can't throw exception in C callback
		std::cerr << "GLFW error " << code << ": " << description << std::endl;
	}

	void Window::KeyCallback(GLFWwindow* window, int key, [[maybe_unused]] int scancode, int action, [[maybe_unused]] int mods) {
		if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
			Window::ExitFullScreen(window);
		}
	}

	void Window::EnterFullScreen() {
		// Save old position and size before entering fullscreen
		glfwGetWindowPos(_window, &saved_x, &saved_y);
		glfwGetWindowSize(_window, &saved_width, &saved_height);

		GLFWmonitor* monitor = glfwGetPrimaryMonitor();
		const GLFWvidmode* mode = glfwGetVideoMode(monitor);
		glfwSetWindowMonitor(_window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);

		_is_full_screen = true;
	}

	void Window::ExitFullScreen(GLFWwindow* window) {
		auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
		glfwSetWindowMonitor(self->_window, nullptr, self->saved_x, self->saved_y, self->saved_width, self->saved_height, GLFW_DONT_CARE);

		self->_is_full_screen = false;
	}

	void Window::Destroy() noexcept {
		if (_window != nullptr) {
			glfwDestroyWindow(_window);
			_window = nullptr;
		}
	}
} // namespace roulette
