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

	/** @brief Renderer for the game's GUI elements */
	class GuiRenderer {
	public:
		/** @brief Default constructor is disabled */
		GuiRenderer() = delete;

		/** @brief Creates the ImGui context and Vulkan backend */
		GuiRenderer(Window& window, VulkanRenderer& renderer, Game& game);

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

		void Render(VkCommandBuffer cmd);

		void SetMinImageCount(std::uint32_t count);

	private:
		/** @brief Builds the ImGui frame for this render */
		void RenderUI();

		/** @brief Draws main menu bar */
		void DrawMainMenuBar();

		/**
		 * @brief Draws the status window
		 *
		 * @param viewport Viewport the window is positioned and sized against
		 */
		void DrawStatusWindow(ImGuiViewport* viewport);

		/**
		 * @brief Draws a button with custom colors
		 *
		 * @param label   Text shown on the button and used as its ImGui ID
		 * @param size    Button width and height in pixels. Zero uses the default size.
		 * @param normal  Background color when the button is idle
		 * @param hovered Background color when the mouse is over the button
		 * @param active  Background color while the mouse button is held down on it
		 * @param enabled If true, the button is enabled, if false it's greyed out and ignores clicks
		 * @return true if the button was clicked this frame, false otherwise
		 */
		bool ColoredButton(const char* label, const ImVec2& size,
			ImVec4 normal, ImVec4 hovered, ImVec4 active, bool enabled);

		/**
		 * @brief Draw game controls window
		 *
		 * @param close Pointer to a bool that controls the window's visibility
		 */
		void DrawControlsWindow(ImGuiViewport* viewport);

		/**
		 * @brief Draws the chip animations config window
		 *
		 * @param viewport Viewport the window is positioned and sized against
		 */
		void DrawChipAnimationsWindow(ImGuiViewport* viewport);

		/**
		 * @brief Draws the table animations config window
		 *
		 * @param viewport Viewport the window is positioned and sized against
		 */
		void DrawTableAnimationsWindow(ImGuiViewport* viewport);

		/**
		 * @brief Draws the frmerate window
		 *
		 * @param viewport Viewport the window is positioned and sized against
		 */
		void DrawFpsWindow(ImGuiViewport* viewport);

		/**
		 * @brief Draws the wheel config window
		 *
		 * @param viewport Viewport the window is positioned and sized against
		 */
		void DrawWheelConfigWindow(ImGuiViewport* viewport);

		/**
		 * @brief Draws the license window
		 *
		 * @param viewport Viewport the window is positioned and sized against
		 */
		void DrawLicenseWindow(ImGuiViewport* viewport);

		/**
		 * @brief Draws the about window
		 *
		 * @param viewport Viewport the window is positioned and sized against
		 */
		void DrawAboutWindow(ImGuiViewport* viewport);

		/** @brief Draws tooltop on table cell if limit is hit */
		void DrawTooltip();

		/**
		 * @brief Clamps the window to the viewport
		 *
		 * @param viewport Viewport the window is positioned and sized against
		 */
		void ClampWindowToViewport(const ImGuiViewport* viewport);

		/** @brief Releases owned resources in reverse dependency order, safe to call more than once */
		void Destroy();

		/*
		 * Declared in dependency order, Destroy() releases owned members in reverse
		 */

	private:
		Window& _window;                               ///< Window used for ImGui context and Vulkan backend
		VulkanRenderer& _renderer;                     ///< Vulkan renderer used for ImGui backend
		Game& _game;                                   ///< Game instance used for GUI callbacks
		VkDescriptorPool _imgui_pool = VK_NULL_HANDLE; ///< Descriptor pool for ImGui
		bool _imgui_context_created = false;           ///< Status whether ImGui context was created
		bool _glfw_backend_initialized = false;        ///< Status whether GLFW backend was initialized
		bool _imgui_initialized = false;               ///< Whether ImGui was initialized
		bool _show_fps_window = false;                 ///< Whether to keep showing framerate window
		bool _show_wheel_config_window = false;        ///< Whether to keep showing wheel config window
		bool _wheel_config_has_opened = false;         ///< Whether the wheel config window has been opened during this run
		bool _show_license_window = false;             ///< Whether to keep showing license window
		bool _show_about_window = false;               ///< Whether to keep showing about window
		bool _show_chip_animations_window = false;     ///< Whether to keep showing chip animation config window
		bool _show_table_animations_window = false;    ///< Whether to keep showing table animation config window
		bool _show_status_window = true;               ///< Whether to keep showing status window
		bool _show_controlls_window = true;            ///< Whether to keep showing game controls window
		WheelConfig _wheel_config_draft{ };            ///< Runtime wheel configuration being edited
		std::string _wheel_config_error;               ///< Validation or apply error shown in the wheel config window
		float _status_min_width = 0.0F;                ///< Minimum width of the status window, grows to fit the widest layout shown so far
	};
} // namespace roulette
#endif // GUI_RENDERER_HPP
