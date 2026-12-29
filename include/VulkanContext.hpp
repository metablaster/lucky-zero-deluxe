/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file VulkanContext.hpp
 * @brief VulkanContext class declaration
 */
#ifndef VULKAN_CONTEXT_HPP
#define VULKAN_CONTEXT_HPP

#include "vk_mem_alloc.h"  // VmaAllocator

#include <vulkan/vulkan.h> // Vulkan API

#include <cstdint>         // std::uint32_t
#include <string>          // std::string

struct GLFWwindow;

namespace roulette {
	/**
	 * @brief Creates and owns the core Vulkan objects that outlive window resizes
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
	 * The swapchain, render pass, and per-frame state are not owned here
	 * Destruction happens in reverse creation order in the destructor
	 *
	 * @note Not copyable, create exactly one instance per application and pass
	 *       it by reference to the classes that need it
	 */
	class VulkanContext {
	public:
		/** @brief Default constructor is disabled */
		VulkanContext() = delete;

		/**
		 * @brief Creates all core Vulkan objects for the given window
		 * @param window GLFW window used to create the surface. Must outlive this object
		 * @throw std::runtime_error or vkException if any Vulkan object cannot be
		 * 		  created or no suitable physical device is found
		 */
		explicit VulkanContext(GLFWwindow* window, const std::string& program_name);

		/**
		 * @brief Destroys all owned Vulkan objects in reverse creation order
		 * @note Waits for device idle before destruction
		 */
		~VulkanContext();

		/** @brief Copy constructor is disabled */
		VulkanContext(const VulkanContext&) = delete;

		/** @brief Copy assignment is disabled */
		VulkanContext& operator=(const VulkanContext&) = delete;

		/** @brief Move constructor is disabled */
		VulkanContext(VulkanContext&&) = delete;

		/** @brief Move assignment is disabled */
		VulkanContext& operator=(VulkanContext&&) = delete;

		/** @return The Vulkan instance handle */
		[[nodiscard]] VkInstance GetInstance() const noexcept {
			return _instance;
		}

		/** @return The surface used for presentation */
		[[nodiscard]] VkSurfaceKHR GetSurface() const noexcept {
			return _surface;
		}

		/** @return The selected physical device */
		[[nodiscard]] VkPhysicalDevice GetPhysicalDevice() const noexcept {
			return _physical_device;
		}

		/** @return The logical device */
		[[nodiscard]] VkDevice GetDevice() const noexcept {
			return _device;
		}

		/** @return The queue used for graphics submission */
		[[nodiscard]] VkQueue GetGraphicsQueue() const noexcept {
			return _graphics_queue;
		}

		/** @return The queue used for presentation, may be the same as the graphics queue */
		[[nodiscard]] VkQueue GetPresentQueue() const noexcept {
			return _present_queue;
		}

		/** @return Queue family index of the graphics queue */
		[[nodiscard]] std::uint32_t GetGraphicsFamily() const noexcept {
			return _graphics_queue_family;
		}

		/** @return Queue family index of the present queue */
		[[nodiscard]] std::uint32_t GetPresentFamily() const noexcept {
			return _present_queue_family;
		}

		/** @return The VMA allocator used for all GPU buffers and images */
		[[nodiscard]] VmaAllocator GetAllocator() const noexcept {
			return _allocator;
		}

		/** @return The command pool for the graphics queue family */
		[[nodiscard]] VkCommandPool GetCommandPool() const noexcept {
			return _command_pool;
		}

		/** @return The pipeline cache shared by all pipelines in the application */
		[[nodiscard]] VkPipelineCache GetPipelineCache() const noexcept {
			return _pipeline_cache;
		}

	private:
		/** @brief Creates the VkInstance and, in debug builds, the debug messenger */
		void CreateInstance(const std::string& program_name);

		/** @brief Creates the presentation surface from the GLFW window */
		void CreateWindowSurface(GLFWwindow* window);

		/** @brief Chooses the first physical device that supports the required queues and extensions */
		void PickPhysicalDevice();

		/** @brief Creates the logical device and retrieves the queue handles */
		void CreateDevice();

		/** @brief Creates the VMA allocator */
		void CreateAllocator();

		/** @brief Creates the command pool for the graphics queue family */
		void CreateCommandPool();

		/** @brief Creates the shared pipeline cache, loading from disk if available */
		void CreatePipelineCache();

		/** @brief Writes the pipeline cache data back to disk */
		void SavePipelineCache();

		/** @brief Releases owned resources in reverse dependency order, safe to call more than once */
		void Destroy();

		/*
		 * Declared in dependency order, Destroy() releases owned members in reverse
		 */

	private:
		VkInstance _instance = VK_NULL_HANDLE;                      ///< Vulkan instance
		VkDebugUtilsMessengerEXT _debug_messenger = VK_NULL_HANDLE; ///< Debug messenger, destroy before instance
		VkSurfaceKHR _surface = VK_NULL_HANDLE;                     ///< Surface Vulkan renders to
		VkPhysicalDevice _physical_device = VK_NULL_HANDLE;         ///< Physical device, not destroyed directly
		VkDevice _device = VK_NULL_HANDLE;                          ///< Logical device
		VkQueue _graphics_queue = VK_NULL_HANDLE;                   ///< Graphics queue, no cleanup needed
		VkQueue _present_queue = VK_NULL_HANDLE;                    ///< Presentation queue, no cleanup needed
		std::uint32_t _graphics_queue_family = 0;                   ///< Queue family index used for graphics
		std::uint32_t _present_queue_family = 0;                    ///< Queue family index used for presentation
		VmaAllocator _allocator = VK_NULL_HANDLE;                   ///< VMA allocator, destroy before device
		VkCommandPool _command_pool = VK_NULL_HANDLE;               ///< Command pool for command buffers, destroy before device
		VkPipelineCache _pipeline_cache = VK_NULL_HANDLE;           ///< Pipeline cache, destroy before device
	};
} // namespace roulette

#endif // VULKAN_CONTEXT_HPP
