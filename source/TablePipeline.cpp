/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file TablePipeline.cpp
 * @brief TablePipeline class definition
 */

#include "pch.hpp"           // Precompiled header

#include "TablePipeline.hpp" // Main header

#include "QuadMesh.hpp"      // QuadVertex
#include "TableCell.hpp"     // CellInstance
#include "exception.hpp"     // vkException

#include <cstddef>           // offsetof

namespace roulette {
	TablePipeline::TablePipeline(VulkanContext& context, VkRenderPass render_pass) :
		_context(context) {
		try {
			VkPushConstantRange projection_range{ };
			projection_range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
			projection_range.offset = 0;
			projection_range.size = sizeof(float) * 16;

			// Without desciptor set layout
			VkPipelineLayoutCreateInfo layout_info{ };
			layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
			layout_info.pushConstantRangeCount = 1;
			layout_info.pPushConstantRanges = &projection_range;

			VkResult result = vkCreatePipelineLayout(_context.GetDevice(), &layout_info, nullptr, &_pipeline_layout);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to create table pipeline layout", result);
			}

			PipelineConfig table_config;
			table_config.vertex_shader = "shaders/table.vert.spv";
			table_config.fragment_shader = "shaders/table.frag.spv";
			table_config.layout = _pipeline_layout;
			table_config.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;
			table_config.alpha_blending = false;
			table_config.bindings = {
				{ 0, static_cast<std::uint32_t>(sizeof(QuadVertex)), VK_VERTEX_INPUT_RATE_VERTEX },
				{ 1, static_cast<std::uint32_t>(sizeof(CellInstance)), VK_VERTEX_INPUT_RATE_INSTANCE }
			};
			table_config.attributes = {
				{ 0, 0, VK_FORMAT_R32G32_SFLOAT,
					static_cast<std::uint32_t>(offsetof(QuadVertex, position)) },
				{ 1, 1, VK_FORMAT_R32G32_SFLOAT,
					static_cast<std::uint32_t>(offsetof(CellInstance, position)) },
				{ 2, 1, VK_FORMAT_R32G32_SFLOAT,
					static_cast<std::uint32_t>(offsetof(CellInstance, size)) },
				{ 3, 1, VK_FORMAT_R32G32B32A32_SFLOAT,
					static_cast<std::uint32_t>(offsetof(CellInstance, color)) },
				{ 4, 1, VK_FORMAT_R32_UINT,
					static_cast<std::uint32_t>(offsetof(CellInstance, flags)) }
			};

			_pipeline = std::make_unique<Pipeline>(
				_context.GetDevice(), render_pass, _context.GetPipelineCache(), table_config);
		} catch (...) {
			Destroy();
			throw;
		}
	}

	TablePipeline::~TablePipeline() {
		Destroy();
	}

	void TablePipeline::Bind(VkCommandBuffer cmd) const {
		_pipeline->Bind(cmd);
	}

	void TablePipeline::Destroy() noexcept {
		_pipeline.reset();

		if (_pipeline_layout != VK_NULL_HANDLE) {
			vkDestroyPipelineLayout(_context.GetDevice(), _pipeline_layout, nullptr);
			_pipeline_layout = VK_NULL_HANDLE;
		}
	}
} // namespace roulette
