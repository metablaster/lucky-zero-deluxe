/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file ImageRenderer.cpp
 * @brief Texture class definition
 */

#include "pch.hpp"       // Precompiled header

#include "texture.hpp"   // Main header

#include "exception.hpp" // vkException

namespace roulette {
	Texture::Texture(VkPhysicalDevice phy_device, VkDevice device, VkCommandPool pool, VkQueue queue, const std::string& path) :
		_device(device) {
		int width = 0, height = 0, channels = 0;

		// Force 4 channels so the data matches VK_FORMAT_R8G8B8A8_SRGB
		stbi_uc* pixels = stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
		if (pixels == nullptr) {
			destroy();
			throw std::runtime_error("Failed to load image " + path + ": " + stbi_failure_reason());
		}

		_width = static_cast<uint32_t>(width);
		_height = static_cast<uint32_t>(height);
		const VkDeviceSize size = static_cast<VkDeviceSize>(width) * height * 4;

		// Staging buffer in host-visible memory
		VkBuffer staging = VK_NULL_HANDLE;
		VkDeviceMemory staging_mem = VK_NULL_HANDLE;
		CreateBuffer(phy_device, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, staging, staging_mem);

		void* data = nullptr;
		VkResult result = vkMapMemory(_device, staging_mem, 0, size, 0, &data);
		if (result != VK_SUCCESS) {
			destroy();
			throw vkException("Failed to create texture image", result);
		}

		memcpy(data, pixels, static_cast<size_t>(size));
		vkUnmapMemory(_device, staging_mem);
		stbi_image_free(pixels);

		// Device-local image. The sRGB format matches the sRGB swapchain, so colours come out correct
		VkImageCreateInfo ici{ };
		ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		ici.imageType = VK_IMAGE_TYPE_2D;
		ici.format = VK_FORMAT_R8G8B8A8_SRGB;
		ici.extent = { _width, _height, 1 };
		ici.mipLevels = 1;
		ici.arrayLayers = 1;
		ici.samples = VK_SAMPLE_COUNT_1_BIT;
		ici.tiling = VK_IMAGE_TILING_OPTIMAL;
		ici.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		ici.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		result = vkCreateImage(_device, &ici, nullptr, &_image);
		if (result != VK_SUCCESS) {
			destroy();
			throw vkException("Failed to create texture image", result);
		}

		VkMemoryRequirements req{ };
		vkGetImageMemoryRequirements(_device, _image, &req);

		VkMemoryAllocateInfo mai{ };
		mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		mai.allocationSize = req.size;
		mai.memoryTypeIndex = FindMemoryType(phy_device, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

		result = vkAllocateMemory(_device, &mai, nullptr, &_memory);
		if (result != VK_SUCCESS) {
			destroy();
			throw vkException("Failed to allocate texture memory", result);
		}

		vkBindImageMemory(_device, _image, _memory, 0);

		// Copy staging buffer into the image using a one-time command buffer
		VkCommandBufferAllocateInfo cbai{ };
		cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		cbai.commandPool = pool;
		cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		cbai.commandBufferCount = 1;
		VkCommandBuffer cmd = VK_NULL_HANDLE;
		vkAllocateCommandBuffers(_device, &cbai, &cmd);

		VkCommandBufferBeginInfo bi{ };
		bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
		vkBeginCommandBuffer(cmd, &bi);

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

		VkSubmitInfo si{ };
		si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		si.commandBufferCount = 1;
		si.pCommandBuffers = &cmd;
		vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE);
		vkQueueWaitIdle(queue); // Fine for a one-off load at startup
		vkFreeCommandBuffers(_device, pool, 1, &cmd);

		vkDestroyBuffer(_device, staging, nullptr);
		vkFreeMemory(_device, staging_mem, nullptr);

		// Image view
		VkImageViewCreateInfo ivci{ };
		ivci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		ivci.image = _image;
		ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
		ivci.format = VK_FORMAT_R8G8B8A8_SRGB;
		ivci.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

		result = vkCreateImageView(_device, &ivci, nullptr, &_view);
		if (result != VK_SUCCESS) {
			destroy();
			throw vkException("Failed to create texture image view", result);
		}

		// Sampler
		VkSamplerCreateInfo sci{ };
		sci.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
		sci.magFilter = VK_FILTER_LINEAR;
		sci.minFilter = VK_FILTER_LINEAR;
		sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sci.maxLod = 0.0F;

		result = vkCreateSampler(_device, &sci, nullptr, &_sampler);
		if (result != VK_SUCCESS) {
			destroy();
			throw vkException("Failed to create sampler", result);
		}
	}

	Texture::~Texture() {
		destroy();
	}

	void Texture::CreateBuffer(
		VkPhysicalDevice phy_device, VkDeviceSize size, VkBufferUsageFlags usage,
		VkMemoryPropertyFlags props, VkBuffer& buffer, VkDeviceMemory& memory) {
		VkBufferCreateInfo bci{ };
		bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
		bci.size = size;
		bci.usage = usage;
		bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

		VkResult result = vkCreateBuffer(_device, &bci, nullptr, &buffer);
		if (result != VK_SUCCESS) {
			destroy();
			throw vkException("Failed to create buffer", result);
		}

		VkMemoryRequirements req{ };
		vkGetBufferMemoryRequirements(_device, buffer, &req);

		VkMemoryAllocateInfo mai{ };
		mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		mai.allocationSize = req.size;
		mai.memoryTypeIndex = FindMemoryType(phy_device, req.memoryTypeBits, props);

		result = vkAllocateMemory(_device, &mai, nullptr, &memory);
		if (result != VK_SUCCESS) {
			destroy();
			throw vkException("Failed to allocate buffer memory", result);
		}

		result = vkBindBufferMemory(_device, buffer, memory, 0);
		if (result != VK_SUCCESS) {
			destroy();
			throw vkException("Failed to allocate buffer memory", result);
		}
	}

	uint32_t Texture::FindMemoryType(VkPhysicalDevice phy_device, uint32_t type_filter, VkMemoryPropertyFlags props) {
		VkPhysicalDeviceMemoryProperties mem{ };
		vkGetPhysicalDeviceMemoryProperties(phy_device, &mem);

		for (uint32_t index = 0; index < mem.memoryTypeCount; ++index) {
			if ((type_filter & (1U << index)) && (mem.memoryTypes[index].propertyFlags & props) == props) {
				return index;
			}
		}

		destroy();
		throw std::runtime_error("No suitable memory type found");
	}

	void Texture::destroy() {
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
