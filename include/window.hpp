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
#include <string>       // std::string
#include <vector>       // std::vector

struct ImDrawData;

namespace roulette {
	/**
	 * @class Window
	 * @brief Sample window class using GLFW, Vulkan and ImGui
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
		GLFWwindow* _window = nullptr;          //< GLFW window pointer
		VkInstance _instance = VK_NULL_HANDLE;  //< Vulkan instance
		VkSurfaceKHR _surface = VK_NULL_HANDLE; //< Window surface Vulkan renders to
		VkDevice _device = VK_NULL_HANDLE;      //< Logical device
		VkQueue _queue = VK_NULL_HANDLE;        // No cleanup needed
		VkSwapchainKHR _swapchain = VK_NULL_HANDLE;
		std::vector<VkImageView> _views;
		VkRenderPass _render_pass = VK_NULL_HANDLE;

		std::optional<Texture> _texture;
		std::optional<ImageRenderer> _image_renderer;

		std::vector<VkFramebuffer> _frame_buffers;
		VkCommandPool _pool = VK_NULL_HANDLE;
		std::vector<VkCommandBuffer> _cmd_buffers; // No cleanup needed

		VkSemaphore _image_available = VK_NULL_HANDLE;
		VkFence _in_flight = VK_NULL_HANDLE;
		std::vector<VkSemaphore> _render_finished;
		VkDescriptorPool _imgui_pool = VK_NULL_HANDLE;

		bool _imgui_initialized = false;   //< Status about whether ImGui was initialized
		bool _framebuffer_resized = false; //< Status about whether window resized

#if 0
		/* Texture resources, destroyed in Cleanup() */
		VkImage _tex_image = VK_NULL_HANDLE;
		VkDeviceMemory _tex_memory = VK_NULL_HANDLE;
		VkImageView _tex_view = VK_NULL_HANDLE;
		VkSampler _tex_sampler = VK_NULL_HANDLE;
		VkDescriptorSetLayout _tex_set_layout = VK_NULL_HANDLE;
		VkDescriptorPool _tex_pool = VK_NULL_HANDLE;
		VkDescriptorSet _tex_set = VK_NULL_HANDLE;
		VkPipelineLayout _tex_pipeline_layout = VK_NULL_HANDLE;
		VkPipeline _tex_pipeline = VK_NULL_HANDLE;
		uint32_t _tex_width = 0;
		uint32_t _tex_height = 0;
#endif

		/* Shared variables for Create* functions below, no cleanup needed */
		VkPhysicalDevice _phy_device = VK_NULL_HANDLE; //< Physical device
		uint32_t _queue_family_index = 0;
		VkSurfaceFormatKHR _surface_format{ };
		VkExtent2D _extent{ };
		uint32_t _swap_images_count = 0;

		/* Creation of graphics resources */
		void CreateInstance(const std::string& program_name);
		void CreateWindowSurface();
		void CreateLogicalDevice();
		void CreateSwapchain(VkSwapchainKHR old_swapchain = VK_NULL_HANDLE);
		void CreateRenderPass();
		void CreateFrameBuffers();
		void AllocateCommandBuffers();
		void RecordCommandBuffer(uint32_t index, ImDrawData* draw_data);
		void CreateSemaphores();
		void CreateRenderFinishedSemaphores();
		void InitImGui();

#if 0
		void CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
			VkMemoryPropertyFlags props, VkBuffer& buffer, VkDeviceMemory& memory);
		uint32_t FindMemoryType(uint32_t type_filter, VkMemoryPropertyFlags props);
		void LoadTexture(const std::string& path);
		void CreateTexturePipeline();
#endif

		/**
		 * @brief Render ImGui elements
		 */
		void RenderUI();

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
