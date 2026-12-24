/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file FontRenderer.hpp
 * @brief FontRenderer class declaration
 */

#ifndef FONT_RENDERER_HPP
#define FONT_RENDERER_HPP

#include "AllocatedBuffer.hpp" // AllocatedBuffer
#include "vk_mem_alloc.h"      // VmaAllocation

#include <vulkan/vulkan.h>     // Vulkan API

#include <array>               // std::array
#include <cstddef>             // std::size_t
#include <cstdint>             // std::uint32_t
#include <memory>              // std::unique_ptr
#include <optional>            // std::optional
#include <string>              // std::string
#include <string_view>         // std::string_view
#include <vector>              // std::vector

namespace roulette {
	class Pipeline;
	class VulkanContext;
	struct Rect;

	/**
	 * @brief Loads an SDF font atlas and draws arbitrary printable ASCII text
	 *
	 * The atlas contains printable ASCII (U+0020 through U+007E), allowing
	 * labels such as roulette numbers and side bets. Cell labels are rendered
	 * before the chip image so its alpha naturally composites over the text.
	 * The Vulkan context must outlive this renderer.
	 */
	class FontRenderer {
	public:
		/**
		 * @brief Loads the font, creates its SDF atlas, and builds the text pipeline
		 * @param context Vulkan context used for allocation, upload, and rendering
		 * @param render_pass Render pass used by the text pipeline
		 * @param pipeline_cache Shared Vulkan pipeline cache
		 * @param font_path Path to the TrueType font file
		 * @throw std::runtime_error or vkException if loading or Vulkan setup fails
		 */
		FontRenderer(VulkanContext& context, VkRenderPass render_pass,
			VkPipelineCache pipeline_cache, const std::string& font_path);

		/** @brief Releases the pipeline, atlas, descriptors, and vertex buffer */
		~FontRenderer();

		/** @brief Copy construction is disabled */
		FontRenderer(const FontRenderer&) = delete;

		/** @brief Copy assignment is disabled */
		FontRenderer& operator=(const FontRenderer&) = delete;

		/** @brief Clears text geometry accumulated for the next frame */
		void BeginFrame();

		/**
		 * @brief Adds centered single-line text within a pixel-space rectangle
		 * @param text Printable ASCII text to draw
		 * @param bounds Rectangle in framebuffer pixels
		 * @param target_height Desired line height in framebuffer pixels; text is
		 *                      scaled down if it does not fit the rectangle
		 * @param color RGBA text color
		 * @throw std::runtime_error if target_height is invalid or text contains
		 *        a character outside the atlas
		 */
		void AddText(std::string_view text, const Rect& bounds, float target_height,
			const std::array<float, 4>& color = { 1.0F, 1.0F, 1.0F, 1.0F });

		/**
		 * @brief Uploads accumulated vertices and records the text draw
		 * @param cmd Command buffer inside the active render pass
		 * @param extent Framebuffer extent in pixels
		 * @throw vkException or std::runtime_error if the vertex buffer cannot grow
		 */
		void Record(VkCommandBuffer cmd, VkExtent2D extent);

	private:
		/** @brief Owns the font bytes and stb_truetype state used for metrics */
		struct FontData;

		/** @brief SDF atlas coordinates and layout metrics for one ASCII glyph */
		struct Glyph {
			float advance = 0.0F;  ///< Horizontal advance in base-atlas pixels
			float x_offset = 0.0F; ///< Horizontal bitmap offset from the text pen
			float y_offset = 0.0F; ///< Vertical bitmap offset from the baseline
			float width = 0.0F;    ///< SDF bitmap width in atlas pixels
			float height = 0.0F;   ///< SDF bitmap height in atlas pixels
			float u0 = 0.0F;       ///< Left atlas coordinate, normalized to [0, 1]
			float v0 = 0.0F;       ///< Top atlas coordinate, normalized to [0, 1]
			float u1 = 0.0F;       ///< Right atlas coordinate, normalized to [0, 1]
			float v1 = 0.0F;       ///< Bottom atlas coordinate, normalized to [0, 1]
		};

