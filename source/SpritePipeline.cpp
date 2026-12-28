/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file SpritePipeline.cpp
 * @brief SpritePipeline class definition
 */

#include "pch.hpp"            // Precompiled header

#include "SpritePipeline.hpp" // Main header

#include "exception.hpp"      // vkException

#include <cstdint>            // std::uint32_t
#include <stdexcept>          // std::invalid_argument

namespace roulette {
	namespace {
		/** @brief Maximum number of texture descriptor sets allocated by this pipeline */
		constexpr std::uint32_t max_texture_sets = 512;
	} // namespace

	SpritePipeline::SpritePipeline(VkDevice device, VkRenderPass render_pass, VkPipelineCache pipeline_cache) :
		_device(device) {
		try {
			VkDescriptorSetLayoutBinding binding{ };
			binding.binding = 0;
			binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			binding.descriptorCount = 1;
			binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

			VkDescriptorSetLayoutCreateInfo set_layout_info{ };
			set_layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
			set_layout_info.bindingCount = 1;
			set_layout_info.pBindings = &binding;

			VkResult result = vkCreateDescriptorSetLayout(_device, &set_layout_info, nullptr, &_descriptor_set_layout);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to create image descriptor set layout", result);
			}

			VkPushConstantRange push_constant{ };
			push_constant.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
			push_constant.offset = 0;
			push_constant.size = sizeof(float) * 6;

			VkPipelineLayoutCreateInfo pipeline_layout_info{ };
			pipeline_layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
			pipeline_layout_info.setLayoutCount = 1;
			pipeline_layout_info.pSetLayouts = &_descriptor_set_layout;
			pipeline_layout_info.pushConstantRangeCount = 1;
			pipeline_layout_info.pPushConstantRanges = &push_constant;

			result = vkCreatePipelineLayout(_device, &pipeline_layout_info, nullptr, &_pipeline_layout);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to create image pipeline layout", result);
			}

			VkDescriptorPoolSize pool_size{
				VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, max_texture_sets
			};

			VkDescriptorPoolCreateInfo pool_info{ };
			pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
			pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
			pool_info.maxSets = max_texture_sets;
			pool_info.poolSizeCount = 1;
			pool_info.pPoolSizes = &pool_size;

			result = vkCreateDescriptorPool(_device, &pool_info, nullptr, &_descriptor_pool);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to create image descriptor pool", result);
			}

			PipelineConfig config;
			config.vertex_shader = "shaders/texture.vert.spv";
			config.fragment_shader = "shaders/texture.frag.spv";
			config.layout = _pipeline_layout;
			config.alpha_blending = true;
			_pipeline = std::make_unique<Pipeline>(_device, render_pass, pipeline_cache, config);
		} catch (...) {
			Destroy();
			throw;
		}
	}

	SpritePipeline::~SpritePipeline() {
		Destroy();
	}

	void SpritePipeline::Bind(VkCommandBuffer cmd) const {
		_pipeline->Bind(cmd);
	}

	void SpritePipeline::Destroy() noexcept {
		_pipeline.reset();

		if (_descriptor_pool != VK_NULL_HANDLE) {
			vkDestroyDescriptorPool(_device, _descriptor_pool, nullptr);
			_descriptor_pool = VK_NULL_HANDLE;
		}
		if (_pipeline_layout != VK_NULL_HANDLE) {
			vkDestroyPipelineLayout(_device, _pipeline_layout, nullptr);
			_pipeline_layout = VK_NULL_HANDLE;
		}
		if (_descriptor_set_layout != VK_NULL_HANDLE) {
			vkDestroyDescriptorSetLayout(_device, _descriptor_set_layout, nullptr);
			_descriptor_set_layout = VK_NULL_HANDLE;
		}
	}
} // namespace roulette
