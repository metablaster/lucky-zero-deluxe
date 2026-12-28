/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file SpriteDescriptor.cpp
 * @brief SpriteDescriptor class definition
 */

#include "pch.hpp"              // Precompiled header

#include "SpriteDescriptor.hpp" // Main header

#include "exception.hpp"        // vkException

namespace roulette {
	SpriteDescriptor::SpriteDescriptor(VkDevice device, VkDescriptorPool descriptor_pool) :
		_device(device),
		_descriptor_pool(descriptor_pool) {
		VkDescriptorSetLayoutBinding binding{ };
		binding.binding = 0;
		binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		binding.descriptorCount = 1;
		binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		VkDescriptorSetLayoutCreateInfo set_layout_info{ };
		set_layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		set_layout_info.bindingCount = 1;
		set_layout_info.pBindings = &binding;

		VkResult result = vkCreateDescriptorSetLayout(device, &set_layout_info, nullptr, &_descriptor_set_layout);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create sprite descriptor set layout", result);
		}
	}

	SpriteDescriptor::~SpriteDescriptor() {
		if (_descriptor_set_layout != VK_NULL_HANDLE) {
			vkDestroyDescriptorSetLayout(_device, _descriptor_set_layout, nullptr);
			_descriptor_set_layout = VK_NULL_HANDLE;
		}
	}

	VkDescriptorSet SpriteDescriptor::AllocateDescriptorSet() {
		VkDescriptorSetAllocateInfo allocate_info{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
			.pNext = nullptr,
			.descriptorPool = _descriptor_pool,
			.descriptorSetCount = 1,
			.pSetLayouts = &_descriptor_set_layout,
		};

		VkDescriptorSet set = VK_NULL_HANDLE;

		const VkResult result = vkAllocateDescriptorSets(_device, &allocate_info, &set);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to allocate sprite descriptor set", result);
		}

		return set;
	}

	void SpriteDescriptor::UpdateDescriptorSet(VkDescriptorSet set, VkSampler sampler, VkImageView image_view) {
		VkDescriptorImageInfo image_info{
			.sampler = sampler,
			.imageView = image_view,
			.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		};

		VkWriteDescriptorSet write{ };
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = set;
		write.dstBinding = 0;
		write.descriptorCount = 1;
		write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		write.pImageInfo = &image_info;

		vkUpdateDescriptorSets(_device, 1, &write, 0, nullptr);
	}
} // namespace roulette
