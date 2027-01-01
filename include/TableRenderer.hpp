/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file TableRenderer.hpp
 * @brief TableRenderer class declaration
 */

#ifndef TABLE_RENDERER_HPP
#define TABLE_RENDERER_HPP

#include "AllocatedBuffer.hpp" // AllocatedBuffer
#include "QuadMesh.hpp"        // QuadMesh
#include "TableLayout.hpp"     // TableLayout
#include "TablePipeline.hpp"   // TablePipeline
#include "VulkanContext.hpp"   // VulkanContext

#include <vulkan/vulkan.h>     // Vulkan API

#include <cstddef>             // std::size_t

namespace roulette {
	/**
	 * @brief Draws the roulette table as instanced quads
	 *
	 * Keeps a host-visible vertex buffer of per-cell instance data and records one
	 * instanced draw call that renders every cell in a TableLayout.
	 * The Pipeline, QuadMesh, and pipeline layout are referenced rather than owned,
	 * so they must outlive this object.
	 * Instance data is updated with UpdateInstances() and drawn with record().
	 */
	class TableRenderer {
	public:
		/** @brief Default constructor is disabled */
		TableRenderer() = delete;

		/**
		 * @brief Creates the renderer and allocates the instance buffer
		 * @param allocator VMA allocator used to create the instance buffer. Must outlive this object
		 * @param pipeline_layout Pipeline layout that declares the vertex-stage push
		 * constant for the projection matrix, owned by the caller
		 * @param pipeline Graphics pipeline used to draw the quads. Owned elsewhere and must outlive this object
		 * @param quad_mesh Unit quad geometry drawn once per instance. Owned elsewhere and must outlive this object
		 * @param max_cells Maximum number of cell instances the buffer can hold
		 * @throw Any exception thrown by AllocatedBuffer when the buffer cannot be created
		 */
		TableRenderer(VulkanContext& context, const TablePipeline& pipeline,
			const QuadMesh& quad_mesh, std::size_t max_cells);

		~TableRenderer() = default;

		/** @brief Copy constructor is disabled */
		TableRenderer(const TableRenderer&) = delete;

		/** @brief Copy assignment is disabled */
		TableRenderer& operator=(const TableRenderer&) = delete;

		/** @brief Move constructor is disabled */
		TableRenderer(TableRenderer&&) = delete;

		/** @brief Move assignment is disabled */
		TableRenderer& operator=(TableRenderer&&) = delete;

		/**
		 * @brief Copies the per-cell instance data from a layout into the instance buffer
		 * @param layout Layout whose cells are written to the buffer. Each cell is converted with ToInstance()
		 * @throw std::runtime_error if the layout contains more cells than max_cells
		 * @note The buffer is written on the CPU. Do not call this while a previous frame that reads
		 * the buffer is still in flight, unless the buffer is per frame or the frame has been waited on
		 */
		void UpdateInstances(const TableLayout& layout);

		/**
		 * @brief Records the commands that draw all table cells into a command buffer
		 * @param cmd Command buffer in the recording state, inside an active render pass
		 * @param extent Size of the render target in pixels, used for the viewport, scissor, and projection
		 * @note Does nothing if no instances have been uploaded or if either extent dimension is zero
		 */
		void Record(VkCommandBuffer cmd, VkExtent2D extent) const;

		/**
		 * @brief Returns the number of instances uploaded by the last UpdateInstances() call
		 * @return Number of cell instances that record() will draw
		 */
		[[nodiscard]] std::size_t GetInstanceCount() const noexcept {
			return _instance_count;
		}

	private:
		VulkanContext& _context;          ///< Borrowed context, not owned by TableRenderer
		const TablePipeline& _pipeline;   ///< Graphics pipeline used to draw the cells, not owned
		const QuadMesh& _cell_mesh;       ///< Quad geometry drawn once per instance, not owned
		std::size_t _max_cells;           ///< Capacity of the instance buffer, in cells
		AllocatedBuffer _instance_buffer; ///< Host-visible buffer holding one CellInstance per cell
		std::size_t _instance_count = 0;  ///< Number of instances uploaded by the last UpdateInstances() call
	};
} // namespace roulette

#endif // TABLE_RENDERER_HPP
