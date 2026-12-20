/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file Swapchain.cpp
 * @brief Swapchain class definition
 */

#include "pch.hpp"       // Precompiled header

#include "Swapchain.hpp" // Main header

#include "VulkanContext.hpp"

namespace roulette {
	Swapchain::Swapchain(VulkanContext& context, GLFWwindow* window) :
		_context(context),
		_window(window) {
		createSwapchain(VK_NULL_HANDLE);
		createImageViews();
		createRenderPass();
		createFramebuffers();
	}

	Swapchain::~Swapchain() {
		VkDevice device = _context.device();
		vkDeviceWaitIdle(device);

		destroyFramebuffersAndViews();

		if (_render_ass != VK_NULL_HANDLE) {
			vkDestroyRenderPass(device, _render_ass, nullptr);
		}
		if (_swapchain != VK_NULL_HANDLE) {
			vkDestroySwapchainKHR(device, _swapchain, nullptr);
		}
	}

	void Swapchain::recreate() {
		// Pause while minimized, since a zero-sized swapchain is invalid.
		int width = 0;
		int height = 0;
		glfwGetFramebufferSize(_window, &width, &height);
		while (width == 0 || height == 0) {
			glfwWaitEvents();
			glfwGetFramebufferSize(_window, &width, &height);
		}

		vkDeviceWaitIdle(_context.device());

		VkSwapchainKHR oldSwapchain = _swapchain;
		destroyFramebuffersAndViews();
		_swapchain = VK_NULL_HANDLE;

		createSwapchain(oldSwapchain);
		createImageViews();
		createFramebuffers();

		// The new swapchain no longer needs the old one, so it can be released.
		vkDestroySwapchainKHR(_context.device(), oldSwapchain, nullptr);
	}

	VkResult Swapchain::acquire(VkSemaphore imageAvailable, uint32_t& imageIndex) const {
		return vkAcquireNextImageKHR(_context.device(), _swapchain, UINT64_MAX,
			imageAvailable, VK_NULL_HANDLE, &imageIndex);
	}

	VkResult Swapchain::present(VkQueue presentQueue, uint32_t imageIndex, VkSemaphore renderFinished) const {
		VkPresentInfoKHR info{ };
		info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
		info.waitSemaphoreCount = 1;
		info.pWaitSemaphores = &renderFinished;
		info.swapchainCount = 1;
		info.pSwapchains = &_swapchain;
		info.pImageIndices = &imageIndex;

		return vkQueuePresentKHR(presentQueue, &info);
	}

	void Swapchain::createSwapchain(VkSwapchainKHR oldSwapchain) {
		VkPhysicalDevice physicalDevice = _context.physicalDevice();
		VkSurfaceKHR surface = _context.surface();

		VkSurfaceCapabilitiesKHR caps{ };
		vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &caps);

