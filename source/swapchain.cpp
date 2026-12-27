/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file Swapchain.cpp
 * @brief Swapchain class definition
 */

#include "pch.hpp"           // Precompiled header

#include "swapchain.hpp"     // Main header

#include "VulkanContext.hpp" // VulkanContext
#include "exception.hpp"     // vkException

#ifndef GLFW_INCLUDE_VULKAN
	#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>                   // GLFW API
#include <vulkan/vk_enum_string_helper.h> // string_VkResult

#include <algorithm>                      // std::clamp
#include <cstddef>                        // std::size_t
#include <cstdint>                        // std::uint32_t, std::uint64_t
#include <iostream>                       // std::cerr, std::endl
#include <limits>                         // std::numeric_limits
#include <source_location>                // std::source_location
#include <stdexcept>                      // standard exceptions
#include <vector>                         // std::vector

namespace roulette {
	/* Helper method for CreateSwapchain() */
	static VkCompositeAlphaFlagBitsKHR ChooseCompositeAlpha(VkCompositeAlphaFlagsKHR supported) {
		constexpr VkCompositeAlphaFlagBitsKHR preferred[] = {
			VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
			VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
			VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
			VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
		};

		for (VkCompositeAlphaFlagBitsKHR flag : preferred) {
			if (supported & flag) {
				return flag;
			}
		}

		// The spec requires at least one bit to be set, so this should not be reached
		throw std::runtime_error("Surface reports no supported composite alpha mode");
	}

	Swapchain::Swapchain(VulkanContext& context, GLFWwindow* window) :
		_context(context),
		_window(window) {
		try {
			CreateSwapchain(VK_NULL_HANDLE);
			CreateImageViews();
			CreateRenderPass();
			CreateFramebuffers();
		} catch (const vkException&) {
			Destroy();
			throw;
		} catch (const std::runtime_error&) {
			Destroy();
			throw;
		}
	}

	Swapchain::~Swapchain() {
		Destroy();
	}

	bool Swapchain::Recreate() {
		// Pause while minimized, since a zero-sized swapchain is invalid
		if (!WaitForFramebuffer()) {
			return false; // window was closed, not an error
		}

		VkResult result = vkDeviceWaitIdle(_context.GetDevice());
		if (result != VK_SUCCESS) {
			throw vkException("Failed to wait for device idle", result);
		}

		// just a copy of the handle value
		VkSwapchainKHR old_swapchain = _swapchain;

		DestroyFramebuffersAndViews();
		_swapchain = VK_NULL_HANDLE;

		// Create the new swapchain, telling the driver it may reuse resources from the old one
		// queries caps/extent, creates swapchain and image views
		CreateSwapchain(old_swapchain);
		CreateImageViews();
		CreateFramebuffers();

		// The new swapchain no longer needs the old one, so it can be released
		if (old_swapchain != VK_NULL_HANDLE) {
			vkDestroySwapchainKHR(_context.GetDevice(), old_swapchain, nullptr);
		}

		return true;
	}

	VkResult Swapchain::Acquire(VkSemaphore image_available, std::uint32_t& image_index) const {
		return vkAcquireNextImageKHR(_context.GetDevice(), _swapchain, std::numeric_limits<std::uint64_t>::max(),
			image_available, VK_NULL_HANDLE, &image_index);
	}

	VkResult Swapchain::Present(VkQueue present_queue, std::uint32_t image_index, VkSemaphore render_finished) const {
		VkPresentInfoKHR info{ };
		info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
		info.waitSemaphoreCount = 1;
		info.pWaitSemaphores = &render_finished;
		info.swapchainCount = 1;
		info.pSwapchains = &_swapchain;
		info.pImageIndices = &image_index;

		return vkQueuePresentKHR(present_queue, &info);
	}

	bool Swapchain::WaitForFramebuffer() {
		int width = 0, height = 0;
		glfwGetFramebufferSize(_window, &width, &height);

		while (width == 0 || height == 0) {
			if (glfwWindowShouldClose(_window)) {
				return false;
			}

			glfwWaitEvents();
			glfwGetFramebufferSize(_window, &width, &height);
		}

		return true;
	}

