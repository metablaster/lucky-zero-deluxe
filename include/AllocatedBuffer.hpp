/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file AllocatedBuffer.hpp
 * @brief AllocatedBuffer class declaration
 */

#ifndef ALLOCATED_BUFFER_HPP
#define ALLOCATED_BUFFER_HPP

#include "vk_mem_alloc.h" // VmaAllocator

#include <vulkan/vulkan.h>

#include <cstddef> // size_t

namespace roulette {
	class AllocatedBuffer {
	public:
		AllocatedBuffer() = default;
		AllocatedBuffer(VmaAllocator allocator, VkDeviceSize size,
			VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage,
			VmaAllocationCreateFlags flags = 0);
		~AllocatedBuffer();

		AllocatedBuffer(const AllocatedBuffer&) = delete;
		AllocatedBuffer& operator=(const AllocatedBuffer&) = delete;

		AllocatedBuffer(AllocatedBuffer&& other) noexcept;
		AllocatedBuffer& operator=(AllocatedBuffer&& other) noexcept;

		VkBuffer GetBuffer() const {
			return _buffer;
		}

		VkDeviceSize GetSize() const {
			return _size;
		}

		void* GetMapped() const {
			return _mapped;
		}

		// Copies data into a host-visible buffer. Requires the buffer to be mapped.
		void write(const void* data, size_t bytes, size_t offset = 0) const;

	private:
		void destroy();

		VmaAllocator _allocator = VK_NULL_HANDLE;
		VkBuffer _buffer = VK_NULL_HANDLE;
		VmaAllocation _allocation = VK_NULL_HANDLE;
		VkDeviceSize _size = 0;
		void* _mapped = nullptr;
	};
} // namespace roulette

#endif // ALLOCATED_BUFFER_HPP
