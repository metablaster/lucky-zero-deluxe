/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file FrameRenderer.cpp
 * @brief FrameRenderer class definition
 */

#include "pch.hpp"                        // Precompiled header

#include "FrameRenderer.hpp"              // Main header

#include "VulkanContext.hpp"              // VulkanContext
#include "swapchain.hpp"                  // Swapchain
#ifdef ROULETTE_DEBUG
	#include "color.hpp"                  // Color
#endif
#include "exception.hpp"                  // vkException

#include <vulkan/vk_enum_string_helper.h> // string_VkResult

#include <cstdint>                        // std::uint32_t, std::uint64_t
#include <iostream>                       // std::cerr, std::endl
#include <limits>                         // std::numeric_limits
#include <source_location>                // std::source_location
#include <stdexcept>                      // std::runtime_error

namespace roulette {
	FrameRenderer::FrameRenderer(VulkanContext& context, Swapchain& swapchain) :
		_context(context),
		_swapchain(swapchain) {
		try {
			CreateSyncObjects();
			CreateCommandBuffers();
			CreateRenderFinishedSemaphores();
		} catch (const vkException&) {
			Destroy();
			throw;
		} catch (const std::runtime_error&) {
			Destroy();
			throw;
		}
	}

	FrameRenderer::~FrameRenderer() {
		Destroy();
	}

	VkResult FrameRenderer::DrawFrame(const RecordFunc& record) {
		VkDevice device = _context.GetDevice();

		VkResult result = vkWaitForFences(device, 1, &_in_flight, VK_TRUE, std::numeric_limits<std::uint64_t>::max());
		if (result != VK_SUCCESS) {
			throw vkException("Failed to wait for in-flight fence", result);
		}

		std::uint32_t index = 0;
		result = _swapchain.Acquire(_image_available, index);
		switch (result) {
			case VK_SUCCESS:
			case VK_SUBOPTIMAL_KHR:
				break;
			case VK_ERROR_OUT_OF_DATE_KHR:
				return result; // Fence stays signaled, nothing was submitted
			default:
				throw vkException("Failed to acquire swapchain image", result);
		}

		// Reset only after a successful acquire so a skipped frame never leaves the fence unsignaled
		result = vkResetFences(device, 1, &_in_flight);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to reset in-flight fence", result);
		}

		RecordCommands(_cmd_buffers[index], index, record);

		VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

		VkSubmitInfo submit{ };
		submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submit.waitSemaphoreCount = 1;
		submit.pWaitSemaphores = &_image_available;
		submit.pWaitDstStageMask = &wait_stage;
		submit.commandBufferCount = 1;
		submit.pCommandBuffers = &_cmd_buffers[index];
		submit.signalSemaphoreCount = 1;
		submit.pSignalSemaphores = &_render_finished[index];

