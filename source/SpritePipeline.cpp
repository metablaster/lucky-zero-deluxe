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

namespace roulette {
	SpritePipeline::SpritePipeline(VulkanContext& context, VkRenderPass render_pass, const SpriteDescriptor& descriptor) :
		_context(context) {
		try {
			VkDescriptorSetLayout descriptor_set_layout = descriptor.GetLayout();

			VkPushConstantRange projection_range{ };
			projection_range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
			projection_range.offset = 0;
			projection_range.size = sizeof(float) * 6;

			VkPipelineLayoutCreateInfo layout_info{ };
			layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
			layout_info.setLayoutCount = 1;
			layout_info.pSetLayouts = &descriptor_set_layout;
			layout_info.pushConstantRangeCount = 1;
			layout_info.pPushConstantRanges = &projection_range;

			const VkResult result = vkCreatePipelineLayout(_context.GetDevice(), &layout_info, nullptr, &_pipeline_layout);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to create sprite pipeline layout", result);
			}

			PipelineConfig config;
			config.vertex_shader = "shaders/texture.vert.spv";
			config.fragment_shader = "shaders/texture.frag.spv";
			config.layout = _pipeline_layout;
			config.alpha_blending = true;

			_pipeline = std::make_unique<Pipeline>(_context.GetDevice(), render_pass, _context.GetPipelineCache(), config);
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

		if (_pipeline_layout != VK_NULL_HANDLE) {
			vkDestroyPipelineLayout(_context.GetDevice(), _pipeline_layout, nullptr);
			_pipeline_layout = VK_NULL_HANDLE;
		}
	}
} // namespace roulette
