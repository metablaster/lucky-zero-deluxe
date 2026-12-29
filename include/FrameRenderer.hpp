/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file FrameRenderer.hpp
 * @brief FrameRenderer class declaration
 */

#ifndef FRAME_RENDERER_HPP
#define FRAME_RENDERER_HPP

#include <vulkan/vulkan.h> // Vulkan API

#include <cstdint>         // std::uint32_t
#include <functional>      // std::function
#include <vector>          // std::vector

namespace roulette {
	class VulkanContext;
	class Swapchain;

	/**
	 * @brief Drives the per-frame acquire, record, submit and present cycle
	 *
	 * Owns the per-frame synchronization objects and command buffers
	 * Draw commands are supplied by the caller through a callback that is invoked inside
	 * the active render pass, so this class knows nothing about pipelines or UI
	 *
	 * @note Non-copyable, VulkanContext and Swapchain must outlive this object
	 */
	class FrameRenderer {
	public:
		/**
		 * @brief Callback that records draw commands inside the active render pass
		 * @param cmd Command buffer in recording state, inside the render pass
		 * @param extent Swapchain extent, for viewport and scissor setup
		 */
		using RecordFunc = std::function<void(VkCommandBuffer cmd, VkExtent2D extent)>;

		/** @brief Default constructor is disabled */
		FrameRenderer() = delete;

		/**
		 * @brief Creates synchronization objects and command buffers
		 * @param context Vulkan context providing device, queues and command pool
		 * @param swapchain Swapchain providing render pass, framebuffers and image count
		 * @throw vkException on Vulkan failure
		 */
		FrameRenderer(VulkanContext& context, Swapchain& swapchain);

		/** @brief Waits for the device to become idle and releases all owned objects */
		~FrameRenderer();

		/** @brief Copy constructor is disabled */
		FrameRenderer(const FrameRenderer&) = delete;

		/** @brief Copy assignment is disabled */
		FrameRenderer& operator=(const FrameRenderer&) = delete;

		/** @brief Move constructor is disabled */
		FrameRenderer(FrameRenderer&&) = delete;

		/** @brief Move assignment is disabled */
		FrameRenderer& operator=(FrameRenderer&&) = delete;

		/**
		 * @brief Renders and presents one frame
		 * @param record Callback that records the draw commands
		 * @return VK_SUCCESS, VK_SUBOPTIMAL_KHR, or VK_ERROR_OUT_OF_DATE_KHR
		 *		   When VK_ERROR_OUT_OF_DATE_KHR is returned from acquire,
		 *		   the frame is skipped and the caller must recreate the swapchain
		 * @throw vkException on unrecoverable Vulkan failure
		 */
		[[nodiscard]] VkResult DrawFrame(const RecordFunc& record);

		/**
		 * @brief Rebuilds image-count-dependent resources
		 * @note Call after Swapchain::recreate()
		 * @throw vkException on Vulkan failure
		 */
		void Recreate();

	private:
		/** @brief Creates the image-available semaphore and in-flight fence */
		void CreateSyncObjects();

		/** @brief Allocates one primary command buffer per swapchain image */
		void CreateCommandBuffers();

		/** @brief Creates one render-finished semaphore per swapchain image */
		void CreateRenderFinishedSemaphores();

		/** @brief Frees the command buffers back to the context command pool */
		void FreeCommandBuffers();

		/** @brief Destroys all render-finished semaphores */
		void DestroyRenderFinishedSemaphores();

		/**
		 * @brief Begins the render pass for an image, invokes the callback and ends it
		 * @param cmd Command buffer for the image
		 * @param index Swapchain image index
		 * @param record Callback that records draw commands
		 * @throw vkException on Vulkan failure
		 */
		void RecordCommands(VkCommandBuffer cmd, std::uint32_t index, const RecordFunc& record);

		/** @brief Releases owned resources in reverse dependency order, safe to call more than once */
		void Destroy();

		/*
		 * Declared in dependency order, Destroy() releases owned members in reverse
		 */

	private:
		VulkanContext& _context;                       ///< Owning context, not owned by FrameRenderer
		Swapchain& _swapchain;                         ///< Swapchain being rendered to, not owned
		VkSemaphore _image_available = VK_NULL_HANDLE; ///< Signaled when an image is acquired, destroy before device
		VkFence _in_flight = VK_NULL_HANDLE;           ///< Signaled when the GPU finishes the frame, destroy before device
		std::vector<VkCommandBuffer> _cmd_buffers;     ///< One per swapchain image, freed with the command pool
		std::vector<VkSemaphore> _render_finished;     ///< One per swapchain image, signaled when rendering finishes, destroy before device
	};
} // namespace roulette

#endif // FRAME_RENDERER_HPP
