/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file FontDescriptor.hpp
 * @brief FontDescriptor class declaration
 */

#ifndef FONT_DESCRIPTOR_HPP
#define FONT_DESCRIPTOR_HPP

#include <vulkan/vulkan.h> // Vulkan API

namespace roulette {
	/**
	 * @brief Owns the descriptor set layout and descriptor set for a font atlas
	 *
	 * The descriptor set provides the combined image sampler used to sample a
	 * font atlas.
	 * Multiple font renderers may share a FontDescriptor when they use the same
	 * atlas and sampler.
	 * Use separate descriptor sets for distinct atlas bindings.
	 * The descriptor pool used to allocate the descriptor set must outlive this
	 * object.
	 * The Vulkan device must also outlive this object.
	 */
	class FontDescriptor {
	public:
		/** @brief Default constructor is disabled */
		FontDescriptor() = delete;

		/**
		 * @brief Creates a font descriptor using the specified Vulkan device and pool
		 *
		 * Creates the descriptor set layout and allocates a descriptor set from @p descriptor_pool.
		 * The pool is borrowed, not owned, and must outlive this object.
		 *
		 * @param device          Vulkan device used to create the descriptor set layout
		 * @param descriptor_pool Pool from which to allocate the descriptor set
		 */
		FontDescriptor(VkDevice device, VkDescriptorPool descriptor_pool);

		/**
		 * @brief Destroys the descriptor set layout
		 *
		 * Does not destroy the descriptor pool or free descriptor sets allocated from it.
		 * Ensure those sets are no longer in use before destroying the pool or this object's layout.
		 */
		~FontDescriptor();

		/** @brief Copy construction is disabled */
		FontDescriptor(const FontDescriptor&) = delete;

		/** @brief Copy assignment is disabled */
		FontDescriptor& operator=(const FontDescriptor&) = delete;

		/** @brief Move construction is disabled */
		FontDescriptor(FontDescriptor&&) = delete;

		/** @brief Move assignment is disabled */
		FontDescriptor& operator=(FontDescriptor&&) = delete;

		/**
		 * @brief Updates the font descriptor set with an atlas image view and sampler
		 *
		 * Writes the atlas image and sampler to this object's descriptor set.
		 * The image view and sampler must remain valid while the descriptor set is
		 * used by submitted GPU work.
		 *
		 * @param atlas_sampler	Sampler used to sample the font atlas
		 * @param atlas_view	Image view for the font atlas
		 */
		void UpdateDescriptorSet(VkSampler atlas_sampler, VkImageView atlas_view);

		/** @brief Returns descriptor set layout handle */
		[[nodiscard]] VkDescriptorSetLayout GetLayout() const noexcept {
			return _descriptor_set_layout;
		}

		/** @brief Returns descriptor set handle */
		[[nodiscard]] VkDescriptorSet GetDescriptorSet() const noexcept {
			return _descriptor_set;
		}

		/*
		 * Declared in dependency order, destructed in reverse
		 */

	private:
		VkDevice _device;                                              ///< Borrowed device used to create and destroy the layout
		VkDescriptorSetLayout _descriptor_set_layout = VK_NULL_HANDLE; ///< Owned layout for the atlas sampler
		VkDescriptorSet _descriptor_set = VK_NULL_HANDLE;              ///< Set binding the SDF atlas
	};
} // namespace roulette

#endif // FONT_DESCRIPTOR_HPP
