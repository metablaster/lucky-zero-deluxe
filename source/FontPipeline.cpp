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

#include <cstddef>          // offsetof

namespace roulette {
	FontPipeline::FontPipeline(VulkanContext& context, VkRenderPass render_pass, const FontDescriptor& descriptor) :
		_context(context) {
		try {
			VkDescriptorSetLayout descriptor_set_layout = descriptor.GetLayout();

			VkPushConstantRange projection_range{ };
			projection_range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
			projection_range.size = sizeof(float) * 16;

			VkPipelineLayoutCreateInfo layout_info{ };
			layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
			layout_info.setLayoutCount = 1;
			layout_info.pSetLayouts = &descriptor_set_layout;
			layout_info.pushConstantRangeCount = 1;
			layout_info.pPushConstantRanges = &projection_range;

			const VkResult result = vkCreatePipelineLayout(_context.GetDevice(), &layout_info, nullptr, &_pipeline_layout);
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

			_pipeline = std::make_unique<Pipeline>(_context.GetDevice(), render_pass, _context.GetPipelineCache(), config);
		} catch (...) {
			Destroy();
			throw;
		}
	}

	FontPipeline::~FontPipeline() {
		Destroy();
	}

	void FontPipeline::Bind(VkCommandBuffer cmd) const {
		_pipeline->Bind(cmd);
	}

	void FontPipeline::Destroy() noexcept {
		_pipeline.reset();

		if (_pipeline_layout != VK_NULL_HANDLE) {
			vkDestroyPipelineLayout(_context.GetDevice(), _pipeline_layout, nullptr);
			_pipeline_layout = VK_NULL_HANDLE;
		}
	}
} // namespace roulette
