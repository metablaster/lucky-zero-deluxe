/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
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
#include "vk_mem_alloc.h"      // VmaAllocator

#include <vulkan/vulkan.h>     // Vulkan API's

#include <cstdint>             // uint32_t

namespace roulette {
	// Per-vertex data for the unit quad. Instance data (position, size, color, flags)
	// comes from a separate per-instance buffer, see CellInstance.
	struct QuadVertex {
		float position[2]; // corner in unit space, 0..1
		float uv[2];       // texture coordinate, 0..1
	};

	// Shared, immutable unit quad. Create one instance and pass it to every renderer
	// that draws instanced quads.
	class QuadMesh {
	public:
		explicit QuadMesh(VmaAllocator allocator);

		/**
		 * @brief Copy constructor disabled
		 */
		QuadMesh(const QuadMesh&) = delete;

		/**
		 * @brief Copy assignment disabled
		 */
		QuadMesh& operator=(const QuadMesh&) = delete;

		[[nodiscard]] inline VkBuffer GetVertexBuffer() const noexcept {
			return _vertex_buffer.GetBuffer();
		}

		[[nodiscard]] inline VkBuffer GetIndexBuffer() const noexcept {
			return _index_buffer.GetBuffer();
		}

		[[nodiscard]] inline uint32_t GetIndexCount() const noexcept {
			return _index_count;
		}

	private:
		AllocatedBuffer _vertex_buffer;
		AllocatedBuffer _index_buffer;
		uint32_t _index_count = 0;
	};
} // namespace roulette

#endif // QUAD_MESH_HPP
