/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file FontDescriptor.cpp
 * @brief FontDescriptor class definition
 */

#include "pch.hpp"            // Precompiled header

#include "FontDescriptor.hpp" // Main header

#include "exception.hpp"      // vkException

namespace roulette {
	FontDescriptor::FontDescriptor(VkDevice device, VkDescriptorPool descriptor_pool) :
		_device(device) {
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
			throw vkException("Failed to create font descriptor set layout", result);
		}

		VkDescriptorSetAllocateInfo set_allocate_info{ };
		set_allocate_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		set_allocate_info.descriptorPool = descriptor_pool;
		set_allocate_info.descriptorSetCount = 1;
		set_allocate_info.pSetLayouts = &_descriptor_set_layout;

		result = vkAllocateDescriptorSets(device, &set_allocate_info, &_descriptor_set);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to allocate font descriptor set", result);
		}
	}

	FontDescriptor::~FontDescriptor() {
		// vkDestroyDescriptorPool frees all sets allocated from the pool
		// You don't need to free them separately
		_descriptor_set = VK_NULL_HANDLE;

		if (_descriptor_set_layout != VK_NULL_HANDLE) {
			vkDestroyDescriptorSetLayout(_device, _descriptor_set_layout, nullptr);
			_descriptor_set_layout = VK_NULL_HANDLE;
		}
	}

	void FontDescriptor::UpdateDescriptorSet(VkSampler atlas_sampler, VkImageView atlas_view) {
		VkDescriptorImageInfo image_info{
			.sampler = atlas_sampler,
			.imageView = atlas_view,
			.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		};

		VkWriteDescriptorSet write{ };
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = _descriptor_set;
		write.dstBinding = 0;
		write.descriptorCount = 1;
		write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		write.pImageInfo = &image_info;

		vkUpdateDescriptorSets(_device, 1, &write, 0, nullptr);
	}
} // namespace roulette
