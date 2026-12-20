/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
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

namespace roulette {
	AllocatedBuffer::AllocatedBuffer(VmaAllocator allocator, VkDeviceSize size,
		VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage,
		VmaAllocationCreateFlags flags) :
		_allocator(allocator),
		_size(size) {
		VkBufferCreateInfo bufferInfo{ };
		bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
		bufferInfo.size = size;
		bufferInfo.usage = usage;
		bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

		VmaAllocationCreateInfo allocInfo{ };
		allocInfo.usage = memoryUsage;
		allocInfo.flags = flags;

		VmaAllocationInfo info{ };
		const VkResult result = vmaCreateBuffer(
			_allocator, &bufferInfo, &allocInfo, &_buffer, &_allocation, &info);
		if (result != VK_SUCCESS) {
			throw vkException("failed to create buffer", result);
		}

		// non-null only if VMA_ALLOCATION_CREATE_MAPPED_BIT was set
		_mapped = info.pMappedData;
	}

	AllocatedBuffer::~AllocatedBuffer() {
		destroy();
	}

	AllocatedBuffer::AllocatedBuffer(AllocatedBuffer&& other) noexcept :
		_allocator(std::exchange(other._allocator, VK_NULL_HANDLE)),
		_buffer(std::exchange(other._buffer, VK_NULL_HANDLE)),
		_allocation(std::exchange(other._allocation, VK_NULL_HANDLE)),
		_size(std::exchange(other._size, 0)),
		_mapped(std::exchange(other._mapped, nullptr)) { }

	AllocatedBuffer& AllocatedBuffer::operator=(AllocatedBuffer&& other) noexcept {
		if (this != &other) {
			destroy();
			_allocator = std::exchange(other._allocator, VK_NULL_HANDLE);
			_buffer = std::exchange(other._buffer, VK_NULL_HANDLE);
			_allocation = std::exchange(other._allocation, VK_NULL_HANDLE);
			_size = std::exchange(other._size, 0);
			_mapped = std::exchange(other._mapped, nullptr);
		}

		return *this;
	}

	void AllocatedBuffer::write(const void* data, size_t bytes, size_t offset) const {
		if (!_mapped) {
			throw std::runtime_error("AllocatedBuffer::write called on unmapped buffer");
		}

		if (offset + bytes > _size) {
			throw std::out_of_range("AllocatedBuffer::write exceeds buffer size");
		}

		std::memcpy(static_cast<char*>(_mapped) + offset, data, bytes);
	}

	void AllocatedBuffer::destroy() {
		if (_buffer != VK_NULL_HANDLE) {
			vmaDestroyBuffer(_allocator, _buffer, _allocation);

			_buffer = VK_NULL_HANDLE;
			_allocation = VK_NULL_HANDLE;
			_mapped = nullptr;
		}
	}
} // namespace roulette
