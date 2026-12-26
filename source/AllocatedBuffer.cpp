/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file AllocatedBuffer.cpp
 * @brief AllocatedBuffer class definition
 */

#include "pch.hpp"             // Precompiled header

#include "AllocatedBuffer.hpp" // Main header

#include "exception.hpp"       // vkException

#include <cstddef>             // std::size_t
#include <cstring>             // std::memcpy
#include <stdexcept>           // standard exceptions
#include <utility>             // std::exchange

namespace roulette {
	AllocatedBuffer::AllocatedBuffer(VmaAllocator allocator, VkDeviceSize size,
		VkBufferUsageFlags usage, bool host_visible, VmaAllocationCreateFlags flags) :
		_allocator(allocator),
		_size(size) {
		if (size <= 0) {
			throw std::invalid_argument("AllocatedBuffer::AllocatedBuffer size must be greater than zero");
		}

		VkBufferCreateInfo buffer_info{ };
		buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
		buffer_info.size = size;
		buffer_info.usage = usage;
		buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

		VmaAllocationCreateInfo alloc_create_info{ };
		alloc_create_info.usage = VMA_MEMORY_USAGE_AUTO;
		alloc_create_info.flags = flags;

		if (host_visible) {
			alloc_create_info.flags |=
				VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
		}

		VmaAllocationInfo alloc_info{ };
		const VkResult result = vmaCreateBuffer(
			_allocator, &buffer_info, &alloc_create_info, &_buffer, &_allocation, &alloc_info);
		if (result != VK_SUCCESS) {
			throw vkException("AllocatedBuffer::AllocatedBuffer failed to create buffer", result);
		}

		VkMemoryPropertyFlags props;
		vmaGetAllocationMemoryProperties(allocator, _allocation, &props);
		bool is_host_visible = (props & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0;
		if (is_host_visible != host_visible) {
			throw std::invalid_argument("AllocatedBuffer::AllocatedBuffer host visibility mismatch");
		}

		// Non-null only when VMA_ALLOCATION_CREATE_MAPPED_BIT was honoured
		_mapped = alloc_info.pMappedData;
	}

	AllocatedBuffer::~AllocatedBuffer() {
		Destroy();
	}

	AllocatedBuffer::AllocatedBuffer(AllocatedBuffer&& other) noexcept :
		_allocator(std::exchange(other._allocator, VK_NULL_HANDLE)),
		_buffer(std::exchange(other._buffer, VK_NULL_HANDLE)),
		_allocation(std::exchange(other._allocation, VK_NULL_HANDLE)),
		_size(std::exchange(other._size, 0)),
		_mapped(std::exchange(other._mapped, nullptr)) {
	}

	AllocatedBuffer& AllocatedBuffer::operator=(AllocatedBuffer&& other) noexcept {
		if (this != &other) {
			Destroy();
			_allocator = std::exchange(other._allocator, VK_NULL_HANDLE);
			_buffer = std::exchange(other._buffer, VK_NULL_HANDLE);
			_allocation = std::exchange(other._allocation, VK_NULL_HANDLE);
			_size = std::exchange(other._size, 0);
			_mapped = std::exchange(other._mapped, nullptr);
		}

		return *this;
	}

	void AllocatedBuffer::Write(const void* data, VkDeviceSize bytes, VkDeviceSize offset) {
		if (_mapped == nullptr) {
			throw std::logic_error("AllocatedBuffer::Write called on a buffer that is not mapped");
		}
		if (bytes == 0) {
			return;
		}
		if (data == nullptr) {
			throw std::invalid_argument("AllocatedBuffer::Write received a null data pointer");
		}
		// Written as subtractions to avoid overflow in offset + bytes.
		if (offset > _size || bytes > _size - offset) {
			throw std::out_of_range("AllocatedBuffer::Write range exceeds buffer size");
		}

		std::memcpy(static_cast<char*>(_mapped) + offset, data, static_cast<std::size_t>(bytes));

		// Flushing is a no-op for HOST_COHERENT memory, so it is always safe to call
		VkResult result = vmaFlushAllocation(_allocator, _allocation, offset, bytes);
		if (result != VK_SUCCESS) {
			throw vkException("AllocatedBuffer::Write failed to flush buffer allocation", result);
		}
	}

	void AllocatedBuffer::Destroy() noexcept {
		if (_allocator != VK_NULL_HANDLE && _buffer != VK_NULL_HANDLE) {
			vmaDestroyBuffer(_allocator, _buffer, _allocation);

			_buffer = VK_NULL_HANDLE;
			_allocation = VK_NULL_HANDLE;
			_mapped = nullptr;
		}
	}
} // namespace roulette
