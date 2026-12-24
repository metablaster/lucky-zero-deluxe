/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file ImagePipeline.hpp
 * @brief Shared image rendering pipeline declaration
 */

#ifndef IMAGE_PIPELINE_HPP
#define IMAGE_PIPELINE_HPP

#include "TableCell.hpp"   // Rect
#include "pipeline.hpp"    // Pipeline
#include "texture.hpp"     // Texture

#include <vulkan/vulkan.h> // Vulkan API

#include <memory>          // std::unique_ptr

namespace roulette {
	/**
	 * @brief Shared Vulkan pipeline and descriptor resources for image sprites
	 *
	 * This object must outlive every ImageSprite created from it. Sprites return
	 * their texture descriptor sets to its pool before they are destroyed.
	 */
	class ImagePipeline {
	public:
		/**
		 * @brief Creates a shared image pipeline and its texture descriptor pool
		 * @param device Logical Vulkan device used for all created resources
		 * @param render_pass Render pass compatible with image rendering
		 * @param pipeline_cache Cache used to create the graphics pipeline
		 */
		ImagePipeline(VkDevice device, VkRenderPass render_pass, VkPipelineCache pipeline_cache);

		/** @brief Destroys the pipeline and its descriptor resources */
		~ImagePipeline();

		/** @brief Copy construction is disabled because this object owns Vulkan handles */
		ImagePipeline(const ImagePipeline&) = delete;

		/** @brief Copy assignment is disabled because this object owns Vulkan handles */
		ImagePipeline& operator=(const ImagePipeline&) = delete;

		/** @brief Move construction is disabled to keep sprite pipeline references stable */
		ImagePipeline(ImagePipeline&&) = delete;

		/** @brief Move assignment is disabled to keep sprite pipeline references stable */
		ImagePipeline& operator=(ImagePipeline&&) = delete;

		/**
		 * @brief Records one sprite using this shared pipeline
		 * @param cmd Command buffer currently recording the render pass
		 * @param extent Framebuffer dimensions in pixels
		 * @param texture_set Descriptor set containing the sprite texture
		 * @param bounds Sprite bounds in framebuffer pixels
		 * @param rotation_radians Clockwise screen rotation in radians
		 */
		void Record(VkCommandBuffer cmd, VkExtent2D extent,
			VkDescriptorSet texture_set, const Rect& bounds,
			float rotation_radians) const;

		/** @brief Allocates and updates a descriptor set for a texture */
		[[nodiscard]] VkDescriptorSet CreateTextureSet(const Texture& texture);

		/** @brief Frees a texture descriptor set before its texture is destroyed */
		[[nodiscard]] VkResult FreeTextureSet(VkDescriptorSet texture_set) noexcept;

	private:
		/** @brief Releases Vulkan handles in dependency order */
		void destroy() noexcept;

		VkDevice _device;                                   ///< Logical device owning these resources
		VkDescriptorSetLayout _set_layout = VK_NULL_HANDLE; ///< Shared sampler layout
		VkDescriptorPool _descriptor_pool = VK_NULL_HANDLE; ///< Pool for sprite texture sets
		VkPipelineLayout _pipeline_layout = VK_NULL_HANDLE; ///< Shared push-constant and descriptor layout
		std::unique_ptr<Pipeline> _pipeline;                ///< Single pipeline shared by all sprites
	};
} // namespace roulette

#endif // IMAGE_PIPELINE_HPP
