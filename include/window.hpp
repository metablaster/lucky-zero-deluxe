/*
 * roulette - a roulette game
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

#include "ImageRender.hpp"
#include "dynamic.hpp" // ROULETTE_EXPORT
#include "texture.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h> // GLFWwindow

#include <cstdint>      // unit32_t
#include <optional>     // std::optional
#include <string>       // std::string
#include <vector>       // std::vector

struct ImDrawData;

namespace roulette {
	/**
	 * @class Window
	 * @brief Sample window class using GLFW, Vulkan and ImGui
	 *
	 * @details Owns the GLFW window, the Vulkan instance, device, swapchain and render pass,
	 * the textured image renderer, and the ImGui controls drawn on top of the image.
	 * Resources are created in the order declared below and released in Cleanup().
	 */
	class ROULETTE_EXPORT Window {
	public:
		/**
		 * @brief Window constructor
		 *
		 * @param width Window width
		 * @param height Window height
		 * @param title Window title
		 */
		Window(int width, int height, const std::string& title);

		/**
		 * @brief Window destructor
		 */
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
		 * @brief Show and run window once constructed
		 */
		void Run();

	private:
		/* Variables in order of construction */
		GLFWwindow* _window = nullptr;                 //< GLFW window handle
		VkInstance _instance = VK_NULL_HANDLE;         //< Vulkan instance
		VkSurfaceKHR _surface = VK_NULL_HANDLE;        //< Surface Vulkan renders to
		VkDevice _device = VK_NULL_HANDLE;             //< Logical device
		VkQueue _queue = VK_NULL_HANDLE;               //< Graphics queue, no cleanup needed
		VkSwapchainKHR _swapchain = VK_NULL_HANDLE;    //< Swapchain presenting frames
		std::vector<VkImageView> _views;               //< Swapchain image views
		VkRenderPass _render_pass = VK_NULL_HANDLE;    //< Render pass for the swapchain frames
		std::optional<Texture> _texture;               //< Decoded PNG uploaded to the GPU
		std::optional<ImageRenderer> _image_renderer;  //< Draws _texture as a quad
		std::vector<VkFramebuffer> _frame_buffers;     //< One framebuffer per swapchain image
		VkCommandPool _pool = VK_NULL_HANDLE;          //< Command pool for command buffers
		std::vector<VkCommandBuffer> _cmd_buffers;     //< Per-frame command buffers, no cleanup needed
		VkSemaphore _image_available = VK_NULL_HANDLE; //< Signaled when a swapchain image is acquired
		VkFence _in_flight = VK_NULL_HANDLE;           //< Fence for the frame in flight
		std::vector<VkSemaphore> _render_finished;     //< Signaled when rendering finishes, one per image
		VkDescriptorPool _imgui_pool = VK_NULL_HANDLE; //< Descriptor pool for ImGui
		bool _imgui_initialized = false;               //< Whether ImGui was initialized
		bool _framebuffer_resized = false;             //< Whether the window was resized

		bool _dragging = false;
		double _last_cursor_x = 0.0;
		double _last_cursor_y = 0.0;

		/* Shared variables for Create* functions below, no cleanup needed */
		VkPhysicalDevice _phy_device = VK_NULL_HANDLE; //< Selected physical device
		uint32_t _queue_family_index = 0;              //< Queue family used for graphics
		VkSurfaceFormatKHR _surface_format{ };         //< Chosen surface format
		VkExtent2D _extent{ };                         //< Current swapchain extent
		uint32_t _swap_images_count = 0;               //< Number of swapchain images

		/* Creation of graphics resources */

		/**
		 * @brief Create the Vulkan instance
		 *
		 * @param program_name Name of the program reported to Vulkan
		 */
		void CreateInstance(const std::string& program_name);

		/**
		 * @brief Create the surface the window renders to
		 */
		void CreateWindowSurface();

		/**
		 * @brief Select a physical device and create the logical device and queue
		 */
		void CreateLogicalDevice();

		/**
		 * @brief Create the swapchain and its image views
		 *
		 * @param old_swapchain Previous swapchain to replace, or VK_NULL_HANDLE
		 */
		void CreateSwapchain(VkSwapchainKHR old_swapchain = VK_NULL_HANDLE);

		/**
		 * @brief Create the render pass used for the swapchain frames
		 */
		void CreateRenderPass();

		/**
		 * @brief Create one framebuffer per swapchain image
		 */
		void CreateFrameBuffers();

		/**
		 * @brief Allocate the command pool and per-frame command buffers
		 */
		void AllocateCommandBuffers();

		/**
		 * @brief Record the draw commands for one frame
		 *
		 * @param index Swapchain image index to record into
		 * @param draw_data ImGui draw data for this frame
		 */
		void RecordCommandBuffer(uint32_t index, ImDrawData* draw_data);

		/**
		 * @brief Create the image available semaphore and in flight fence
		 */
		void CreateSemaphores();

		/**
		 * @brief Create one render finished semaphore per swapchain image
		 */
		void CreateRenderFinishedSemaphores();

		/**
		 * @brief Initialize ImGui for GLFW and Vulkan
		 */
		void InitImGui();

		/**
		 * @brief Render ImGui elements
		 */
		void RenderUI();

		/**
		 * @brief Updates image dragging based on the current mouse state.
		 *
		 * Called once per frame. A drag starts only when the left mouse button
		 * is pressed over the image and ImGui is not capturing the mouse. While
		 * the button is held, the cursor movement since the previous frame is
		 * converted to NDC and applied to the image offset. The drag ends when
		 * the button is released.
		 *
		 * The cursor position is always recorded, even when no drag is active,
		 * so the first frame of a drag does not produce a jump.
		 *
		 * @note Uses the window size from glfwGetWindowSize() rather than the
		 *       swapchain extent, so the pixel-to-NDC conversion matches the
		 *       cursor coordinates GLFW reports. Returns early if the window
		 *       has zero width or height (for example, when minimized).
		 *
		 * @pre _image_renderer must be valid.
		 */
		void UpdateImageDrag();

		/**
		 * @brief Wait until framebuffer width/height is non zero
		 *
		 * @return false if the window was closed while waiting for framebuffer size
		 */
		bool WaitForFramebuffer();

		/**
		 * @brief Callback for when window is resized
		 */
		void OnResize();

		/**
		 * @brief Recreate swapchain
		 *
		 * @return false if the window was closed while waiting for framebuffer size
		 */
		bool RecreateSwapchain();

		/**
		 * @brief Called when GLFW error occurs
		 *
		 * @param code Error code
		 * @param description Description of the error
		 */
		static void glfwErrorCallback(int code, const char* description);

		/**
		 * @brief Release all resources
		 */
		void Cleanup();

		/**
		 * @brief Release ImGui resources
		 */
		void ShutdownImGui();
	};
} // namespace roulette

#endif // WINDOW_HPP
