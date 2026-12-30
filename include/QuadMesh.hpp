/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file QuadMesh.hpp
 * @brief QuadMesh class declaration
 */

#ifndef QUAD_MESH_HPP
#define QUAD_MESH_HPP

#include "AllocatedBuffer.hpp" // AllocatedBuffer

#include <vk_mem_alloc.h>      // VmaAllocator
#include <vulkan/vulkan.h>     // Vulkan API

#include <cstdint>             // std::uint32_t

namespace roulette {
	/**
	 * @brief Vertex data for one corner of the unit quad
	 *
	 * Per-instance position, size, color, and flags are supplied separately by
	 * the instance buffer (see CellInstance).
	 */
	struct QuadVertex {
		float position[2]; ///< Corner position in unit space, in the range [0, 1]
		float uv[2];       ///< Texture coordinate, in the range [0, 1]
	};

	/**
	 * @class QuadMesh
	 * @brief Owns the immutable vertex and index buffers for a unit quad
	 *
	 * The mesh is intended to be shared by renderers that draw instanced quads.
	 * Its buffers are owned by this object; returned handles are non-owning.
	 * The VMA allocator passed to the constructor must outlive the mesh.
	 */
	class QuadMesh {
	public:
		/** @brief Default constructor is disabled */
		QuadMesh() = delete;

		/**
		 * @brief Creates and uploads the unit quad geometry
		 * @param allocator VMA allocator used for both buffers; must outlive this object
		 * @throw vkException if Vulkan buffer allocation fails
		 */
		explicit QuadMesh(VmaAllocator allocator);

		/** @brief Copy constructor is disabled */
		QuadMesh(const QuadMesh&) = delete;

		/** @brief Copy assignment is disabled */
		QuadMesh& operator=(const QuadMesh&) = delete;

		/** @brief Move constructor is disabled */
		QuadMesh(QuadMesh&&) = delete;

		/** @brief Move assignment is disabled */
		QuadMesh& operator=(QuadMesh&&) = delete;

		/**
		 * @brief Gets the unit quad vertex buffer
		 * @return Non-owning vertex buffer handle
		 */
		[[nodiscard]] VkBuffer GetVertexBuffer() const noexcept {
			return _vertex_buffer.GetBuffer();
		}

		/**
		 * @brief Gets the unit quad index buffer
		 * @return Non-owning index buffer handle
		 */
		[[nodiscard]] VkBuffer GetIndexBuffer() const noexcept {
			return _index_buffer.GetBuffer();
		}

		/**
		 * @brief Gets the number of indices in the index buffer
		 * @return Index count; indices are stored as 16-bit unsigned integers
		 */
		[[nodiscard]] std::uint32_t GetIndexCount() const noexcept {
			return _index_count;
		}

	private:
		AllocatedBuffer _vertex_buffer; ///< Immutable unit quad vertices
		AllocatedBuffer _index_buffer;  ///< 16-bit indices forming the quad triangles
		std::uint32_t _index_count = 0; ///< Number of indices in _index_buffer
	};
} // namespace roulette

#endif // QUAD_MESH_HPP