		result = vkQueueSubmit(_context.GetGraphicsQueue(), 1, &submit, _in_flight);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to submit draw command buffer", result);
		}

		result = _swapchain.Present(_context.GetPresentQueue(), index, _render_finished[index]);
		if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR && result != VK_ERROR_OUT_OF_DATE_KHR) {
			throw vkException("Failed to present swapchain image", result);
		}

		return result;
	}

	void FrameRenderer::Recreate() {
		VkResult result = vkDeviceWaitIdle(_context.GetDevice());
		if (result != VK_SUCCESS) {
			throw vkException("Failed to wait for device idle", result);
		}

		// WaitForFramebuffer() in Swapchain

		DestroyRenderFinishedSemaphores();
		FreeCommandBuffers();
		CreateCommandBuffers();
		CreateRenderFinishedSemaphores();
	}

	void FrameRenderer::CreateSyncObjects() {
		VkDevice device = _context.GetDevice();

		VkSemaphoreCreateInfo semaphore_info{ };
		semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		VkResult result = vkCreateSemaphore(device, &semaphore_info, nullptr, &_image_available);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create image available semaphore", result);
		}

		VkFenceCreateInfo fence_info{ };
		fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fence_info.flags = VK_FENCE_CREATE_SIGNALED_BIT; // First frame must not block

		result = vkCreateFence(device, &fence_info, nullptr, &_in_flight);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create in-flight fence", result);
		}
	}

	void FrameRenderer::CreateCommandBuffers() {
		VkCommandBufferAllocateInfo alloc_info{ };
		alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		alloc_info.commandPool = _context.GetCommandPool();
		alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		alloc_info.commandBufferCount = _swapchain.GetImageCount();

		_cmd_buffers.resize(alloc_info.commandBufferCount);

		VkResult result = vkAllocateCommandBuffers(_context.GetDevice(), &alloc_info, _cmd_buffers.data());
		if (result != VK_SUCCESS) {
			throw vkException("Failed to allocate command buffers", result);
		}
	}

	void FrameRenderer::CreateRenderFinishedSemaphores() {
		_render_finished.resize(_swapchain.GetImageCount());

		VkSemaphoreCreateInfo semaphore_info{ };
		semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		for (VkSemaphore& semaphore : _render_finished) {
			const VkResult result = vkCreateSemaphore(_context.GetDevice(), &semaphore_info, nullptr, &semaphore);

			if (result != VK_SUCCESS) {
				throw vkException("Failed to create render finished semaphore", result);
			}
		}
	}

	void FrameRenderer::FreeCommandBuffers() {
		if (!_cmd_buffers.empty()) {
			vkFreeCommandBuffers(_context.GetDevice(), _context.GetCommandPool(),
				static_cast<std::uint32_t>(_cmd_buffers.size()), _cmd_buffers.data());
		}

		_cmd_buffers.clear();
	}

	void FrameRenderer::DestroyRenderFinishedSemaphores() {
		for (VkSemaphore semaphore : _render_finished) {
			vkDestroySemaphore(_context.GetDevice(), semaphore, nullptr);
		}

		_render_finished.clear();
	}

	void FrameRenderer::RecordCommands(VkCommandBuffer cmd, std::uint32_t index, const RecordFunc& record) {
		VkResult result = vkResetCommandBuffer(cmd, 0);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to reset command buffer", result);
		}

		VkCommandBufferBeginInfo begin_info{ };
		begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

		result = vkBeginCommandBuffer(cmd, &begin_info);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to begin command buffer", result);
		}

		VkExtent2D extent = _swapchain.GetExtent();

		VkClearValue clear{ };
		clear.color = { { 0.44F, 0.54F, 0.59F, 1.0F } };
		// clear.color = Color::ToVkClearColorRgb8Linear(138, 6, 11);

		VkRenderPassBeginInfo render_pass_info{ };
		render_pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		render_pass_info.renderPass = _swapchain.GetRenderPass();
		render_pass_info.framebuffer = _swapchain.GetFramebuffer(index);
		render_pass_info.renderArea.offset = { 0, 0 };
		render_pass_info.renderArea.extent = extent;
		render_pass_info.clearValueCount = 1;
		render_pass_info.pClearValues = &clear;

		vkCmdBeginRenderPass(cmd, &render_pass_info, VK_SUBPASS_CONTENTS_INLINE);

		if (record) {
			record(cmd, extent);
		}

		vkCmdEndRenderPass(cmd);

		result = vkEndCommandBuffer(cmd);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to end command buffer", result);
		}
	}

	void FrameRenderer::Destroy() {
		VkDevice device = _context.GetDevice();

		VkResult result = vkDeviceWaitIdle(device);
		if (result != VK_SUCCESS) {
			std::cerr << "Failed to wait for device idle " << string_VkResult(result)
					  << " " << std::source_location::current().function_name() << std::endl;
		}

		DestroyRenderFinishedSemaphores();
		vkDestroyFence(device, _in_flight, nullptr);
		vkDestroySemaphore(device, _image_available, nullptr);
		FreeCommandBuffers();

		_in_flight = VK_NULL_HANDLE;
		_image_available = VK_NULL_HANDLE;
	}
} // namespace roulette
