/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file swapchain.hpp
 * @brief Swapchain class declaration
 */

#ifndef SWAPCHAIN_HPP
#define SWAPCHAIN_HPP

#include <vulkan/vulkan.h> // Vulkan API

#include <cstdint>         // std::uint32_t
#include <vector>          // std::vector

struct GLFWwindow;

namespace roulette {
	class VulkanContext;

	/**
	 * @brief Manages the presentation chain and everything that depends on its size
	 *
	 * Owns the presentation swapchain, its image views, render pass, and framebuffers
	 *
	 * Responsibilities:
	 * - Choosing surface format, present mode, and extent
	 * - Creating VkSwapchainKHR and its VkImageView objects
	 * - Creating the VkRenderPass used to draw into swapchain images
	 * - Creating one VkFramebuffer per swapchain image
	 * - Recreating all size-dependent objects on resize
	 *
	 * The render pass is kept across recreation because the surface format rarely changes
	 * Per-frame synchronization objects and command buffers are owned by the renderer, not by this class
	 *
	 * @note Not copyable, requires a VulkanContext that outlives this object
	 */
	class Swapchain {
	public:
		/** @brief Default constructor is disabled */
		Swapchain() = delete;

		/**
		 * @brief Creates the swapchain, image views, render pass, and framebuffers
		 * @param context Vulkan context providing the device, surface, and allocator queries
		 * @param window GLFW window used to query framebuffer size for the extent
		 * @throw std::runtime_error or vkException if any Vulkan object cannot be created
		 */
		Swapchain(VulkanContext& context, GLFWwindow* window);

		/**
		 * @brief Destroys all owned Vulkan objects
		 * @note Waits for device idle before destruction
		 */
		~Swapchain();

		/** @brief Copy constructor is disabled */
		Swapchain(const Swapchain&) = delete;

		/** @brief Copy assignment is disabled */
		Swapchain& operator=(const Swapchain&) = delete;

		/** @brief Move constructor is disabled */
		Swapchain(Swapchain&&) = delete;

		/** @brief Move assignment is disabled */
		Swapchain& operator=(Swapchain&&) = delete;

		/**
		 * @brief Recreates the swapchain and all size-dependent objects
		 *
		 * Blocks while the window is minimized (framebuffer size of zero)
		 * Call this after VK_ERROR_OUT_OF_DATE_KHR, VK_SUBOPTIMAL_KHR, or a window resize event
		 *
		 * @return false if the window was closed while waiting for framebuffer size
		 */
		[[nodiscard]] bool Recreate();

		/**
		 * @brief Acquires the next image to render into
		 * @param image_available Semaphore signaled when the image is ready for writing
		 * @param[out] image_index Index of the acquired image
		 * @return VK_SUCCESS, VK_SUBOPTIMAL_KHR, or VK_ERROR_OUT_OF_DATE_KHR
		 *         On the last two, the caller should call recreate()
		 */
		[[nodiscard]] VkResult Acquire(VkSemaphore image_available, std::uint32_t& image_index) const;

		/**
		 * @brief Queues an image for presentation
		 * @param present_queue Queue that performs the present operation
		 * @param image_index Index returned by acquire()
		 * @param render_finished Semaphore the presentation waits on
		 * @return VK_SUCCESS, VK_SUBOPTIMAL_KHR, or VK_ERROR_OUT_OF_DATE_KHR
		 */
		[[nodiscard]] VkResult Present(VkQueue present_queue, std::uint32_t image_index, VkSemaphore render_finished) const;

		/**
		 * @brief Wait until framebuffer width/height is non zero
		 *
		 * @return false if the window was closed while waiting for framebuffer size
		 */
		[[nodiscard]] bool WaitForFramebuffer();

		/** @return The swapchain handle */
		[[nodiscard]] VkSwapchainKHR GetHandle() const noexcept {
			return _swapchain;
		}

