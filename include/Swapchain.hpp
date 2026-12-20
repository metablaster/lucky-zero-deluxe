/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file Swapchain.hpp
 * @brief Swapchain class declaration
 */

#ifndef SWAPCHAIN_HPP
#define SWAPCHAIN_HPP

#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>

struct GLFWwindow;

namespace roulette {

class VulkanContext;

/**
 * @brief Manages the presentation chain and everything that depends on its size.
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
 * The render pass is kept across recreation because the surface format
 * rarely changes. Per-frame synchronization objects and command buffers
 * are owned by the renderer, not by this class.
 *
 * @note Not copyable. Requires a VulkanContext that outlives this object.
 */
class Swapchain {
public:
    /**
     * @brief Creates the swapchain, image views, render pass, and framebuffers.
     * @param context Vulkan context providing the device, surface, and allocator queries.
     * @param window GLFW window used to query framebuffer size for the extent.
     * @throws std::runtime_error if any Vulkan object cannot be created.
     */
    Swapchain(VulkanContext& context, GLFWwindow* window);

    /**
     * @brief Destroys all owned Vulkan objects.
     * @note Waits for device idle before destruction.
     */
    ~Swapchain();

    Swapchain(const Swapchain&) = delete;
    Swapchain& operator=(const Swapchain&) = delete;

    /**
     * @brief Recreates the swapchain and all size-dependent objects.
     *
     * Blocks while the window is minimized (framebuffer size of zero).
     * Call this after VK_ERROR_OUT_OF_DATE_KHR, VK_SUBOPTIMAL_KHR, or a
     * window resize event.
     */
    void recreate();

    /**
     * @brief Acquires the next image to render into.
     * @param imageAvailable Semaphore signaled when the image is ready for writing.
     * @param[out] imageIndex Index of the acquired image.
     * @return VK_SUCCESS, VK_SUBOPTIMAL_KHR, or VK_ERROR_OUT_OF_DATE_KHR.
     *         On the last two, the caller should call recreate().
     */
    VkResult acquire(VkSemaphore imageAvailable, uint32_t& imageIndex) const;

    /**
     * @brief Queues an image for presentation.
     * @param presentQueue Queue that performs the present operation.
     * @param imageIndex Index returned by acquire().
     * @param renderFinished Semaphore the presentation waits on.
     * @return VK_SUCCESS, VK_SUBOPTIMAL_KHR, or VK_ERROR_OUT_OF_DATE_KHR.
     */
    VkResult present(VkQueue presentQueue, uint32_t imageIndex, VkSemaphore renderFinished) const;

    /** @return The swapchain handle. */
    VkSwapchainKHR handle() const { return _swapchain; }

    /** @return The render pass that draws into swapchain images. */
    VkRenderPass renderPass() const { return _render_ass; }

    /**
     * @brief Returns the framebuffer for a swapchain image.
     * @param imageIndex Index returned by acquire().
     * @return The framebuffer handle.
     */
    VkFramebuffer framebuffer(uint32_t imageIndex) const { return _framebuffers[imageIndex]; }

    /** @return The chosen swapchain extent in pixels. */
    VkExtent2D extent() const { return _extent; }

    /** @return The chosen swapchain image format. */
    VkFormat imageFormat() const { return _surface_format.format; }

    /** @return The number of swapchain images. */
    uint32_t imageCount() const { return static_cast<uint32_t>(_images.size()); }

private:
    /**
     * @brief Creates the VkSwapchainKHR.
     * @param oldSwapchain Previous swapchain to hint for resource reuse, or VK_NULL_HANDLE.
     */
    void createSwapchain(VkSwapchainKHR oldSwapchain);

    /** @brief Creates one VkImageView per swapchain image. */
    void createImageViews();

    /** @brief Creates the single-subpass color render pass. */
    void createRenderPass();

    /** @brief Creates one VkFramebuffer per image view. */
    void createFramebuffers();

    /** @brief Destroys framebuffers and image views but keeps the swapchain. */
    void destroyFramebuffersAndViews();

    /**
     * @brief Picks an sRGB BGRA format if available, otherwise the first offered format.
     * @param formats Formats reported by the surface.
     * @return The chosen surface format.
     */
    static VkSurfaceFormatKHR chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats);

    /**
     * @brief Prefers mailbox for low-latency triple buffering, otherwise falls back to FIFO.
     * @param modes Present modes reported by the surface.
     * @return The chosen present mode. FIFO is always available.
     */
    static VkPresentModeKHR choosePresentMode(const std::vector<VkPresentModeKHR>& modes);

    /**
     * @brief Computes the swapchain extent from surface capabilities and window size.
     * @param caps Surface capabilities.
     * @param window Window used when the surface does not dictate the size.
     * @return The extent clamped to the surface limits.
     */
    static VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR& caps, GLFWwindow* window);

    VulkanContext& _context;
    GLFWwindow* _window;

    VkSwapchainKHR _swapchain = VK_NULL_HANDLE;
    VkRenderPass _render_ass = VK_NULL_HANDLE;
    VkSurfaceFormatKHR _surface_format{};
    VkPresentModeKHR _present_mode = VK_PRESENT_MODE_FIFO_KHR;
    VkExtent2D _extent{};

    std::vector<VkImage> _images;
    std::vector<VkImageView> _image_views;
    std::vector<VkFramebuffer> _framebuffers;
};

} // namespace roulette

#endif // SWAPCHAIN_HPP