	void Swapchain::CreateSwapchain(VkSwapchainKHR old_swapchain) {
		VkPhysicalDevice physical_device = _context.GetPhysicalDevice();
		VkSurfaceKHR surface = _context.GetSurface();

		VkSurfaceCapabilitiesKHR caps{ };
		VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device, surface, &caps);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to get physical device surface capabilities", result);
		}

		std::uint32_t format_count = 0;
		result = vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &format_count, nullptr);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to get count of physical device surface formats", result);
		}

		std::vector<VkSurfaceFormatKHR> formats(format_count);
		result = vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &format_count, formats.data());
		if (result != VK_SUCCESS) {
			throw vkException("Failed to get physical device surface formats", result);
		}

		std::uint32_t mode_count = 0;
		result = vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, surface, &mode_count, nullptr);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to get count of physical device surface present modes", result);
		}

		std::vector<VkPresentModeKHR> modes(mode_count);
		result = vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, surface, &mode_count, modes.data());
		if (result != VK_SUCCESS) {
			throw vkException("Failed to get physical device surface present modes", result);
		}

		_surface_format = ChooseSurfaceFormat(formats);
		_present_mode = ChoosePresentMode(modes);
		_extent = ChooseExtent(caps, _window);

		// Request one more image than the minimum to avoid waiting on the driver,
		// clamped to the maximum if the surface has one (0 means no limit).
		std::uint32_t image_count = caps.minImageCount + 1;
		if (caps.maxImageCount > 0 && image_count > caps.maxImageCount) {
			image_count = caps.maxImageCount;
		}

		VkSwapchainCreateInfoKHR info{ };
		info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		info.surface = surface;
		info.minImageCount = image_count;
		info.imageFormat = _surface_format.format;
		info.imageColorSpace = _surface_format.colorSpace;
		info.imageExtent = _extent;
		info.imageArrayLayers = 1;
		info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

		std::uint32_t families[] = { _context.GetGraphicsFamily(), _context.GetPresentFamily() };
		if (families[0] != families[1]) {
			info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
			info.queueFamilyIndexCount = 2;
			info.pQueueFamilyIndices = families;
		} else {
			info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		}

		info.preTransform = caps.currentTransform;
		info.compositeAlpha = ChooseCompositeAlpha(caps.supportedCompositeAlpha);
		info.presentMode = _present_mode;
		info.clipped = VK_TRUE;
		info.oldSwapchain = old_swapchain;

		result = vkCreateSwapchainKHR(_context.GetDevice(), &info, nullptr, &_swapchain);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create swap chain", result);
		}

		std::uint32_t swap_img_count = 0;
		result = vkGetSwapchainImagesKHR(_context.GetDevice(), _swapchain, &swap_img_count, nullptr);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to get swapchain image count", result);
		}

		_images.resize(swap_img_count);
		result = vkGetSwapchainImagesKHR(_context.GetDevice(), _swapchain, &swap_img_count, _images.data());
		if (result != VK_SUCCESS) {
			throw vkException("Failed to enumerate swapchain images", result);
		}
	}

	void Swapchain::CreateImageViews() {
		_image_views.resize(_images.size());

		for (std::size_t index = 0; index < _images.size(); ++index) {
			VkImageViewCreateInfo info{ };
			info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			info.image = _images[index];
			info.viewType = VK_IMAGE_VIEW_TYPE_2D;
			info.format = _surface_format.format;
			info.components = {
				VK_COMPONENT_SWIZZLE_IDENTITY,
				VK_COMPONENT_SWIZZLE_IDENTITY,
				VK_COMPONENT_SWIZZLE_IDENTITY,
				VK_COMPONENT_SWIZZLE_IDENTITY
			};
			info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			info.subresourceRange.baseMipLevel = 0;
			info.subresourceRange.levelCount = 1;
			info.subresourceRange.baseArrayLayer = 0;
			info.subresourceRange.layerCount = 1;

			const VkResult result = vkCreateImageView(_context.GetDevice(), &info, nullptr, &_image_views[index]);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to create swapchain image view", result);
			}
		}
	}

	void Swapchain::CreateRenderPass() {
		VkAttachmentDescription attachment{ };
		attachment.format = _surface_format.format;
		attachment.samples = VK_SAMPLE_COUNT_1_BIT;
		attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

		VkAttachmentReference ref{ };
		ref.attachment = 0;
		ref.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		VkSubpassDescription subpass{ };
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &ref;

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
		info.pAttachments = &attachment;
		info.subpassCount = 1;
		info.pSubpasses = &subpass;
		info.dependencyCount = 1;
		info.pDependencies = &dependency;

		const VkResult result = vkCreateRenderPass(_context.GetDevice(), &info, nullptr, &_render_pass);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create render pass", result);
		}
	}

	void Swapchain::CreateFramebuffers() {
		_framebuffers.resize(_image_views.size());

		for (std::size_t index = 0; index < _image_views.size(); ++index) {
			VkImageView attachments[] = { _image_views[index] };

			VkFramebufferCreateInfo info{ };
			info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			info.renderPass = _render_pass;
			info.attachmentCount = 1;
			info.pAttachments = attachments;
			info.width = _extent.width;
			info.height = _extent.height;
			info.layers = 1;

			const VkResult result = vkCreateFramebuffer(_context.GetDevice(), &info, nullptr, &_framebuffers[index]);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to create frame buffer", result);
			}
		}
	}

	void Swapchain::DestroyFramebuffersAndViews() {
		VkDevice device = _context.GetDevice();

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

	VkSurfaceFormatKHR Swapchain::ChooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats) {
		if (formats.empty()) {
			throw std::runtime_error("No surface formats available");
		}

		for (const auto& fmt : formats) {
			if (fmt.format == VK_FORMAT_B8G8R8A8_SRGB && fmt.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
				return fmt;
			}
		}

		return formats.front();
	}

	VkPresentModeKHR Swapchain::ChoosePresentMode(const std::vector<VkPresentModeKHR>& modes) {
		if (modes.empty()) {
			throw std::runtime_error("No present modes available");
		}

		for (VkPresentModeKHR mode : modes) {
			if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
				return mode;
			}
		}

		return VK_PRESENT_MODE_FIFO_KHR;
	}

	VkExtent2D Swapchain::ChooseExtent(const VkSurfaceCapabilitiesKHR& caps, GLFWwindow* window) {
		// A width of UINT32_MAX means the surface lets us pick the size
		if (caps.currentExtent.width != std::numeric_limits<std::uint32_t>::max()) {
			return caps.currentExtent;
		}

		int width = 0;
		int height = 0;
		glfwGetFramebufferSize(window, &width, &height);

		VkExtent2D extent{ };
		extent.width = std::clamp(static_cast<std::uint32_t>(width),
			caps.minImageExtent.width, caps.maxImageExtent.width);
		extent.height = std::clamp(static_cast<std::uint32_t>(height),
			caps.minImageExtent.height, caps.maxImageExtent.height);

		return extent;
	}

	void Swapchain::Destroy() {
		VkDevice device = _context.GetDevice();
		const VkResult result = vkDeviceWaitIdle(device);
		if (result != VK_SUCCESS) {
			std::cerr << "Failed to wait for device idle " << string_VkResult(result)
					  << " " << std::source_location::current().function_name() << std::endl;
		}

		DestroyFramebuffersAndViews();

		if (_render_pass != VK_NULL_HANDLE) {
			vkDestroyRenderPass(device, _render_pass, nullptr);
			_render_pass = VK_NULL_HANDLE;
		}

		if (_swapchain != VK_NULL_HANDLE) {
			vkDestroySwapchainKHR(device, _swapchain, nullptr);
			_swapchain = VK_NULL_HANDLE;
		}
	}
} // namespace roulette
