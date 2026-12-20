/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file GridRenderer.hpp
 * @brief GridRenderer class declaration
 */

#ifndef GRID_RENDER_HPP
#define GRID_RENDER_HPP

#include "AllocatedBuffer.hpp"    // AllocatedBuffer
#include "RouletteGridLayout.hpp" // RouletteGridLayout
#include "vk_mem_alloc.h"         // VmaAllocator

#include <vulkan/vulkan.h>        // Vulkan API's

#include <cstddef>                // std::size_t

namespace roulette {
	class Pipeline;
	class QuadMesh;

	class GridRenderer {
	public:
		// pipeline and quadMesh are shared resources owned elsewhere and must outlive this renderer.
		GridRenderer(VmaAllocator allocator,
			VkPipelineLayout pipeline_layout,
			const Pipeline& pipeline,
			const QuadMesh& quad_mesh,
			size_t max_cells);

		void UpdateInstances(const RouletteGridLayout& layout);

		void record(VkCommandBuffer cmd, VkExtent2D extent) const;

		size_t GetInstanceCount() const {
			return _instance_count;
		}

	private:
		VkPipelineLayout _pipeline_layout;
		const Pipeline& _pipeline;
		const QuadMesh& _quad_mesh;
		AllocatedBuffer _instance_buffer;
		size_t _max_cells_;
		size_t _instance_count = 0;
	};
} // namespace roulette

#endif // GRID_RENDER_HPP