		uint32_t formatCount = 0;
		vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, nullptr);
		std::vector<VkSurfaceFormatKHR> formats(formatCount);
		vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, formats.data());

		uint32_t modeCount = 0;
		vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &modeCount, nullptr);
		std::vector<VkPresentModeKHR> modes(modeCount);
		vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &modeCount, modes.data());

		_surface_format = chooseSurfaceFormat(formats);
		_present_mode = choosePresentMode(modes);
		_extent = chooseExtent(caps, _window);

		// Request one more image than the minimum to avoid waiting on the driver,
		// clamped to the maximum if the surface has one (0 means no limit).
		uint32_t imageCount = caps.minImageCount + 1;
		if (caps.maxImageCount > 0 && imageCount > caps.maxImageCount) {
			imageCount = caps.maxImageCount;
		}

		VkSwapchainCreateInfoKHR info{ };
		info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		info.surface = surface;
		info.minImageCount = imageCount;
		info.imageFormat = _surface_format.format;
		info.imageColorSpace = _surface_format.colorSpace;
		info.imageExtent = _extent;
		info.imageArrayLayers = 1;
		info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

		uint32_t families[] = { _context.graphicsFamily(), _context.presentFamily() };
		if (families[0] != families[1]) {
			info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
			info.queueFamilyIndexCount = 2;
			info.pQueueFamilyIndices = families;
		} else {
			info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		}

		info.preTransform = caps.currentTransform;
		info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
		info.presentMode = _present_mode;
		info.clipped = VK_TRUE;
		info.oldSwapchain = oldSwapchain;

		if (vkCreateSwapchainKHR(_context.device(), &info, nullptr, &_swapchain) != VK_SUCCESS) {
			throw std::runtime_error("failed to create swapchain");
		}

		uint32_t count = 0;
		vkGetSwapchainImagesKHR(_context.device(), _swapchain, &count, nullptr);
		_images.resize(count);
		vkGetSwapchainImagesKHR(_context.device(), _swapchain, &count, _images.data());
	}

	void Swapchain::createImageViews() {
		_image_views.resize(_images.size());

		for (size_t i = 0; i < _images.size(); ++i) {
			VkImageViewCreateInfo info{ };
			info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			info.image = _images[i];
			info.viewType = VK_IMAGE_VIEW_TYPE_2D;
			info.format = _surface_format.format;
			info.components = { VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
				VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY };
			info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			info.subresourceRange.baseMipLevel = 0;
			info.subresourceRange.levelCount = 1;
			info.subresourceRange.baseArrayLayer = 0;
			info.subresourceRange.layerCount = 1;

			if (vkCreateImageView(_context.device(), &info, nullptr, &_image_views[i]) != VK_SUCCESS) {
				throw std::runtime_error("failed to create swapchain image view");
			}
		}
	}

	void Swapchain::createRenderPass() {
		VkAttachmentDescription color{ };
		color.format = _surface_format.format;
		color.samples = VK_SAMPLE_COUNT_1_BIT;
		color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

		VkAttachmentReference colorRef{ };
		colorRef.attachment = 0;
		colorRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		VkSubpassDescription subpass{ };
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &colorRef;

		// Wait for the presentation engine to release the image before writing to it.
		VkSubpassDependency dependency{ };
		dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
		dependency.dstSubpass = 0;
		dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		dependency.srcAccessMask = 0;
		dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

		VkRenderPassCreateInfo info{ };
		info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		info.attachmentCount = 1;
		info.pAttachments = &color;
		info.subpassCount = 1;
		info.pSubpasses = &subpass;
		info.dependencyCount = 1;
		info.pDependencies = &dependency;

		if (vkCreateRenderPass(_context.device(), &info, nullptr, &_render_ass) != VK_SUCCESS) {
			throw std::runtime_error("failed to create render pass");
		}
	}

	void Swapchain::createFramebuffers() {
		_framebuffers.resize(_image_views.size());

		for (size_t i = 0; i < _image_views.size(); ++i) {
			VkImageView attachments[] = { _image_views[i] };

			VkFramebufferCreateInfo info{ };
			info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			info.renderPass = _render_ass;
			info.attachmentCount = 1;
			info.pAttachments = attachments;
			info.width = _extent.width;
			info.height = _extent.height;
			info.layers = 1;

			if (vkCreateFramebuffer(_context.device(), &info, nullptr, &_framebuffers[i]) != VK_SUCCESS) {
				throw std::runtime_error("failed to create framebuffer");
			}
		}
	}

	void Swapchain::destroyFramebuffersAndViews() {
		VkDevice device = _context.device();

		for (VkFramebuffer fb : _framebuffers) {
			vkDestroyFramebuffer(device, fb, nullptr);
		}
		_framebuffers.clear();

		for (VkImageView view : _image_views) {
			vkDestroyImageView(device, view, nullptr);
		}
		_image_views.clear();
		_images.clear();
	}

	VkSurfaceFormatKHR Swapchain::chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats) {
		for (const auto& f : formats) {
			if (f.format == VK_FORMAT_B8G8R8A8_SRGB && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
				return f;
			}
		}
		return formats.front();
	}

	VkPresentModeKHR Swapchain::choosePresentMode(const std::vector<VkPresentModeKHR>& modes) {
		for (VkPresentModeKHR mode : modes) {
			if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
				return mode;
			}
		}
		return VK_PRESENT_MODE_FIFO_KHR;
	}

	VkExtent2D Swapchain::chooseExtent(const VkSurfaceCapabilitiesKHR& caps, GLFWwindow* window) {
		// A width of UINT32_MAX means the surface lets us pick the size.
		if (caps.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
			return caps.currentExtent;
		}

		int width = 0;
		int height = 0;
		glfwGetFramebufferSize(window, &width, &height);

		VkExtent2D extent{ };
		extent.width = std::clamp(static_cast<uint32_t>(width),
			caps.minImageExtent.width, caps.maxImageExtent.width);
		extent.height = std::clamp(static_cast<uint32_t>(height),
			caps.minImageExtent.height, caps.maxImageExtent.height);
		return extent;
	}
} // namespace roulette
