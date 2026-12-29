/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file SpriteDescriptor.hpp
 * @brief SpriteDescriptor class declaration
 */

#ifndef SPRITE_DESCRIPTOR_HPP
#define SPRITE_DESCRIPTOR_HPP

#include <vulkan/vulkan.h> // Vulkan API

namespace roulette {
	/**
	 * @brief Provides a descriptor set layout and allocation/update operations
	 *        for sprite image descriptors
	 *
	 * This object owns its descriptor set layout, but does not own the descriptor
	 * pool or any descriptor sets allocated from it.
	 * The caller must keep the pool alive while allocating or using its descriptor sets
	 * and is responsible for freeing those sets, if required by the pool's configuration.
	 */
	class SpriteDescriptor {
	public:
		/** @brief Default constructor is disabled */
		SpriteDescriptor() = delete;

		/**
		 * @brief Creates the sprite descriptor set layout
		 *
		 * @param device Vulkan device used to create the descriptor set layout
		 * @param descriptor_pool Pool used to allocate descriptor sets.
		 *		  This object borrows the pool, it does not destroy it.
		 */
		SpriteDescriptor(VkDevice device, VkDescriptorPool descriptor_pool);

		/**
		 * @brief Destroys the descriptor set layout
		 *
		 * Does not destroy the descriptor pool or free descriptor sets allocated from it.
		 * Ensure those sets are no longer in use before destroying the pool or this object's layout.
		 */
		~SpriteDescriptor();

		/** @brief Copy construction is disabled */
		SpriteDescriptor(const SpriteDescriptor&) = delete;

		/** @brief Copy assignment is disabled */
		SpriteDescriptor& operator=(const SpriteDescriptor&) = delete;

		/** @brief Move construction is disabled */
		SpriteDescriptor(SpriteDescriptor&&) = delete;

		/** @brief Move assignment is disabled */
		SpriteDescriptor& operator=(SpriteDescriptor&&) = delete;

		/**
		 * @brief Allocates a descriptor set using this object's layout and pool
		 *
		 * The returned set is owned by the descriptor pool, not by this object.
		 * The caller can free it when appropriate, individual freeing requires the
		 * pool to have been created with VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT.
		 *
		 * @return The allocated descriptor set.
		 */
		[[nodiscard]] VkDescriptorSet AllocateDescriptorSet();

		/**
		 * @brief Writes a sprite image and sampler into a descriptor set
		 *
		 * @param set Descriptor set allocated from shared descriptor pool
		 * @param sampler Sampler used to sample the sprite image
		 * @param image_view Image view of the sprite image
		 */
		void UpdateDescriptorSet(VkDescriptorSet set, VkSampler sampler, VkImageView image_view);

		/** @brief Returns descriptor set layout handle */
		[[nodiscard]] VkDescriptorSetLayout GetLayout() const noexcept {
			return _descriptor_set_layout;
		}

		/** @brief Returns descriptor pool handle */
		[[nodiscard]] VkDescriptorPool GetDescriptorPool() const noexcept {
			return _descriptor_pool;
		}

		/*
		 * Declared in dependency order, destructed in reverse
		 */

	private:
		VkDevice _device;                  ///< Borrowed device used to create and destroy the layout
		VkDescriptorPool _descriptor_pool; ///< Borrowed pool used to allocate sets
		VkDescriptorSetLayout _descriptor_set_layout = VK_NULL_HANDLE;
	};
} // namespace roulette

#endif // SPRITE_DESCRIPTOR_HPP
