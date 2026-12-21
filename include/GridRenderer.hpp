/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file GridRenderer.hpp
 * @brief GridRenderer class declaration
 */

#ifndef GRID_RENDERER_HPP
#define GRID_RENDERER_HPP

#include "AllocatedBuffer.hpp"    // AllocatedBuffer
#include "RouletteGridLayout.hpp" // RouletteGridLayout
#include "vk_mem_alloc.h"         // VmaAllocator

#include <vulkan/vulkan.h>        // Vulkan API's

#include <cstddef>                // std::size_t

namespace roulette {
	class Pipeline;
	class QuadMesh;

	/**
	 * @brief Draws the roulette grid as instanced quads
	 *
	 * Keeps a host-visible vertex buffer of per-cell instance data and records one
	 * instanced draw call that renders every cell in a RouletteGridLayout
	 * The Pipeline, QuadMesh, and pipeline layout are referenced rather than owned, so
	 * they must outlive this object
	 * Instance data is updated with UpdateInstances() and drawn with record()
	 */
	class GridRenderer {
	public:
		/**
		 * @brief Creates the renderer and allocates the instance buffer
		 * @param allocator VMA allocator used to create the instance buffer. Must outlive this object
		 * @param pipeline_layout Pipeline layout that declares the vertex-stage push
		 * constant for the projection matrix, owned by the caller
		 * @param pipeline Graphics pipeline used to draw the quads, owned elsewhere and must outlive this object
		 * @param quad_mesh Unit quad geometry drawn once per instance. Owned elsewhere and must outlive this object
		 * @param max_cells Maximum number of cell instances the buffer can hold
		 * @throw Any exception thrown by AllocatedBuffer when the buffer cannot be created
		 */
		GridRenderer(VmaAllocator allocator,
			VkPipelineLayout pipeline_layout,
			const Pipeline& pipeline,
			const QuadMesh& quad_mesh,
			std::size_t max_cells);

		/**
		 * @brief Copy constructor disabled
		 */
		GridRenderer(const GridRenderer&) = delete;

		/**
		 * @brief Copy assignment disabled
		 */
		GridRenderer& operator=(const GridRenderer&) = delete;

		/**
		 * @brief Copies the per-cell instance data from a layout into the instance buffer
		 * @param layout Layout whose cells are written to the buffer. Each cell is converted with ToInstance()
		 * @throw std::runtime_error if the layout contains more cells than max_cells
		 * @note The buffer is written on the CPU. Do not call this while a previous frame that reads
		 * the buffer is still in flight, unless the buffer is per frame or the frame has been waited on
		 */
		void UpdateInstances(const RouletteGridLayout& layout);

		/**
		 * @brief Records the commands that draw all grid cells into a command buffer
		 * @param cmd Command buffer in the recording state, inside an active render pass
		 * @param extent Size of the render target in pixels, used for the viewport, scissor, and projection
		 * @note Does nothing if no instances have been uploaded or if either extent dimension is zero
		 */
		void record(VkCommandBuffer cmd, VkExtent2D extent) const;

		/**
		 * @brief Returns the number of instances uploaded by the last UpdateInstances() call
		 * @return Number of cell instances that record() will draw
		 */
		[[nodiscard]] inline std::size_t GetInstanceCount() const noexcept {
			return _instance_count;
		}

	private:
		VkPipelineLayout _pipeline_layout; ///< Pipeline layout that holds the projection push constant, not owned
		const Pipeline& _pipeline;         ///< Graphics pipeline used to draw the cells, not owned
		const QuadMesh& _quad_mesh;        ///< Quad geometry drawn once per instance, not owned
		AllocatedBuffer _instance_buffer;  ///< Host-visible buffer holding one CellInstance per cell
		std::size_t _max_cells;            ///< Capacity of the instance buffer, in cells
		std::size_t _instance_count = 0;   ///< Number of instances uploaded by the last UpdateInstances() call
	};
} // namespace roulette

#endif // GRID_RENDERER_HPP
