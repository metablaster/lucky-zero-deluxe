/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file GridRenderer.cpp
 * @brief GridRenderer class definition
 */

#include "pch.hpp"          // Precompiled header

#include "GridRenderer.hpp" // Main header

#include "QuadMesh.hpp"     // QuadMesh
#include "pipeline.hpp"     // Pipeline

namespace roulette {
	// Column-major orthographic projection with (0,0) at the top-left
	static void MakeOrtho(float out[16], float width, float height) {
			std::memset(out, 0, 16 * sizeof(float));
			out[0] = 2.0F / width;
			out[5] = 2.0F / height;
			out[10] = 1.0F;
			out[12] = -1.0F;
			out[13] = -1.0F;
			out[15] = 1.0F;
		}

	GridRenderer::GridRenderer(VmaAllocator allocator,
		VkPipelineLayout pipeline_layout,
		const Pipeline& pipeline,
		const QuadMesh& quad_mesh,
		std::size_t max_cells) :
		_pipeline_layout(pipeline_layout),
		_pipeline(pipeline),
		_quad_mesh(quad_mesh),
		_instance_buffer(allocator,
			max_cells * sizeof(CellInstance),
			VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
			true),
		_max_cells(max_cells) { }

	void GridRenderer::UpdateInstances(const RouletteGridLayout& layout) {
		const auto& cells = layout.GetCells();
		if (cells.size() > _max_cells) {
			throw std::runtime_error("Layout has more cells than the instance buffer can hold");
		}

		std::vector<CellInstance> instances;
		instances.reserve(cells.size());
		for (const auto& cell : cells) {
			instances.push_back(cell.ToInstance());
		}

		if (instances.size() > 0) {
			// TODO: Verify it does not write into the same buffer that frames still in flight may be reading
			_instance_buffer.write(instances.data(), instances.size() * sizeof(CellInstance));
			_instance_count = instances.size();
		}
	}

	void GridRenderer::record(VkCommandBuffer cmd, VkExtent2D extent) const {
		if (_instance_count == 0 || extent.width == 0 || extent.height == 0) {
			return;
		}

		_pipeline.bind(cmd);

		VkViewport viewport{ };
		viewport.width = static_cast<float>(extent.width);
		viewport.height = static_cast<float>(extent.height);
		viewport.maxDepth = 1.0F;
		vkCmdSetViewport(cmd, 0, 1, &viewport);

		VkRect2D scissor{ };
		scissor.extent = extent;
		vkCmdSetScissor(cmd, 0, 1, &scissor);

		float projection[16];
		MakeOrtho(projection,
			static_cast<float>(extent.width),
			static_cast<float>(extent.height));
		vkCmdPushConstants(cmd, _pipeline_layout, VK_SHADER_STAGE_VERTEX_BIT,
			0, sizeof(projection), projection);

		VkBuffer vertex_buffers[] = { _quad_mesh.GetVertexBuffer(), _instance_buffer.GetBuffer() };
		VkDeviceSize offsets[] = { 0, 0 };
		vkCmdBindVertexBuffers(cmd, 0, 2, vertex_buffers, offsets);
		// TODO: Use the index type that QuadMesh actually stores,
		// if it can differ, instead of VK_INDEX_TYPE_UINT16
		vkCmdBindIndexBuffer(cmd, _quad_mesh.GetIndexBuffer(), 0, VK_INDEX_TYPE_UINT16);

		vkCmdDrawIndexed(cmd, _quad_mesh.GetIndexCount(),
			static_cast<uint32_t>(_instance_count), 0, 0, 0);
	}
} // namespace roulette
