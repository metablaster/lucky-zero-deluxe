/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file FontPipeline.cpp
 * @brief FontPipeline class definition
 */

#include "pch.hpp"          // Precompiled header

#include "FontPipeline.hpp" // Main header

#include "exception.hpp"    // vkException
#include "pipeline.hpp"     // Pipeline

#include <stdexcept>        // std::invalid_argument

namespace roulette {
	FontPipeline::FontPipeline(VulkanContext& context, VkRenderPass render_pass, VkImageView atlas_view, VkSampler atlas_sampler) :
		_context(context) {
		if (render_pass == VK_NULL_HANDLE || atlas_view == VK_NULL_HANDLE || atlas_sampler == VK_NULL_HANDLE) {
			throw std::invalid_argument("Null handle was passed to constructor");
		}

		VkDevice device = _context.GetDevice();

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

		VkDescriptorPoolSize pool_size{ };
		pool_size.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		pool_size.descriptorCount = 1;

		VkDescriptorPoolCreateInfo pool_info{ };
		pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		pool_info.maxSets = 1;
		pool_info.poolSizeCount = 1;
		pool_info.pPoolSizes = &pool_size;

		result = vkCreateDescriptorPool(device, &pool_info, nullptr, &_descriptor_pool);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create font descriptor pool", result);
		}

		VkDescriptorSetAllocateInfo set_allocate_info{ };
		set_allocate_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		set_allocate_info.descriptorPool = _descriptor_pool;
		set_allocate_info.descriptorSetCount = 1;
		set_allocate_info.pSetLayouts = &_descriptor_set_layout;

		result = vkAllocateDescriptorSets(device, &set_allocate_info, &_descriptor_set);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to allocate font descriptor set", result);
		}

		VkDescriptorImageInfo image_info{ };
		image_info.sampler = atlas_sampler;
		image_info.imageView = atlas_view;
		image_info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		VkWriteDescriptorSet write{ };
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = _descriptor_set;
		write.dstBinding = 0;
		write.descriptorCount = 1;
		write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		write.pImageInfo = &image_info;

		vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);

		VkPushConstantRange projection_range{ };
		projection_range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
		projection_range.size = sizeof(float) * 16;

		VkPipelineLayoutCreateInfo layout_info{ };
		layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		layout_info.setLayoutCount = 1;
		layout_info.pSetLayouts = &_descriptor_set_layout;
		layout_info.pushConstantRangeCount = 1;
		layout_info.pPushConstantRanges = &projection_range;

		result = vkCreatePipelineLayout(device, &layout_info, nullptr, &_pipeline_layout);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create font pipeline layout", result);
		}

		PipelineConfig config;
		config.vertex_shader = "shaders/font.vert.spv";
		config.fragment_shader = "shaders/font.frag.spv";
		config.layout = _pipeline_layout;
		config.alpha_blending = true;
		config.bindings = {
			{ 0, static_cast<std::uint32_t>(sizeof(TextVertex)), VK_VERTEX_INPUT_RATE_VERTEX }
		};
		config.attributes = {
			{ 0, 0, VK_FORMAT_R32G32_SFLOAT,
				static_cast<std::uint32_t>(offsetof(TextVertex, position)) },
			{ 1, 0, VK_FORMAT_R32G32_SFLOAT,
				static_cast<std::uint32_t>(offsetof(TextVertex, uv)) },
			{ 2, 0, VK_FORMAT_R32G32B32A32_SFLOAT,
				static_cast<std::uint32_t>(offsetof(TextVertex, color)) }
		};

		_pipeline = std::make_unique<Pipeline>(device, render_pass, _context.GetPipelineCache(), config);
	}

	FontPipeline::~FontPipeline() {
		Destroy();
	}

	void FontPipeline::Bind(VkCommandBuffer cmd) const {
		_pipeline->Bind(cmd);
	}

	void FontPipeline::Destroy() noexcept {
		VkDevice device = _context.GetDevice();

		_pipeline.reset();

		if (_pipeline_layout != VK_NULL_HANDLE) {
			vkDestroyPipelineLayout(device, _pipeline_layout, nullptr);
			_pipeline_layout = VK_NULL_HANDLE;
		}
		if (_descriptor_pool != VK_NULL_HANDLE) {
			vkDestroyDescriptorPool(device, _descriptor_pool, nullptr);
			_descriptor_pool = VK_NULL_HANDLE;
			// vkDestroyDescriptorPool frees all sets allocated from the pool
			// You don't need to free them separately
			_descriptor_set = VK_NULL_HANDLE;
		}
		if (_descriptor_set_layout != VK_NULL_HANDLE) {
			vkDestroyDescriptorSetLayout(device, _descriptor_set_layout, nullptr);
			_descriptor_set_layout = VK_NULL_HANDLE;
		}
	}
} // namespace roulette
