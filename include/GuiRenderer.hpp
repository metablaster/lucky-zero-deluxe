/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file GuiRenderer.hpp
 * @brief GuiRenderer class declaration
 */

#ifndef GUI_RENDERER_HPP
#define GUI_RENDERER_HPP

#include "WheelController.hpp" // WheelConfig

#include <vulkan/vulkan.h>     // Vulkan API

#include <cstdint>             // std::uint32_t
#include <string>              // std::string

namespace roulette {
	class Game;
	class VulkanRenderer;
	class Window;

	class GuiRenderer {
	public:
		/** @brief Default constructor is disabled */
		GuiRenderer() = delete;

		/** @brief Creates the ImGui context and Vulkan backend */
		GuiRenderer(Window& window, VulkanRenderer& renderer);

		/** @brief Destructor, releases all resources in dependency order */
		~GuiRenderer();

		/** @brief Copy constructor is disabled */
		GuiRenderer(const GuiRenderer&) = delete;

		/** @brief Copy assignment is disabled */
		GuiRenderer& operator=(const GuiRenderer&) = delete;

		/** @brief Move constructor is disabled */
		GuiRenderer(GuiRenderer&&) = delete;

		/** @brief Move assignment is disabled */
		GuiRenderer& operator=(GuiRenderer&&) = delete;

		void Render(VkCommandBuffer cmd, Game& game);

		void SetMinImageCount(std::uint32_t count);

	private:
		/** @brief Builds the ImGui frame for this render */
		void RenderUI(Game& game);

		/** @brief Releases owned resources in reverse dependency order, safe to call more than once */
		void Destroy();

		/*
		 * Declared in dependency order, Destroy() releases owned members in reverse
		 */

	private:
		Window& _window;
		VulkanRenderer& _renderer;
		VkDescriptorPool _imgui_pool = VK_NULL_HANDLE; ///< Descriptor pool for ImGui
		bool _imgui_context_created = false;
		bool _glfw_backend_initialized = false;
		bool _imgui_initialized = false;        ///< Whether ImGui was initialized
		bool _show_debug_window = false;        ///< Whether the framerate window is open
		bool _show_wheel_config_window = false; ///< Whether the wheel configuration window is open
		bool _show_license_window = false;      ///< Whether the license window is open
		bool _show_about_window = false;        ///< Whether the about window is open
		bool _wheel_config_has_opened = false;  ///< Whether the editor has been opened during this run
		WheelConfig _wheel_config_draft{ };     ///< Runtime wheel configuration being edited
		std::string _wheel_config_error;        ///< Validation or apply error shown in the editor
	};
} // namespace roulette
#endif // GUI_RENDERER_HPP
