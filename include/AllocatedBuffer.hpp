/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file AllocatedBuffer.hpp
 * @brief AllocatedBuffer class declaration
 */

#ifndef ALLOCATED_BUFFER_HPP
#define ALLOCATED_BUFFER_HPP

#include "vk_mem_alloc.h"  // VmaAllocator

#include <vulkan/vulkan.h> // Vulkan API

namespace roulette {
	/**
	 * @brief RAII wrapper around a VkBuffer and its VMA allocation.
	 *
	 * The VmaAllocator passed to the constructor must outlive every AllocatedBuffer
	 * created with it, because the destructor calls vmaDestroyBuffer().
	 *
	 * The class is non-copyable but movable.
	 * Moving transfers ownership and leaves the source in an empty state.
	 */
	class AllocatedBuffer {
	public:
		/** @brief Default constructor is disabled */
		AllocatedBuffer() = delete;

		/**
		 * @brief Creates a buffer and allocates its memory through VMA
		 *
		 * @param allocator		VMA allocator, must outlive this buffer
		 * @param size			Size of the buffer in bytes, must be greater than zero
		 * @param usage			Vulkan buffer usage flags
		 * @param host_visible	If true, the memory is mapped and writable from the CPU.
		 *						To choose, ask who writes the data and how often:
		 *						- Per-frame or frequently changing data (uniforms, push-like data, dynamic vertices, and your staging buffers) should be true.
		 *						- Static geometry or textures that are uploaded once should be false, with a staging copy, this is usually faster for the GPU.
		 * @param flags			Additional VMA allocation flags.
		 *						Host access flags are combined with these rather than replacing them.
		 *
		 * @throw std::invalid_argument if size is zero or if host_visible input is invalid
		 * @throw vkException if buffer creation fails
		 */
		AllocatedBuffer(VmaAllocator allocator, VkDeviceSize size, VkBufferUsageFlags usage,
			bool host_visible, VmaAllocationCreateFlags flags = 0);

		/** @brief Destroys the buffer and frees its allocation, unmaps the memory if mapped */
		~AllocatedBuffer();

		/** @brief Copy constructor is disabled */
		AllocatedBuffer(const AllocatedBuffer&) = delete;

		/** @brief Copy assignment is disabled */
		AllocatedBuffer& operator=(const AllocatedBuffer&) = delete;

		/**
		 * @brief Takes ownership of another buffer's resources
		 * @param other Source buffer, left empty afterwards
		 */
		AllocatedBuffer(AllocatedBuffer&& other) noexcept;

		/**
		 * @brief Releases the current resources and takes ownership of another buffer's
		 * @param other Source buffer, left empty afterwards
		 * @return Reference to this buffer
		 */
		AllocatedBuffer& operator=(AllocatedBuffer&& other) noexcept;

		/**
		 * @brief Copies CPU data into a mapped buffer and flushes the written range
		 *
		 * @param data   Source data, must not be null when bytes is non-zero
		 * @param bytes  Number of bytes to copy
		 * @param offset Byte offset into the buffer where the copy starts
		 *
		 * @throw std::logic_error if the buffer is not mapped
		 * @throw std::invalid_argument if data is null while bytes is non-zero
		 * @throw std::out_of_range if the range exceeds the buffer size
		 */
		void Write(const void* data, VkDeviceSize bytes, VkDeviceSize offset = 0);

		/**
		 * @brief Returns the underlying Vulkan buffer handle
		 * @return VkBuffer handle, or VK_NULL_HANDLE if the buffer has been moved from
		 */
		[[nodiscard]] VkBuffer GetBuffer() const noexcept {
			return _buffer;
		}

		/**
		 * @brief Returns the VMA allocation handle
		 * @return VmaAllocation handle
		 */
		[[nodiscard]] VmaAllocation GetVmaAllocation() const noexcept {
			return _allocation;
		}

		/**
		 * @brief Returns the buffer size
		 * @return Size in bytes
		 */
		[[nodiscard]] VkDeviceSize GetSize() const noexcept {
			return _size;
		}

		/**
		 * @brief Returns whether the buffer memory is currently mapped to CPU address space
		 * @return True if a mapped pointer is available
		 */
		[[nodiscard]] bool IsMapped() const noexcept {
			return _mapped != nullptr;
		}

	private:
		/**
		 * @brief Destroys the buffer and allocation if they are valid, then resets the handles
		 */
		void Destroy() noexcept;

		VmaAllocator _allocator{ VK_NULL_HANDLE };   ///< Non-owning, must outlive this buffer
		VkBuffer _buffer{ VK_NULL_HANDLE };          ///< Vulkan buffer handle
		VmaAllocation _allocation{ VK_NULL_HANDLE }; ///< VMA allocation handle
		VkDeviceSize _size{ 0 };                     ///< Buffer size in bytes
		void* _mapped{ nullptr };                    ///< Mapped pointer, or nullptr if not mapped
	};
} // namespace roulette

#endif // ALLOCATED_BUFFER_HPP
