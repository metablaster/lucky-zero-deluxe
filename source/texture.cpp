/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file texture.cpp
 * @brief Texture class definition
 */

#include "pch.hpp"         // Precompiled header

#include "texture.hpp"     // Main header

#include "exception.hpp"   // vkException

#include <stb/stb_image.h> // stbi_load, stbi_image_free

#include <algorithm>       // std::clamp
#include <cmath>           // std::floor, std::isfinite
#include <cstddef>         // std::size_t
#include <cstring>         // std::memcpy
#include <memory>          // std::unique_ptr
#include <stdexcept>       // std::runtime_error

namespace roulette {
	Texture::Texture(VulkanContext& context, const std::string& path) :
		_device(context.GetDevice()) {
		int width = 0, height = 0, channels = 0;

		// Force 4 channels so the data matches VK_FORMAT_R8G8B8A8_SRGB
		std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
			stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha), &stbi_image_free);

		if (pixels == nullptr) {
			Destroy();
			throw std::runtime_error("Failed to load image " + path + ": " + stbi_failure_reason());
		}

		_width = static_cast<std::uint32_t>(width);
		_height = static_cast<std::uint32_t>(height);
		_alpha.resize(static_cast<std::size_t>(_width) * _height);

		for (std::size_t i = 0; i < _alpha.size(); ++i) {
			_alpha[i] = pixels.get()[i * 4 + 3];
		}

		const VkDeviceSize size = static_cast<VkDeviceSize>(width) * height * 4;

		// Staging buffer in host-visible memory
		VkBuffer staging = VK_NULL_HANDLE;
		VkDeviceMemory staging_mem = VK_NULL_HANDLE;
		CreateBuffer(context.GetPhysicalDevice(), size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, staging, staging_mem);

		void* data = nullptr;
		VkResult result = vkMapMemory(_device, staging_mem, 0, size, 0, &data);
		if (result != VK_SUCCESS) {
			Destroy();
			throw vkException("Failed to create texture image", result);
		}

		std::memcpy(data, pixels.get(), static_cast<std::size_t>(size));
		vkUnmapMemory(_device, staging_mem);

		// Device-local image. The sRGB format matches the sRGB swapchain, so colours come out correct
		VkImageCreateInfo img_info{ };
		img_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		img_info.imageType = VK_IMAGE_TYPE_2D;
		img_info.format = VK_FORMAT_R8G8B8A8_SRGB;
		img_info.extent = { _width, _height, 1 };
		img_info.mipLevels = 1;
		img_info.arrayLayers = 1;
		img_info.samples = VK_SAMPLE_COUNT_1_BIT;
		img_info.tiling = VK_IMAGE_TILING_OPTIMAL;
		img_info.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		img_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		img_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		result = vkCreateImage(_device, &img_info, nullptr, &_image);
		if (result != VK_SUCCESS) {
			Destroy();
			throw vkException("Failed to create texture image", result);
		}

		VkMemoryRequirements requirements{ };
		vkGetImageMemoryRequirements(_device, _image, &requirements);

		VkMemoryAllocateInfo alloc_info{ };
		alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		alloc_info.allocationSize = requirements.size;
		alloc_info.memoryTypeIndex = FindMemoryType(context.GetPhysicalDevice(),
			requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

		result = vkAllocateMemory(_device, &alloc_info, nullptr, &_memory);
		if (result != VK_SUCCESS) {
			Destroy();
			throw vkException("Failed to allocate texture memory", result);
		}

		vkBindImageMemory(_device, _image, _memory, 0);

		// Copy staging buffer into the image using a one-time command buffer
		VkCommandBufferAllocateInfo buff_info{ };
		buff_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		buff_info.commandPool = context.GetCommandPool();
		buff_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		buff_info.commandBufferCount = 1;
		VkCommandBuffer cmd = VK_NULL_HANDLE;
		vkAllocateCommandBuffers(_device, &buff_info, &cmd);

		VkCommandBufferBeginInfo begin_info{ };
		begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
		vkBeginCommandBuffer(cmd, &begin_info);

		VkImageMemoryBarrier barrier{ };
		barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
		barrier.image = _image;
		barrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;

		// Undefined -> transfer destination
		barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		barrier.srcAccessMask = 0;
		barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
			0, 0, nullptr, 0, nullptr, 1, &barrier);

		VkBufferImageCopy region{ };
		region.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
		region.imageExtent = { _width, _height, 1 };
		vkCmdCopyBufferToImage(cmd, staging, _image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

		// Transfer destination -> shader read
		barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
		vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
			0, 0, nullptr, 0, nullptr, 1, &barrier);

		vkEndCommandBuffer(cmd);

		VkSubmitInfo submit_info{ };
		submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submit_info.commandBufferCount = 1;
		submit_info.pCommandBuffers = &cmd;
		vkQueueSubmit(context.GetGraphicsQueue(), 1, &submit_info, VK_NULL_HANDLE);
		vkQueueWaitIdle(context.GetGraphicsQueue()); // Fine for a one-off load at startup
		vkFreeCommandBuffers(_device, context.GetCommandPool(), 1, &cmd);

		vkDestroyBuffer(_device, staging, nullptr);
		vkFreeMemory(_device, staging_mem, nullptr);

		// Image view
		VkImageViewCreateInfo img_view_info{ };
		img_view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		img_view_info.image = _image;
		img_view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
		img_view_info.format = VK_FORMAT_R8G8B8A8_SRGB;
		img_view_info.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

		result = vkCreateImageView(_device, &img_view_info, nullptr, &_view);
		if (result != VK_SUCCESS) {
			Destroy();
			throw vkException("Failed to create texture image view", result);
		}

		// Sampler
		VkSamplerCreateInfo sampler_info{ };
		sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
		sampler_info.magFilter = VK_FILTER_LINEAR;
		sampler_info.minFilter = VK_FILTER_LINEAR;
		sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sampler_info.maxLod = 0.0F;

		result = vkCreateSampler(_device, &sampler_info, nullptr, &_sampler);
		if (result != VK_SUCCESS) {
			Destroy();
			throw vkException("Failed to create sampler", result);
		}
	}

	Texture::~Texture() {
		Destroy();
	}

	bool Texture::IsVisibleAt(float u, float v) const noexcept {
		if (_width == 0 || _height == 0 || !std::isfinite(u) || !std::isfinite(v) || u < 0.0F || u > 1.0F || v < 0.0F || v > 1.0F) {
			return false;
		}

		const float sample_x = std::clamp(
			u * static_cast<float>(_width) - 0.5F, 0.0F, static_cast<float>(_width - 1));
		const float sample_y = std::clamp(
			v * static_cast<float>(_height) - 0.5F, 0.0F, static_cast<float>(_height - 1));

		const std::uint32_t x0 = static_cast<std::uint32_t>(std::floor(sample_x));
		const std::uint32_t y0 = static_cast<std::uint32_t>(std::floor(sample_y));
		const std::uint32_t x1 = std::min(x0 + 1, _width - 1);
		const std::uint32_t y1 = std::min(y0 + 1, _height - 1);
		const float tx = sample_x - static_cast<float>(x0);
		const float ty = sample_y - static_cast<float>(y0);

		const auto alpha_at = [this](std::uint32_t x, std::uint32_t y) {
			return static_cast<float>(_alpha[static_cast<std::size_t>(y) * _width + x]);
		};

		const float top_alpha = alpha_at(x0, y0) * (1.0F - tx) + alpha_at(x1, y0) * tx;
		const float bottom_alpha = alpha_at(x0, y1) * (1.0F - tx) + alpha_at(x1, y1) * tx;
		return top_alpha * (1.0F - ty) + bottom_alpha * ty > 0.0F;
	}

	void Texture::CreateBuffer(
		VkPhysicalDevice phy_device, VkDeviceSize size, VkBufferUsageFlags usage,
		VkMemoryPropertyFlags props, VkBuffer& buffer, VkDeviceMemory& memory) {
		VkBufferCreateInfo buff_info{ };
		buff_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
		buff_info.size = size;
		buff_info.usage = usage;
		buff_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

		VkResult result = vkCreateBuffer(_device, &buff_info, nullptr, &buffer);
		if (result != VK_SUCCESS) {
			Destroy();
			throw vkException("Failed to create buffer", result);
		}

		VkMemoryRequirements requirements{ };
		vkGetBufferMemoryRequirements(_device, buffer, &requirements);

		VkMemoryAllocateInfo alloc_info{ };
		alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		alloc_info.allocationSize = requirements.size;
		alloc_info.memoryTypeIndex = FindMemoryType(phy_device, requirements.memoryTypeBits, props);

		result = vkAllocateMemory(_device, &alloc_info, nullptr, &memory);
		if (result != VK_SUCCESS) {
			Destroy();
			throw vkException("Failed to allocate buffer memory", result);
		}

		result = vkBindBufferMemory(_device, buffer, memory, 0);
		if (result != VK_SUCCESS) {
			Destroy();
			throw vkException("Failed to allocate buffer memory", result);
		}
	}

	std::uint32_t Texture::FindMemoryType(VkPhysicalDevice phy_device, std::uint32_t type_filter, VkMemoryPropertyFlags props) {
		VkPhysicalDeviceMemoryProperties mem{ };
		vkGetPhysicalDeviceMemoryProperties(phy_device, &mem);

		for (std::uint32_t index = 0; index < mem.memoryTypeCount; ++index) {
			if ((type_filter & (1U << index)) && (mem.memoryTypes[index].propertyFlags & props) == props) {
				return index;
			}
		}

		Destroy();
		throw std::runtime_error("No suitable memory type found");
	}

	void Texture::Destroy() noexcept {
		if (_sampler != VK_NULL_HANDLE) {
			vkDestroySampler(_device, _sampler, nullptr);
			_sampler = VK_NULL_HANDLE;
		}

		if (_view != VK_NULL_HANDLE) {
			vkDestroyImageView(_device, _view, nullptr);
			_view = VK_NULL_HANDLE;
		}

		if (_image != VK_NULL_HANDLE) {
			vkDestroyImage(_device, _image, nullptr);
			_image = VK_NULL_HANDLE;
		}

		if (_memory != VK_NULL_HANDLE) {
			vkFreeMemory(_device, _memory, nullptr);
			_memory = VK_NULL_HANDLE;
		}
	}
} // namespace roulette
