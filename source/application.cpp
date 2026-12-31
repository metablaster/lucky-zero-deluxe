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

#include "pch.hpp"                        // Precompiled header

#include "application.hpp"                // Main Header

#include "GuiRenderer.hpp"                // GuiRenderer
#include "VulkanRenderer.hpp"             // VulkanRenderer
#include "exception.hpp"                  // vkException
#include "game.hpp"                       // Game
#include "window.hpp"                     // Window

#include <miniaudio.h>                    // ma_engine
#include <vulkan/vk_enum_string_helper.h> // string_VkResult

#ifndef GLFW_INCLUDE_VULKAN
	#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>    // GLFW API

#include <source_location> // std::source_location

namespace roulette {
	Application::Application(const std::string& name) {
		if (glfwInit() != GLFW_TRUE) {
			const char* description = nullptr;
			static_cast<void>(glfwGetError(&description));

			if (description == nullptr) {
				throw std::runtime_error("Failed to init GLFW");
			}

			throw std::runtime_error(std::string("Failed to init GLFW: ") + description);
		}

		_glfw_initialized = true;

		try {
			ma_result result = ma_engine_init(NULL, &_audio_engine);
			if (result != MA_SUCCESS) {
				throw std::runtime_error(ma_result_description(result));
			}

			_window = std::make_unique<Window>(name);
			_vulkan_renderer = std::make_unique<VulkanRenderer>(*_window, name);
			_game = std::make_unique<Game>(*_window, *_vulkan_renderer, _audio_engine);
			_gui_renderer = std::make_unique<GuiRenderer>(*_window, *_vulkan_renderer, *_game);
		} catch (...) {
			Destroy();
			throw;
		}
	}

	Application::~Application() {
		Destroy();
	}

	void Application::Run() {
		while (!_window->ShouldClose()) {
			_window->PollEvents();
			if (!_vulkan_renderer->RenderFrame(*_game, *_gui_renderer)) {
				return;
			}
		}
	}

	void Application::Destroy() {
		if (_vulkan_renderer) {
			// Must call vkDeviceWaitIdle to flush any pending operations before destroying resources
			// Handling here in case of missed check caused by exceptions
			const VkResult result = vkDeviceWaitIdle(_vulkan_renderer->GetContext().GetDevice());
			if (result != VK_SUCCESS) {
				std::cerr << "Failed to wait for device idle " << string_VkResult(result)
						  << " " << std::source_location::current().function_name() << std::endl;
			}
		}

		_gui_renderer.reset();
		_game.reset();
		_vulkan_renderer.reset();
		_window.reset();

		ma_engine_uninit(&_audio_engine);

		if (_glfw_initialized) {
			glfwTerminate();
			_glfw_initialized = false;
		}
	}
} // namespace roulette
