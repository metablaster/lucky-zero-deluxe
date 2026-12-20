/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file QuadMesh.cpp
 * @brief QuadMesh class definition
 */

#include "pch.hpp"      // Precompiled header

#include "QuadMesh.hpp" // Main header

namespace roulette {
	constexpr QuadVertex kVertices[4] = {
		{ { 0.0F, 0.0F }, { 0.0F, 0.0F } }, // top-left
		{ { 1.0F, 0.0F }, { 1.0F, 0.0F } }, // top-right
		{ { 1.0F, 1.0F }, { 1.0F, 1.0F } }, // bottom-right
		{ { 0.0F, 1.0F }, { 0.0F, 1.0F } }, // bottom-left
	};

	constexpr uint16_t kIndices[6] = {
		0,
		1,
		2,
		2,
		3,
		0,
	};

	QuadMesh::QuadMesh(VmaAllocator allocator) :
		_vertex_buffer(allocator,
			sizeof(kVertices),
			VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
			VMA_MEMORY_USAGE_CPU_TO_GPU,
			VMA_ALLOCATION_CREATE_MAPPED_BIT),
		_index_buffer(allocator,
			sizeof(kIndices),
			VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
			VMA_MEMORY_USAGE_CPU_TO_GPU,
			VMA_ALLOCATION_CREATE_MAPPED_BIT),
		_index_count(static_cast<uint32_t>(sizeof(kIndices) / sizeof(kIndices[0]))) {
		_vertex_buffer.write(kVertices, sizeof(kVertices));
		_index_buffer.write(kIndices, sizeof(kIndices));
	}
} // namespace roulette