		/** @brief One position, atlas coordinate, and color used to draw a glyph */
		struct TextVertex {
			float position[2]; ///< Vertex position in framebuffer pixels
			float uv[2];       ///< SDF atlas texture coordinate
			float color[4];    ///< Vertex RGBA color
		};

		/**
		 * @brief Loads the font, generates printable ASCII SDFs, and packs the atlas
		 * @param font_path Path to the TrueType font file
		 * @throw std::runtime_error if the font cannot be loaded, parsed, or packed
		 */
		void BuildAtlas(const std::string& font_path);

		/**
		 * @brief Uploads the generated single-channel atlas to a sampled Vulkan image
		 * @param width Atlas width in pixels
		 * @param height Atlas height in pixels
		 * @param pixels Row-major R8 SDF pixel data
		 * @throw vkException if image creation, upload, or sampler setup fails
		 */
		void UploadAtlas(std::uint32_t width, std::uint32_t height, const std::vector<std::uint8_t>& pixels);

		/**
		 * @brief Creates the atlas descriptor resources, pipeline layout, and pipeline
		 * @param render_pass Render pass used by the text pipeline
		 * @param pipeline_cache Shared Vulkan pipeline cache
		 * @throw vkException or std::runtime_error if Vulkan or shader setup fails
		 */
		void CreatePipeline(VkRenderPass render_pass, VkPipelineCache pipeline_cache);

		/**
		 * @brief Grows the host-visible glyph vertex buffer when required
		 * @param vertex_count Number of vertices that must fit
		 * @throw vkException if buffer allocation fails
		 * @throw std::runtime_error if the draw exceeds the supported vertex count
		 */
		void EnsureVertexCapacity(std::size_t vertex_count);

		/** @brief Releases owned resources and safely handles partial initialization */
		void destroy() noexcept;

		static constexpr std::uint32_t first_codepoint = 32;           ///< First atlas codepoint (space)
		static constexpr std::size_t glyph_count = 95;                 ///< Number of printable ASCII glyphs

		VulkanContext& _context;                                       ///< Context that owns the device and VMA allocator
		std::unique_ptr<FontData> _font_data;                          ///< Font bytes and stb metrics state
		std::array<Glyph, glyph_count> _glyphs{ };                     ///< Metrics and UVs indexed by ASCII codepoint
		float _ascent = 0.0F;                                          ///< Font ascent in base-atlas pixels
		float _line_height = 0.0F;                                     ///< Font line height in base-atlas pixels

		VkImage _atlas_image = VK_NULL_HANDLE;                         ///< Device-local R8 SDF atlas image
		VmaAllocation _atlas_allocation = VK_NULL_HANDLE;              ///< VMA allocation for _atlas_image
		VkImageView _atlas_view = VK_NULL_HANDLE;                      ///< Sampled view of the SDF atlas
		VkSampler _atlas_sampler = VK_NULL_HANDLE;                     ///< Linear sampler for the SDF atlas
		VkDescriptorSetLayout _descriptor_set_layout = VK_NULL_HANDLE; ///< Layout for the atlas sampler
		VkDescriptorPool _descriptor_pool = VK_NULL_HANDLE;            ///< Pool that owns _descriptor_set
		VkDescriptorSet _descriptor_set = VK_NULL_HANDLE;              ///< Set binding the SDF atlas
		VkPipelineLayout _pipeline_layout = VK_NULL_HANDLE;            ///< Layout for atlas sampling and projection
		std::unique_ptr<Pipeline> _pipeline;                           ///< Graphics pipeline used for glyphs

		std::optional<AllocatedBuffer> _vertex_buffer;                 ///< Host-visible buffer for glyph triangles
		std::size_t _vertex_capacity = 0;                              ///< Allocated vertex capacity
		std::vector<TextVertex> _vertices;                             ///< Glyph vertices accumulated for the current frame
	};
} // namespace roulette

#endif // FONT_RENDERER_HPP
