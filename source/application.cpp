/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file application.cpp
 * @brief Application class definition
 */

#include "pch.hpp"            // Precompiled header

#include "application.hpp"    // Main Header

#include "GuiRenderer.hpp"    // GuiRenderer
#include "VulkanRenderer.hpp" // VulkanRenderer
#include "exception.hpp"      // vkException
#include "game.hpp"           // Game
#include "window.hpp"         // Window

#ifndef GLFW_INCLUDE_VULKAN
	#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h> // GLFW API

namespace roulette {
	Application::Application(const std::string& name) {
		try {
			if (glfwInit() != GLFW_TRUE) {
				const char* description;
				static_cast<void>(glfwGetError(&description));

				if (description) {
					throw std::runtime_error(std::string("Failed to init GLFW ") + description);
				}

				throw std::runtime_error("Failed to init GLFW");
			}

			if (glfwInit() != GLFW_TRUE) {
				const char* description = nullptr;
				static_cast<void>(glfwGetError(&description));

				if (description == nullptr) {
					throw std::runtime_error("Failed to init GLFW");
				}

				throw std::runtime_error(std::string("Failed to init GLFW: ") + description);
			}

			_window = std::make_unique<Window>(Window::min_width, Window::min_height, name);
			_vulkan_renderer = std::make_unique<VulkanRenderer>(*_window, name);
			_game = std::make_unique<Game>(*_window, *_vulkan_renderer);
			_gui_renderer = std::make_unique<GuiRenderer>(*_window, *_vulkan_renderer);
			_glfw_initialized = true;
		} catch (const vkException& ex) {
			Destroy();
			std::cerr << ex.message() << std::endl;
		} catch (const std::runtime_error& ex) {
			Destroy();
			std::cerr << ex.what() << std::endl;
		} catch (const std::invalid_argument& ex) {
			Destroy();
			std::cerr << ex.what() << std::endl;
		} catch (const std::out_of_range& ex) {
			Destroy();
			std::cerr << ex.what() << std::endl;
		} catch (const std::logic_error& ex) {
			Destroy();
			std::cerr << ex.what() << std::endl;
		}
	}

	Application::~Application() {
		Destroy();
	}

	void Application::Run() {
		try {
			while (!_window->ShouldClose()) {
				_window->PollEvents();
				if (!_vulkan_renderer->RenderFrame(*_game, *_gui_renderer)) {
					return;
				}
			}

			// 				const VkResult result = _frame_renderer->DrawFrame(
			// 					[this](VkCommandBuffer cmd, VkExtent2D extent) {
			// 					RecordFrame(cmd, extent);
			// 				});
			//
			// 				const bool needs_recreate = result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || _framebuffer_resized;
			//
			// 				if (needs_recreate) {
			// 					_framebuffer_resized = false;
			// 					if (!RecreateSwapchain()) {
			// 						return; // Window was closed while minimized
			// 					}
			// 				}
		} catch (const vkException&) {
			Destroy();
			throw;
		} catch (const std::invalid_argument&) {
			Destroy();
			throw;
		} catch (const std::runtime_error&) {
			Destroy();
			throw;
		}
	}

	void Application::Destroy() {
		_gui_renderer.reset();
		_game.reset();
		_vulkan_renderer.reset();
		_window.reset();

		if (_glfw_initialized) {
			glfwTerminate();
			_glfw_initialized = false;
		}
	}
} // namespace roulette
