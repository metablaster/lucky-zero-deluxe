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

#include "FontDescriptor.hpp" // FontDescriptor
#include "VulkanContext.hpp"  // VulkanContext
#include "pipeline.hpp"       // Pipeline

#include <vulkan/vulkan.h>    // Vulkan API

#include <memory>             // std::unique_ptr

namespace roulette {
	/** @brief One position, atlas coordinate, and color used to draw a glyph */
	struct TextVertex {
		float position[2]; ///< Vertex position in framebuffer pixels
		float uv[2];       ///< SDF atlas texture coordinate
		float color[4];    ///< Vertex RGBA color
	};

	/** @brief Graphics pipeline for rendering text glyphs */
	class FontPipeline {
	public:
		/** @brief Default constructor is disabled */
		FontPipeline() = delete;

		/**
		 * @brief Creates a shared image pipeline and its texture descriptor pool
		 * @param context
		 * @param render_pass Render pass compatible with image rendering
		 * @param descriptor Font descriptor
		 * @throw std::invalid_argument if null vulkan handle is passed to constructor
		 * @throw vkException if pipeline construction fails
		 */
		FontPipeline(VulkanContext& context, VkRenderPass render_pass, const FontDescriptor& descriptor);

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

		/** @brief Returns pipeline layout handle */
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
		VkPipelineLayout _pipeline_layout = VK_NULL_HANDLE; ///< Layout for atlas sampling and projection
		std::unique_ptr<Pipeline> _pipeline;                ///< Graphics pipeline used for glyphs
	};
} // namespace roulette

#endif // FONT_PIPELINE_HPP
