/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file TableRenderer.cpp
 * @brief TableRenderer class definition
 */

#include "pch.hpp"           // Precompiled header

#include "TableRenderer.hpp" // Main header

#include "QuadMesh.hpp"      // QuadMesh
#include "pipeline.hpp"      // Pipeline

#include <cstddef>           // std::size_t
#include <cstring>           // std::memset
#include <stdexcept>         // std::runtime_error
#include <vector>            // std::vector

namespace roulette {
	/**
	 * @brief Builds a 2D orthographic projection matrix for pixel coordinates
	 *
	 * The matrix maps the top-left pixel coordinate (0, 0) to Vulkan clip-space
	 * (-1, -1), and the bottom-right coordinate (width, height) to (1, 1).
	 * This matches the column-major mat4 consumed by the table vertex shader.
	 *
	 * @details The flat array stores a 4x4 matrix in column-major order, so the
	 * element at row 'row' and column 'column' is at index
	 * 'column * 4 + row'. The resulting matrix is:
	 * @code
	 * [ 2/width 0        0 -1 ]
	 * [ 0 		 2/height 0 -1 ]
	 * [ 0       0        1  0 ]
	 * [ 0       0        0  1 ]
	 * @endcode
	 *
	 * All elements not assigned below remain zero. Those zeroes mean there is
	 * no rotation, shear, x/y mixing, or perspective; z is unchanged and w
	 * remains 1.
	 *
	 * @param out Array of 16 floats that receives the matrix
	 * @param width Render-target width in pixels
	 * @param height Render-target height in pixels
	 * @pre @p out points to at least 16 floats, and @p width and @p height are positive
	 */
	static void MakeOrtho(float out[16], float width, float height) {
		std::memset(out, 0, 16 * sizeof(float)); // Start with every matrix element set to zero
		out[0] = 2.0F / width;                   // Index 0 is M(0, 0): scale x; out[12] shifts it into [-1, 1]
		out[5] = 2.0F / height;                  // Index 5 is M(1, 1): scale y; out[13] shifts it into [-1, 1]
		out[10] = 1.0F;                          // Index 10 is M(2, 2): keep z unchanged
		out[12] = -1.0F;                         // Index 12 is M(0, 3): shift x = 0 to clip-space x = -1
		out[13] = -1.0F;                         // Index 13 is M(1, 3): shift y = 0 to clip-space y = -1
		out[15] = 1.0F;                          // Index 15 is M(3, 3): keep homogeneous w equal to 1
	}

	TableRenderer::TableRenderer(VmaAllocator allocator,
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

	void TableRenderer::UpdateInstances(const TableLayout& layout) {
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
			_instance_buffer.Write(instances.data(), instances.size() * sizeof(CellInstance));
			_instance_count = instances.size();
		}
	}

	void TableRenderer::Record(VkCommandBuffer cmd, VkExtent2D extent) const {
		if (_instance_count == 0 || extent.width == 0 || extent.height == 0) {
			return;
		}

		_pipeline.Bind(cmd);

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

		vkCmdDraw(cmd, 4, static_cast<uint32_t>(_instance_count), 0, 0);
	}
} // namespace roulette
