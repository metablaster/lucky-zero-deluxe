/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file VulkanContext.hpp
 * @brief VulkanContext class declaration
 */
#ifndef VULKAN_CONTEXT_HPP
#define VULKAN_CONTEXT_HPP

#include "vk_mem_alloc.h" // VmaAllocator

#include <vulkan/vulkan.h>

struct GLFWwindow;

namespace roulette {
	/**
	 * @brief Creates and owns the core Vulkan objects that outlive window resizes.
	 *
	 * Owns the long-lived Vulkan objects shared by the whole application
	 *
	 * Responsibilities:
	 * - VkInstance, with validation layers and a debug messenger in debug builds
	 * - VkSurfaceKHR for the GLFW window
	 * - Physical device selection and VkDevice creation
	 * - Graphics and present queue handles
	 * - VmaAllocator for all buffers and images
	 * - VkCommandPool and the shared VkPipelineCache
	 *
	 * The swapchain, render pass, and per-frame state are not owned here.
	 * Destruction happens in reverse creation order in the destructor.
	 *
	 * @note Not copyable. Create exactly one instance per application and pass
	 *       it by reference to the classes that need it.
	 */
	class VulkanContext {
	public:
		/**
		 * @brief Creates all core Vulkan objects for the given window.
		 * @param window GLFW window used to create the surface. Must outlive this object.
		 * @throws std::runtime_error if any Vulkan object cannot be created or no
		 *         suitable physical device is found.
		 */
		explicit VulkanContext(GLFWwindow* window);

		/**
		 * @brief Destroys all owned Vulkan objects in reverse creation order.
		 * @note Waits for device idle before destruction.
		 */
		~VulkanContext();

		VulkanContext(const VulkanContext&) = delete;
		VulkanContext& operator=(const VulkanContext&) = delete;

		/** @return The Vulkan instance handle. */
		VkInstance instance() const {
			return _instance;
		}

		/** @return The surface used for presentation. */
		VkSurfaceKHR surface() const {
			return _surface;
		}

		/** @return The selected physical device. */
		VkPhysicalDevice physicalDevice() const {
			return _physical_device;
		}

		/** @return The logical device. */
		VkDevice device() const {
			return _device;
		}

		/** @return The queue used for graphics submission. */
		VkQueue graphicsQueue() const {
			return _graphics_queue;
		}

		/** @return The queue used for presentation. May be the same as the graphics queue. */
		VkQueue presentQueue() const {
			return _present_queue;
		}

		/** @return Queue family index of the graphics queue. */
		uint32_t graphicsFamily() const {
			return _graphics_family;
		}

		/** @return Queue family index of the present queue. */
		uint32_t presentFamily() const {
			return _present_family;
		}

		/** @return The VMA allocator used for all GPU buffers and images. */
		VmaAllocator allocator() const {
			return _allocator;
		}

		/** @return The command pool for the graphics queue family. */
		VkCommandPool commandPool() const {
			return _command_pool;
		}

		/** @return The pipeline cache shared by all pipelines in the application. */
		VkPipelineCache pipelineCache() const {
			return _pipeline_cache;
		}

	private:
		/** @brief Creates the VkInstance and, in debug builds, the debug messenger. */
		void createInstance();

		/** @brief Creates the presentation surface from the GLFW window. */
		void createSurface(GLFWwindow* window);

		/** @brief Chooses the first physical device that supports the required queues and extensions. */
		void pickPhysicalDevice();

		/** @brief Creates the logical device and retrieves the queue handles. */
		void createDevice();

		/** @brief Creates the VMA allocator. */
		void createAllocator();

		/** @brief Creates the command pool for the graphics queue family. */
		void createCommandPool();

		/** @brief Creates the shared pipeline cache, loading from disk if available. */
		void createPipelineCache();

		/** @brief Writes the pipeline cache data back to disk. */
		void savePipelineCache();

		VkInstance _instance = VK_NULL_HANDLE;
		VkDebugUtilsMessengerEXT _debug_messenger = VK_NULL_HANDLE;
		VkSurfaceKHR _surface = VK_NULL_HANDLE;
		VkPhysicalDevice _physical_device = VK_NULL_HANDLE;
		VkDevice _device = VK_NULL_HANDLE;
		VkQueue _graphics_queue = VK_NULL_HANDLE;
		VkQueue _present_queue = VK_NULL_HANDLE;
		uint32_t _graphics_family = 0;
		uint32_t _present_family = 0;
		VmaAllocator _allocator = VK_NULL_HANDLE;
		VkCommandPool _command_pool = VK_NULL_HANDLE;
		VkPipelineCache _pipeline_cache = VK_NULL_HANDLE;
	};
} // namespace roulette

#endif // VULKAN_CONTEXT_HPP
