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

#include "SpriteDescriptor.hpp" // SpriteDescriptor
#include "VulkanContext.hpp"    // VulkanContext
#include "pipeline.hpp"         // Pipeline

#include <vulkan/vulkan.h>      // Vulkan API

#include <memory>               // std::unique_ptr

namespace roulette {
	/**
	 * @brief Shared Vulkan pipeline and descriptor resources for image sprites
	 *
	 * This object must outlive every Sprite created from it.
	 * Sprites return their texture descriptor sets to its pool before they are destroyed.
	 */
	class SpritePipeline {
	public:
		/** @brief Default constructor is disabled */
		SpritePipeline() = delete;

		/**
		 * @brief Creates a shared image pipeline and its texture descriptor pool
		 * @param context
		 * @param render_pass Render pass compatible with image rendering
		 * @param descriptor Sprite descriptor
		 */
		SpritePipeline(VulkanContext& context, VkRenderPass render_pass, const SpriteDescriptor& descriptor);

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

	private:
		/** @brief Releases owned resources in reverse dependency order, safe to call more than once */
		void Destroy() noexcept;

		/*
		 * Declared in dependency order, Destroy() releases owned members in reverse
		 */

	private:
		VulkanContext& _context;                            ///< Vulkan context used to create pipeline and descriptor resources
		VkPipelineLayout _pipeline_layout = VK_NULL_HANDLE; ///< Shared push-constant and descriptor layout
		std::unique_ptr<Pipeline> _pipeline;                ///< Single pipeline shared by all sprites
	};
} // namespace roulette

#endif // SPRITE_PIPELINE_HPP
