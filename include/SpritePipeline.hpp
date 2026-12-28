/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file SpritePipeline.hpp
 * @brief Shared image rendering pipeline declaration
 */

#ifndef SPRITE_PIPELINE_HPP
#define SPRITE_PIPELINE_HPP

#include "TableCell.hpp"   // Rect
#include "pipeline.hpp"    // Pipeline
#include "texture.hpp"     // Texture

#include <vulkan/vulkan.h> // Vulkan API

#include <memory>          // std::unique_ptr

namespace roulette {
	/**
	 * @brief Shared Vulkan pipeline and descriptor resources for image sprites
	 *
	 * This object must outlive every Sprite created from it.
	 * Sprites return their texture descriptor sets to its pool before they are destroyed.
	 */
	class SpritePipeline {
	public:
		/**
		 * @brief Creates a shared image pipeline and its texture descriptor pool
		 * @param device Logical Vulkan device used for all created resources
		 * @param render_pass Render pass compatible with image rendering
		 * @param pipeline_cache Cache used to create the graphics pipeline
		 */
		SpritePipeline(VkDevice device, VkRenderPass render_pass, VkPipelineCache pipeline_cache);

		/** @brief Destroys the pipeline and its descriptor resources */
		~SpritePipeline();

		/** @brief Copy construction is disabled because this object owns Vulkan handles */
		SpritePipeline(const SpritePipeline&) = delete;

		/** @brief Copy assignment is disabled because this object owns Vulkan handles */
		SpritePipeline& operator=(const SpritePipeline&) = delete;

		/** @brief Move construction is disabled to keep sprite pipeline references stable */
		SpritePipeline(SpritePipeline&&) = delete;

		/** @brief Move assignment is disabled to keep sprite pipeline references stable */
		SpritePipeline& operator=(SpritePipeline&&) = delete;

		/**
		 * @brief Binds this pipeline for graphics work in a command buffer
		 * @param cmd Command buffer in the recording state
		 */
		void Bind(VkCommandBuffer cmd) const;

		/** @brief Returns pipeline layout */
		[[nodiscard]] VkPipelineLayout GetLayout() const noexcept {
			return _pipeline_layout;
		}

		/** @brief Returns descriptor pool */
		[[nodiscard]] VkDescriptorPool GetDescriptorPool() const noexcept {
			return _descriptor_pool;
		}

		/** @brief Returns descriptor set layout */
		[[nodiscard]] VkDescriptorSetLayout GetSetLayout() const noexcept {
			return _descriptor_set_layout;
		}

	private:
		/** @brief Releases Vulkan handles in dependency order */
		void Destroy() noexcept;

		/*
		 * Declared in dependency order, Destroy() releases owned members in reverse
		 */

	private:
		VkDevice _device;                                              ///< Logical device owning these resources
		VkDescriptorSetLayout _descriptor_set_layout = VK_NULL_HANDLE; ///< Shared sampler layout
		VkPipelineLayout _pipeline_layout = VK_NULL_HANDLE;            ///< Shared push-constant and descriptor layout
		VkDescriptorPool _descriptor_pool = VK_NULL_HANDLE;            ///< Pool for sprite texture sets
		std::unique_ptr<Pipeline> _pipeline;                           ///< Single pipeline shared by all sprites
	};
} // namespace roulette

#endif // SPRITE_PIPELINE_HPP
