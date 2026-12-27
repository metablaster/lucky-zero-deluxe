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

#include "ChipLayout.hpp"      // ChipLayout
#include "FontRenderer.hpp"    // FontRenderer
#include "FrameRenderer.hpp"   // FrameRenderer
#include "ImageController.hpp" // ImageController
#include "ImagePipeline.hpp"   // ImagePipeline
#include "QuadMesh.hpp"        // QuadMesh
#include "Swapchain.hpp"       // Swapchain
#include "TableLayout.hpp"     // TableLayout, Rect, Pocket
#include "TableRenderer.hpp"   // TableRenderer
#include "VulkanContext.hpp"   // VulkanContext
#include "WheelController.hpp" // WheelController, WheelDefinition
#include "pipeline.hpp"        // Pipeline

#include <vulkan/vulkan.h>     // Vulkan API

#include <cstddef>             // std::size_t
#include <optional>            // std::optional
#include <string>              // std::string
#include <vector>              // std::vector

#define TEST_DECOUPLE 0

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

#if TEST_DECOUPLE
		/**
		 * @brief Runs the main loop until the window is closed
		 * @throw vkException on unrecoverable Vulkan failure
		 */
		void Run();
#endif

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

#if TEST_DECOUPLE
		/**
		 * @brief Starts a non-blocking wheel spin that lands on the requested number
		 * @param number Pocket value (0-36, or 37 for American double zero)
		 * @throw std::invalid_argument if the pocket is not on the active wheel
		 * @throw std::logic_error if a spin is already in progress
		 */
		void SpinWheel();

		/** @brief Selects wheel art and pocket layout, keeping the table layout in sync */
		void SetWheelDefinition(WheelDefinition definition);
#endif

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
#if TEST_DECOUPLE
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
#endif

		/** @brief Marks the swapchain as needing recreation */
		void OnResize();

		static void FramebufferResizeCallback(GLFWwindow* window, int width, int height);

#if TEST_DECOUPLE
		/** @brief Creates the ImGui context and Vulkan backend */
		void InitImGui();

		/** @brief Builds the ImGui frame for this render */
		void RenderUI();

		/** @brief Clears placed chips, drifts, and active table-chip interaction */
		void ClearChipBets();

		/** @brief Applies a queued wheel change before recording the next frame */
		void ApplyPendingWheelDefinition();

		/**
		 * @brief Handles chip selection, placement and dragging, and updates wager hover
		 * @param extent Current framebuffer extent
		 * @param chip_display_height Unselected chip height in framebuffer pixels
		 * @param wager_bounds Hit bounds for current wager spots
		 */
		void UpdateChipDrag(VkExtent2D extent, float chip_display_height,
			const std::vector<Rect>& wager_bounds);
#endif

		/** @brief GLFW error callback */
		static void glfwErrorCallback(int code, const char* description);

#if TEST_DECOUPLE
		/** @brief Destroys the ImGui backend and descriptor pool */
		void ShutdownImGui();
#endif

		/** @brief Releases all resources, safe to call more than once */
		void Destroy();

		/*
		 * Declared in construction order, Destroy() resets them in reverse
		 */

		GLFWwindow* _window = nullptr; ///< Window the swapchain presents to
#if TEST_DECOUPLE
		std::optional<VulkanContext> _context;                    ///< Owning context
		std::optional<Swapchain> _swapchain;                      ///< Swapchain, destroy after image views and framebuffers
		std::optional<FrameRenderer> _frame_renderer;             ///< Drives per-frame acquire, record, submit and present, destroy before the swapchain
		std::optional<ImagePipeline> _image_pipeline;             ///< Shared image rendering resources
		std::optional<WheelController> _wheel_controller;         ///< Renders and animates the roulette wheel
		std::optional<ChipLayout> _chip_layout;                   ///< Owns and arranges the denomination chips
		ImageController _image_controller;                        ///< Handles clickable and draggable image targets

		TableLayout _table_layout;                                ///< Layout and cell data for the table
		std::optional<QuadMesh> _cell_mesh;                       ///< Shared unit quad used by the table renderer
		VkPipelineLayout _table_pipeline_layout = VK_NULL_HANDLE; ///< Push-constant layout used by the table pipeline
		std::optional<Pipeline> _table_pipeline;                  ///< Graphics pipeline used by the table renderer
		std::optional<TableRenderer> _table_renderer;             ///< Draws the table cells
		std::optional<FontRenderer> _font_renderer;               ///< Draws text labels using the SDF font atlas

		VkDescriptorPool _imgui_pool = VK_NULL_HANDLE;            ///< Descriptor pool for ImGui
		bool _imgui_initialized = false;                          ///< Whether ImGui was initialized
		bool _show_debug_window = false;                          ///< Whether the framerate window is open
		bool _show_wheel_config_window = false;                   ///< Whether the wheel configuration window is open
		bool _show_license_window = false;                        ///< Whether the license window is open
		bool _show_about_window = false;                          ///< Whether the about window is open
#endif
		bool _framebuffer_resized = false; ///< Whether the window was resized
#if TEST_DECOUPLE
		bool _wheel_config_has_opened = false;                    ///< Whether the editor has been opened during this run
		WheelConfig _wheel_config_draft{ };                       ///< Runtime wheel configuration being edited
		std::string _wheel_config_error;                          ///< Validation or apply error shown in the editor

		std::optional<std::size_t> _dragged_chip_index;           ///< Denomination of the temporary dragged copy
		std::optional<std::size_t> _dragged_placed_chip_index;    ///< Existing wager chip being moved
		std::optional<std::size_t> _selected_chip_index;          ///< Selected denomination shown raised and enlarged
		std::optional<WheelDefinition> _pending_wheel_definition; ///< Wheel change applied before recording the next frame
		std::optional<Pocket> _spin_result;                       ///< Pocket to highlight when the active spin completes
		bool _winning_highlight_active = false;                   ///< Whether the ball result is currently blinking on the table
		bool _wager_interaction_locked = false;                   ///< Whether chip dragging and wager hover are disabled during spin resolution

		Rect _dragged_chip_bounds{ };                             ///< Current bounds of the chip being dragged
		float _drag_anchor_x = 0.0F;                              ///< Cursor-to-chip-center offset in NDC
		float _drag_anchor_y = 0.0F;                              ///< Cursor-to-chip-center offset in NDC
#endif
	};
} // namespace roulette

#endif // WINDOW_HPP
