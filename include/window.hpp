/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file window.hpp
 * @brief Window class declaration
 */

#ifndef WINDOW_HPP
#define WINDOW_HPP

#include "FontRenderer.hpp"  // FontRenderer
#include "FrameRenderer.hpp" // FrameRenderer
#include "ImageRenderer.hpp" // ImageRenderer
#include "QuadMesh.hpp"      // QuadMesh
#include "Swapchain.hpp"     // Swapchain
#include "TableLayout.hpp"   // TableLayout
#include "TableRenderer.hpp" // TableRenderer
#include "VulkanContext.hpp" // VulkanContext
#include "pipeline.hpp"      // Pipeline
#include "texture.hpp"       // Texture

#include <vulkan/vulkan.h>   // Vulkan API

#include <cstddef>           // std::size_t
#include <optional>          // std::optional
#include <string>            // std::string

struct GLFWwindow;

namespace roulette {
	/**
	 * @brief Owns the GLFW window and the UI, and runs the main loop
	 *
	 * Vulkan device setup is delegated to VulkanContext, swapchain management to
	 * Swapchain and per-frame rendering to FrameRenderer
	 * Window handles input, ImGui and the event loop
	 */
	class Window {
	public:
		/**
		 * @brief Creates the window and all Vulkan and UI state
		 * @param width Initial client width in pixels
		 * @param height Initial client height in pixels
		 * @param title Window title
		 * @throw std::runtime_error or vkException on failure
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

		/**
		 * @brief Runs the main loop until the window is closed
		 * @throw vkException on unrecoverable Vulkan failure
		 */
		void Run();

		static constexpr int min_width = 900;  ///< Minimum window width in pixels
		static constexpr int min_height = 450; ///< Minimum window height in pixels

		/**
		 * @brief Set the Window icon
		 *
		 * @param path Path to the icon image file (PNG, JPEG, etc.),
		 * 			   can be relative to the current working directory or absolute
		 * @return true if the icon was successfully loaded and set, otherwise false
		 */
		bool SetWindowIcon(const std::string& path);

	private:
		/**
		 * @brief Records table, text, image, and UI draw commands inside the render pass
		 * @param cmd Command buffer in recording state
		 * @param extent Swapchain extent
		 */
		void RecordFrame(VkCommandBuffer cmd, VkExtent2D extent);

		/**
		 * @brief Recreates the swapchain and dependent frame resources
		 * @return false if the window was closed while waiting
		 */
		bool RecreateSwapchain();

		/** @brief Marks the swapchain as needing recreation */
		void OnResize();

		/** @brief Creates the ImGui context and Vulkan backend */
		void InitImGui();

		/** @brief Builds the ImGui frame for this render */
		void RenderUI();

		/**
		 * @brief Applies chip dragging, snaps releases to wager targets, and updates cell hover
		 * @param extent Current framebuffer extent
		 */
		void UpdateImageDrag(VkExtent2D extent);

		/** @brief GLFW error callback */
		static void glfwErrorCallback(int code, const char* description);

		/** @brief Destroys the ImGui backend and descriptor pool */
		void ShutdownImGui();

		/** @brief Releases all resources, safe to call more than once */
		void destroy();

		// Declared in construction order, destroy() resets them in reverse
		GLFWwindow* _window = nullptr;                            ///< Window the swapchain presents to
		std::optional<VulkanContext> _context;                    ///< Owning context
		std::optional<Swapchain> _swapchain;                      ///< Swapchain, destroy after image views and framebuffers
		std::optional<FrameRenderer> _frame_renderer;             ///< Drives per-frame acquire, record, submit and present, destroy before the swapchain
		std::optional<Texture> _texture;                          ///< Decoded PNG uploaded to the GPU
		std::optional<ImageRenderer> _image_renderer;             ///< Draws _texture as a quad

		TableLayout _table_layout;                                ///< Layout and cell data for the table
		std::optional<QuadMesh> _cell_mesh;                       ///< Shared unit quad used by the table renderer
		VkPipelineLayout _table_pipeline_layout = VK_NULL_HANDLE; ///< Push-constant layout used by the table pipeline
		std::optional<Pipeline> _table_pipeline;                  ///< Graphics pipeline used by the table renderer
		std::optional<TableRenderer> _table_renderer;             ///< Draws the table cells
		std::optional<FontRenderer> _font_renderer;               ///< Draws text labels using the SDF font atlas

		VkDescriptorPool _imgui_pool = VK_NULL_HANDLE;            ///< Descriptor pool for ImGui
		bool _imgui_initialized = false;                          ///< Whether ImGui was initialized
		bool _framebuffer_resized = false;                        ///< Whether the window was resized

		bool _dragging = false;                                   ///< Whether the left mouse button is currently dragging the image
		std::optional<std::size_t> _placed_bet_index;             ///< Wager target occupied by the chip, if placed
		double _last_cursor_x = 0.0;                              ///< Cursor X position from the previous frame, in window coordinates
		double _last_cursor_y = 0.0;                              ///< Cursor Y position from the previous frame, in window coordinates
	};
} // namespace roulette

#endif // WINDOW_HPP