		/** @return The render pass that draws into swapchain images */
		[[nodiscard]] VkRenderPass GetRenderPass() const noexcept {
			return _render_pass;
		}

		/**
		 * @brief Returns the framebuffer for a swapchain image
		 * @param imageIndex Index returned by acquire()
		 * @return The framebuffer handle
		 */
		[[nodiscard]] VkFramebuffer GetFramebuffer(std::uint32_t imageIndex) const noexcept {
			return _framebuffers[imageIndex];
		}

		/** @return The chosen swapchain extent in pixels */
		[[nodiscard]] VkExtent2D GetExtent() const noexcept {
			return _extent;
		}

		/** @return The chosen swapchain image format */
		[[nodiscard]] VkFormat GetImageFormat() const noexcept {
			return _surface_format.format;
		}

		/** @return The number of swapchain images */
		[[nodiscard]] std::uint32_t GetImageCount() const noexcept {
			return static_cast<std::uint32_t>(_images.size());
		}

	private:
		/**
		 * @brief Creates the VkSwapchainKHR.
		 * @param old_swapchain Previous swapchain to hint for resource reuse, or VK_NULL_HANDLE
		 */
		void CreateSwapchain(VkSwapchainKHR old_swapchain);

		/** @brief Creates one VkImageView per swapchain image */
		void CreateImageViews();

		/** @brief Creates the single-subpass color render pass */
		void CreateRenderPass();

		/** @brief Creates one VkFramebuffer per image view */
		void CreateFramebuffers();

		/** @brief Destroys framebuffers and image views but keeps the swapchain */
		void DestroyFramebuffersAndViews();

		/**
		 * @brief Picks an sRGB BGRA format if available, otherwise the first offered format
		 * @param formats Formats reported by the surface
		 * @return The chosen surface format
		 */
		[[nodiscard]] static VkSurfaceFormatKHR ChooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats);

		/**
		 * @brief Prefers mailbox for low-latency triple buffering, otherwise falls back to FIFO
		 * @param modes Present modes reported by the surface
		 * @return The chosen present mode. FIFO is always available.
		 */
		[[nodiscard]] static VkPresentModeKHR ChoosePresentMode(const std::vector<VkPresentModeKHR>& modes);

		/**
		 * @brief Computes the swapchain extent from surface capabilities and window size
		 * @param caps Surface capabilities
		 * @param window Window used when the surface does not dictate the size
		 * @return The extent clamped to the surface limits
		 */
		[[nodiscard]] static VkExtent2D ChooseExtent(const VkSurfaceCapabilitiesKHR& caps, GLFWwindow* window);

		/** @brief Releases owned resources in reverse dependency order, safe to call more than once */
		void Destroy();

		/*
		 * Declared in dependency order, Destroy() releases owned members in reverse
		 */

	private:
		VulkanContext& _context;                                   ///< Borrowed context, not owned by Swapchain
		GLFWwindow* _window;                                       ///< Window the swapchain presents to, not owned

		VkSwapchainKHR _swapchain = VK_NULL_HANDLE;                ///< Swapchain, destroy after image views and framebuffers
		VkRenderPass _render_pass = VK_NULL_HANDLE;                ///< Render pass used by framebuffers, destroy before device
		VkSurfaceFormatKHR _surface_format{ };                     ///< Chosen color format and color space
		VkPresentModeKHR _present_mode = VK_PRESENT_MODE_FIFO_KHR; ///< Chosen present mode, FIFO is always available
		VkExtent2D _extent{ };                                     ///< Current swapchain resolution in pixels

		std::vector<VkImage> _images;                              ///< Swapchain images, owned by the swapchain, no cleanup needed
		std::vector<VkImageView> _image_views;                     ///< One view per swapchain image, destroy before swapchain
		std::vector<VkFramebuffer> _framebuffers;                  ///< One framebuffer per image view, destroy before render pass
	};
} // namespace roulette

#endif // SWAPCHAIN_HPP
