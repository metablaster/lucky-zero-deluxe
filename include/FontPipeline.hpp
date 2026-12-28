/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file FontPipeline.hpp
 * @brief FontPipeline class declaration
 */

#ifndef FONT_PIPELINE_HPP
#define FONT_PIPELINE_HPP

#include "VulkanContext.hpp" // VulkanContext

#include <vulkan/vulkan.h>   // Vulkan API

#include <memory>            // std::unique_ptr

namespace roulette {
	class Pipeline;

	/** @brief One position, atlas coordinate, and color used to draw a glyph */
	struct TextVertex {
		float position[2]; ///< Vertex position in framebuffer pixels
		float uv[2];       ///< SDF atlas texture coordinate
		float color[4];    ///< Vertex RGBA color
	};

	class FontPipeline {
	public:
		/**
		 * @brief Creates a shared image pipeline and its texture descriptor pool
		 * @param device Logical Vulkan device used for all created resources
		 * @param render_pass Render pass compatible with image rendering
		 * @param atlas_view Sampled view of the SDF atlas
		 * @param atlas_sampler Linear sampler for the SDF atlas
		 * @throw std::invalid_argument if null vulkan handle is passed to constructor
		 * @throw vkException if pipeline construction fails
		 */
		FontPipeline(VulkanContext& context, VkRenderPass render_pass, VkImageView atlas_view, VkSampler atlas_sampler);

		/** @brief Destroys the pipeline and its descriptor resources */
		~FontPipeline();

		/** @brief Copy construction is disabled because this object owns Vulkan handles */
		FontPipeline(const FontPipeline&) = delete;

		/** @brief Copy assignment is disabled because this object owns Vulkan handles */
		FontPipeline& operator=(const FontPipeline&) = delete;

		/** @brief Move construction is disabled */
		FontPipeline(FontPipeline&&) = delete;

		/** @brief Move assignment is disabled */
		FontPipeline& operator=(FontPipeline&&) = delete;

		/**
		 * @brief Binds this pipeline for graphics work in a command buffer
		 * @param cmd Command buffer in the recording state
		 */
		void Bind(VkCommandBuffer cmd) const;

		/** @brief Returns pipeline layout */
		[[nodiscard]] VkPipelineLayout GetLayout() const noexcept {
			return _pipeline_layout;
		}

		/** @brief Returns descriptor set */
		[[nodiscard]] VkDescriptorSet GetDescriptorSet() const noexcept {
			return _descriptor_set;
		}

	private:
		/** @brief Releases owned Vulkan handles in dependency order */
		void Destroy() noexcept;

		/*
		 * Declared in dependency order, Destroy() releases owned members in reverse
		 */

	private:
		VulkanContext& _context;
		VkDescriptorSetLayout _descriptor_set_layout = VK_NULL_HANDLE; ///< Layout for the atlas sampler
		VkDescriptorPool _descriptor_pool = VK_NULL_HANDLE;            ///< Pool that owns _descriptor_set
		VkDescriptorSet _descriptor_set = VK_NULL_HANDLE;              ///< Set binding the SDF atlas
		VkPipelineLayout _pipeline_layout = VK_NULL_HANDLE;            ///< Layout for atlas sampling and projection
		std::unique_ptr<Pipeline> _pipeline;                           ///< Graphics pipeline used for glyphs
	};
} // namespace roulette

#endif // FONT_PIPELINE_HPP
