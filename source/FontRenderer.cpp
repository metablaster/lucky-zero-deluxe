/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file FontRenderer.cpp
 * @brief FontRenderer class definition
 */

#include "pch.hpp"             // Precompiled header

#include "FontRenderer.hpp"    // Main header

#include "TableLayout.hpp"     // Rect
#include "VulkanContext.hpp"   // VulkanContext
#include "exception.hpp"       // vkException
#include "pipeline.hpp"        // Pipeline

#include <stb/stb_rect_pack.h> // stbrp_rect
#include <stb/stb_truetype.h>  // stbtt_GetCodepointKernAdvance

#include <algorithm>           // std::copy, std::copy_n, std::min, std::max
#include <cstddef>             // offsetof
#include <cstdint>             // std::uint8_t, std::uint32_t
#include <fstream>             // std::ifstream
#include <limits>              // std::numeric_limits
#include <memory>              // std::make_unique, std::unique_ptr
#include <stdexcept>           // std::runtime_error
#include <string>              // std::string
#include <string_view>         // std::string_view
#include <utility>             // std::move
#include <vector>              // std::vector

namespace roulette {
	struct FontRenderer::FontData {
		std::vector<unsigned char> bytes; ///< Loaded font bytes referenced by stbtt_fontinfo
		stbtt_fontinfo info{ };           ///< Parsed TrueType font state used for metrics and SDFs
		float scale = 0.0F;               ///< stb_truetype scale for sdf_font_height
	};

	/** @brief Internal helpers for generating and packing the SDF glyph atlas */
	namespace {
		constexpr float sdf_font_height = 48.0F;    ///< Base pixel height used to generate glyph SDFs
		constexpr int sdf_padding = 8;              ///< Padding in pixels around each SDF glyph
		constexpr int sdf_edge_value = 128;         ///< SDF value representing the glyph contour
		constexpr float sdf_distance_scale = 16.0F; ///< Pixel range represented by the SDF

		/** @brief SDF bitmap and packed-atlas placement for one glyph */
		struct GlyphBitmap {
			std::size_t glyph_index;           ///< Index of the corresponding FontRenderer::Glyph
			int width;                         ///< Bitmap width in pixels
			int height;                        ///< Bitmap height in pixels
			int x;                             ///< Packed horizontal atlas position in pixels
			int y;                             ///< Packed vertical atlas position in pixels
			std::vector<unsigned char> pixels; ///< Row-major single-channel SDF pixels
		};

		/** @brief Releases SDF memory allocated by stbtt_GetCodepointSDF */
		struct SdfDeleter {
			/**
			 * @brief Frees an SDF bitmap with stb_truetype's allocator
			 * @param bitmap SDF bitmap returned by stbtt_GetCodepointSDF
			 */
			void operator()(unsigned char* bitmap) const noexcept {
				stbtt_FreeSDF(bitmap, nullptr);
			}
		};
	} // namespace

	FontRenderer::FontRenderer(VulkanContext& context, VkRenderPass render_pass,
		VkPipelineCache pipeline_cache, const std::string& font_path) :
		_context(context) {
		try {
			BuildAtlas(font_path);
			CreatePipeline(render_pass, pipeline_cache);
		} catch (...) {
			Destroy();
			throw;
		}
	}

	FontRenderer::~FontRenderer() {
		Destroy();
	}

	void FontRenderer::BeginFrame() {
		_vertices.clear();
	}

	void FontRenderer::AddText(std::string_view text, const Rect& bounds,
		float target_height, const std::array<float, 4>& color) {
		if (text.empty()) {
			return;
		}
		if (target_height <= 0.0F) {
			throw std::runtime_error("Text height must be greater than zero");
		}
		if (bounds.width <= 0.0F || bounds.height <= 0.0F) {
			return;
		}

		std::vector<std::uint32_t> codepoints;
		codepoints.reserve(text.size());

		for (char raw_character : text) {
			const unsigned char character = static_cast<unsigned char>(raw_character);

			if (character < first_codepoint || character >= first_codepoint + glyph_count) {
				throw std::runtime_error("Font atlas does not contain a character in the text");
			}

			codepoints.push_back(character);
		}

		float text_width = 0.0F;
		int previous = -1;

		for (std::uint32_t codepoint : codepoints) {
			if (previous >= 0) {
				text_width += static_cast<float>(stbtt_GetCodepointKernAdvance(
								  &_font_data->info, previous, static_cast<int>(codepoint))) *
							  _font_data->scale;
			}

			text_width += _glyphs[codepoint - first_codepoint].advance;
			previous = static_cast<int>(codepoint);
		}

		if (text_width <= 0.0F || _line_height <= 0.0F) {
			return;
		}

		float scale = std::min(target_height / _line_height, bounds.height / _line_height);
		scale = std::min(scale, bounds.width / text_width);

		const float line_width = text_width * scale;
		const float line_height = _line_height * scale;
		float pen_x = bounds.x + (bounds.width - line_width) * 0.5F;
		const float baseline_y = bounds.y + (bounds.height - line_height) * 0.5F + _ascent * scale;

		previous = -1;
		for (std::uint32_t codepoint : codepoints) {
			const Glyph& glyph = _glyphs[codepoint - first_codepoint];
			if (previous >= 0) {
				pen_x += static_cast<float>(stbtt_GetCodepointKernAdvance(
							 &_font_data->info, previous, static_cast<int>(codepoint))) *
						 _font_data->scale *
						 scale;
			}

			if (glyph.width > 0.0F && glyph.height > 0.0F) {
				const float left = pen_x + glyph.x_offset * scale;
				const float top = baseline_y + glyph.y_offset * scale;
				const float right = left + glyph.width * scale;
				const float bottom = top + glyph.height * scale;

				auto AddVertex = [&](float x, float y, float u, float v) {
					TextVertex vertex{ };
					vertex.position[0] = x;
					vertex.position[1] = y;
					vertex.uv[0] = u;
					vertex.uv[1] = v;
					std::copy(color.begin(), color.end(), vertex.color);
					_vertices.push_back(vertex);
				};

				AddVertex(left, top, glyph.u0, glyph.v0);
				AddVertex(right, top, glyph.u1, glyph.v0);
				AddVertex(right, bottom, glyph.u1, glyph.v1);
				AddVertex(left, top, glyph.u0, glyph.v0);
				AddVertex(right, bottom, glyph.u1, glyph.v1);
				AddVertex(left, bottom, glyph.u0, glyph.v1);
			}

			pen_x += glyph.advance * scale;
			previous = static_cast<int>(codepoint);
		}
	}

	void FontRenderer::Record(VkCommandBuffer cmd, VkExtent2D extent) {
		if (_vertices.empty() || extent.width == 0 || extent.height == 0) {
			return;
		}

		EnsureVertexCapacity(_vertices.size());
		_vertex_buffer->Write(_vertices.data(), _vertices.size() * sizeof(TextVertex));

		_pipeline->Bind(cmd);
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, _pipeline_layout,
			0, 1, &_descriptor_set, 0, nullptr);

		VkViewport viewport{ };
		viewport.width = static_cast<float>(extent.width);
		viewport.height = static_cast<float>(extent.height);
		viewport.maxDepth = 1.0F;
		vkCmdSetViewport(cmd, 0, 1, &viewport);

		VkRect2D scissor{ };
		scissor.extent = extent;
		vkCmdSetScissor(cmd, 0, 1, &scissor);

		float projection[16]{ };
		projection[0] = 2.0F / static_cast<float>(extent.width);
		projection[5] = 2.0F / static_cast<float>(extent.height);
		projection[10] = 1.0F;
		projection[12] = -1.0F;
		projection[13] = -1.0F;
		projection[15] = 1.0F;

		vkCmdPushConstants(cmd, _pipeline_layout, VK_SHADER_STAGE_VERTEX_BIT,
			0, sizeof(projection), projection);

		VkBuffer buffer = _vertex_buffer->GetBuffer();
		VkDeviceSize offset = 0;
		vkCmdBindVertexBuffers(cmd, 0, 1, &buffer, &offset);
		vkCmdDraw(cmd, static_cast<std::uint32_t>(_vertices.size()), 1, 0, 0);
	}

	void FontRenderer::BuildAtlas(const std::string& font_path) {
		_font_data = std::make_unique<FontData>();

		std::ifstream file(font_path, std::ios::binary | std::ios::ate);
		if (!file) {
			throw std::runtime_error("Failed to open font file " + font_path);
		}

		const std::streampos file_size = file.tellg();
		if (file_size <= 0) {
			throw std::runtime_error("Font file is empty or unreadable: " + font_path);
		}

		_font_data->bytes.resize(static_cast<std::size_t>(file_size));
		file.seekg(0);
		file.read(reinterpret_cast<char*>(_font_data->bytes.data()),
			static_cast<std::streamsize>(_font_data->bytes.size()));

		if (!file || file.gcount() != static_cast<std::streamsize>(_font_data->bytes.size())) {
			throw std::runtime_error("Failed to read font file " + font_path);
		}

		const int font_offset = stbtt_GetFontOffsetForIndex(_font_data->bytes.data(), 0);
		if (font_offset < 0 || !stbtt_InitFont(&_font_data->info, _font_data->bytes.data(), font_offset)) {
			throw std::runtime_error("Failed to parse TrueType font " + font_path);
		}

		_font_data->scale = stbtt_ScaleForPixelHeight(&_font_data->info, sdf_font_height);

		int ascent = 0;
		int descent = 0;
		int line_gap = 0;
		stbtt_GetFontVMetrics(&_font_data->info, &ascent, &descent, &line_gap);

		_ascent = static_cast<float>(ascent) * _font_data->scale;
		_line_height = static_cast<float>(ascent - descent + line_gap) * _font_data->scale;

		if (_font_data->scale <= 0.0F || _line_height <= 0.0F) {
			throw std::runtime_error("Font has invalid vertical metrics");
		}

		std::vector<GlyphBitmap> bitmaps;
		bitmaps.reserve(glyph_count);

		for (std::size_t index = 0; index < glyph_count; ++index) {
			const int codepoint = static_cast<int>(first_codepoint + index);
			int advance = 0;
			[[maybe_unused]] int left_side_bearing = 0;
			stbtt_GetCodepointHMetrics(&_font_data->info, codepoint, &advance, &left_side_bearing);

			Glyph& glyph = _glyphs[index];
			glyph.advance = static_cast<float>(advance) * _font_data->scale;

			int width = 0;
			int height = 0;
			int x_offset = 0;
			int y_offset = 0;
			unsigned char* raw_sdf = stbtt_GetCodepointSDF(
				&_font_data->info, _font_data->scale, codepoint, sdf_padding,
				sdf_edge_value, sdf_distance_scale, &width, &height, &x_offset, &y_offset);

			if (raw_sdf == nullptr) {
				if (width == 0 && height == 0) {
					continue;
				}

				throw std::runtime_error("Failed to generate SDF for a font glyph");
			}

			std::unique_ptr<unsigned char, SdfDeleter> sdf(raw_sdf);
			if (width <= 0 || height <= 0) {
				continue;
			}

			GlyphBitmap bitmap{ };
			bitmap.glyph_index = index;
			bitmap.width = width;
			bitmap.height = height;
			bitmap.x = 0;
			bitmap.y = 0;
			bitmap.pixels.assign(sdf.get(), sdf.get() + static_cast<std::size_t>(width) * height);

			glyph.x_offset = static_cast<float>(x_offset);
			glyph.y_offset = static_cast<float>(y_offset);
			glyph.width = static_cast<float>(width);
			glyph.height = static_cast<float>(height);
			bitmaps.push_back(std::move(bitmap));
		}

		std::uint32_t atlas_width = 512;
		std::uint32_t atlas_height = 512;
		std::vector<stbrp_rect> packed_rects;
		bool packed = false;

		while (atlas_width <= 4'096 && !packed) {
			packed_rects.clear();
			packed_rects.reserve(bitmaps.size());

			for (std::size_t index = 0; index < bitmaps.size(); ++index) {
				stbrp_rect rect{ };
				rect.id = static_cast<int>(index);
				rect.w = bitmaps[index].width;
				rect.h = bitmaps[index].height;
				packed_rects.push_back(rect);
			}

			std::vector<stbrp_node> nodes(atlas_width);
			stbrp_context pack_context{ };

			stbrp_init_target(&pack_context, static_cast<int>(atlas_width),
				static_cast<int>(atlas_height), nodes.data(), static_cast<int>(nodes.size()));

			const int all_packed = stbrp_pack_rects(&pack_context, packed_rects.data(),
				static_cast<int>(packed_rects.size()));

			packed = all_packed != 0;

			for (const stbrp_rect& rect : packed_rects) {
				if (!rect.was_packed) {
					packed = false;
					break;
				}

				const std::size_t bitmap_index = static_cast<std::size_t>(rect.id);
				bitmaps[bitmap_index].x = rect.x;
				bitmaps[bitmap_index].y = rect.y;
			}
			if (!packed) {
				atlas_width *= 2;
				atlas_height *= 2;
			}
		}
		if (!packed) {
			throw std::runtime_error("Failed to pack the SDF font atlas");
		}

		std::vector<std::uint8_t> atlas(static_cast<std::size_t>(atlas_width) * atlas_height, 0);
		for (const GlyphBitmap& bitmap : bitmaps) {
			for (int row = 0; row < bitmap.height; ++row) {
				const std::size_t atlas_offset = static_cast<std::size_t>(bitmap.y + row) * atlas_width + bitmap.x;
				const std::size_t bitmap_offset = static_cast<std::size_t>(row) * bitmap.width;
				std::copy_n(bitmap.pixels.data() + bitmap_offset, bitmap.width, atlas.data() + atlas_offset);
			}

			Glyph& glyph = _glyphs[bitmap.glyph_index];
			glyph.u0 = (static_cast<float>(bitmap.x) + 0.5F) / static_cast<float>(atlas_width);
			glyph.v0 = (static_cast<float>(bitmap.y) + 0.5F) / static_cast<float>(atlas_height);
			glyph.u1 = (static_cast<float>(bitmap.x + bitmap.width) - 0.5F) / static_cast<float>(atlas_width);
			glyph.v1 = (static_cast<float>(bitmap.y + bitmap.height) - 0.5F) / static_cast<float>(atlas_height);
		}

		UploadAtlas(atlas_width, atlas_height, atlas);
	}

	void FontRenderer::UploadAtlas(std::uint32_t width, std::uint32_t height, const std::vector<std::uint8_t>& pixels) {
		VkImageCreateInfo image_info{ };
		image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		image_info.imageType = VK_IMAGE_TYPE_2D;
		image_info.format = VK_FORMAT_R8_UNORM;
		image_info.extent = { width, height, 1 };
		image_info.mipLevels = 1;
		image_info.arrayLayers = 1;
		image_info.samples = VK_SAMPLE_COUNT_1_BIT;
		image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
		image_info.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		VmaAllocationCreateInfo allocation_info{ };
		allocation_info.usage = VMA_MEMORY_USAGE_AUTO;

		VkResult result = vmaCreateImage(
			_context.GetAllocator(), &image_info, &allocation_info, &_atlas_image, &_atlas_allocation, nullptr);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create SDF atlas image", result);
		}

		AllocatedBuffer staging(_context.GetAllocator(), pixels.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
		staging.Write(pixels.data(), pixels.size());

		VkCommandBufferAllocateInfo allocate_info{ };
		allocate_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocate_info.commandPool = _context.GetCommandPool();
		allocate_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocate_info.commandBufferCount = 1;
		VkCommandBuffer command_buffer = VK_NULL_HANDLE;

		result = vkAllocateCommandBuffers(_context.GetDevice(), &allocate_info, &command_buffer);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to allocate SDF atlas upload command buffer", result);
		}

		try {
			VkCommandBufferBeginInfo begin_info{ };
			begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
			begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
			result = vkBeginCommandBuffer(command_buffer, &begin_info);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to begin SDF atlas upload command buffer", result);
			}

			VkImageMemoryBarrier barrier{ };
			barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
			barrier.image = _atlas_image;
			barrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
			barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
			vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
				VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);

			VkBufferImageCopy copy{ };
			copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
			copy.imageExtent = { width, height, 1 };
			vkCmdCopyBufferToImage(command_buffer, staging.GetBuffer(), _atlas_image,
				VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);

			barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
			barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
			vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_TRANSFER_BIT,
				VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);

			result = vkEndCommandBuffer(command_buffer);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to end SDF atlas upload command buffer", result);
			}

			VkSubmitInfo submit{ };
			submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
			submit.commandBufferCount = 1;
			submit.pCommandBuffers = &command_buffer;
			result = vkQueueSubmit(_context.GetGraphicsQueue(), 1, &submit, VK_NULL_HANDLE);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to submit SDF atlas upload", result);
			}

			result = vkQueueWaitIdle(_context.GetGraphicsQueue());
			if (result != VK_SUCCESS) {
				throw vkException("Failed to wait for SDF atlas upload", result);
			}
		} catch (...) {
			vkFreeCommandBuffers(_context.GetDevice(), _context.GetCommandPool(), 1, &command_buffer);
			throw;
		}

		vkFreeCommandBuffers(_context.GetDevice(), _context.GetCommandPool(), 1, &command_buffer);

		VkImageViewCreateInfo view_info{ };
		view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		view_info.image = _atlas_image;
		view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
		view_info.format = VK_FORMAT_R8_UNORM;
		view_info.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

		result = vkCreateImageView(_context.GetDevice(), &view_info, nullptr, &_atlas_view);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create SDF atlas image view", result);
		}

		VkSamplerCreateInfo sampler_info{ };
		sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
		sampler_info.magFilter = VK_FILTER_LINEAR;
		sampler_info.minFilter = VK_FILTER_LINEAR;
		sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sampler_info.maxLod = 0.0F;

		result = vkCreateSampler(_context.GetDevice(), &sampler_info, nullptr, &_atlas_sampler);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create SDF atlas sampler", result);
		}
	}

	void FontRenderer::CreatePipeline(VkRenderPass render_pass, VkPipelineCache pipeline_cache) {
		// TODO: Should probably be separate FontPipeline class
		VkDescriptorSetLayoutBinding binding{ };
		binding.binding = 0;
		binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		binding.descriptorCount = 1;
		binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		VkDescriptorSetLayoutCreateInfo set_layout_info{ };
		set_layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		set_layout_info.bindingCount = 1;
		set_layout_info.pBindings = &binding;

		VkResult result = vkCreateDescriptorSetLayout(
			_context.GetDevice(), &set_layout_info, nullptr, &_descriptor_set_layout);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create font descriptor set layout", result);
		}

		VkDescriptorPoolSize pool_size{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 };

		VkDescriptorPoolCreateInfo pool_info{ };
		pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		pool_info.maxSets = 1;
		pool_info.poolSizeCount = 1;
		pool_info.pPoolSizes = &pool_size;

		result = vkCreateDescriptorPool(_context.GetDevice(), &pool_info, nullptr, &_descriptor_pool);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create font descriptor pool", result);
		}

		VkDescriptorSetAllocateInfo set_allocate_info{ };
		set_allocate_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		set_allocate_info.descriptorPool = _descriptor_pool;
		set_allocate_info.descriptorSetCount = 1;
		set_allocate_info.pSetLayouts = &_descriptor_set_layout;

		result = vkAllocateDescriptorSets(_context.GetDevice(), &set_allocate_info, &_descriptor_set);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to allocate font descriptor set", result);
		}

		VkDescriptorImageInfo image_info{ };
		image_info.sampler = _atlas_sampler;
		image_info.imageView = _atlas_view;
		image_info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		VkWriteDescriptorSet write{ };
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = _descriptor_set;
		write.dstBinding = 0;
		write.descriptorCount = 1;
		write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		write.pImageInfo = &image_info;

		vkUpdateDescriptorSets(_context.GetDevice(), 1, &write, 0, nullptr);

		VkPushConstantRange projection_range{ };
		projection_range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
		projection_range.size = sizeof(float) * 16;

		VkPipelineLayoutCreateInfo layout_info{ };
		layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		layout_info.setLayoutCount = 1;
		layout_info.pSetLayouts = &_descriptor_set_layout;
		layout_info.pushConstantRangeCount = 1;
		layout_info.pPushConstantRanges = &projection_range;

		result = vkCreatePipelineLayout(_context.GetDevice(), &layout_info, nullptr, &_pipeline_layout);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create font pipeline layout", result);
		}

		PipelineConfig config;
		config.vertex_shader = "shaders/font.vert.spv";
		config.fragment_shader = "shaders/font.frag.spv";
		config.layout = _pipeline_layout;
		config.alpha_blending = true;
		config.bindings = {
			{ 0, static_cast<std::uint32_t>(sizeof(TextVertex)), VK_VERTEX_INPUT_RATE_VERTEX }
		};
		config.attributes = {
			{ 0, 0, VK_FORMAT_R32G32_SFLOAT,
				static_cast<std::uint32_t>(offsetof(TextVertex, position)) },
			{ 1, 0, VK_FORMAT_R32G32_SFLOAT,
				static_cast<std::uint32_t>(offsetof(TextVertex, uv)) },
			{ 2, 0, VK_FORMAT_R32G32B32A32_SFLOAT,
				static_cast<std::uint32_t>(offsetof(TextVertex, color)) }
		};

		_pipeline = std::make_unique<Pipeline>(_context.GetDevice(), render_pass, pipeline_cache, config);
	}

	void FontRenderer::EnsureVertexCapacity(std::size_t vertex_count) {
		if (vertex_count <= _vertex_capacity) {
			return;
		}
		if (vertex_count > std::numeric_limits<std::uint32_t>::max()) {
			throw std::runtime_error("Text contains too many glyph vertices");
		}

		std::size_t capacity = std::max<std::size_t>(_vertex_capacity, 256);
		while (capacity < vertex_count) {
			if (capacity > std::numeric_limits<std::size_t>::max() / 2) {
				capacity = vertex_count;
				break;
			}
			capacity *= 2;
		}

		AllocatedBuffer replacement(_context.GetAllocator(),
			capacity * sizeof(TextVertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
		if (_vertex_buffer) {
			*_vertex_buffer = std::move(replacement);
		} else {
			_vertex_buffer.emplace(std::move(replacement));
		}
		_vertex_capacity = capacity;
	}

	void FontRenderer::Destroy() noexcept {
		_pipeline.reset();

		if (_pipeline_layout != VK_NULL_HANDLE) {
			vkDestroyPipelineLayout(_context.GetDevice(), _pipeline_layout, nullptr);
			_pipeline_layout = VK_NULL_HANDLE;
		}
		if (_descriptor_pool != VK_NULL_HANDLE) {
			vkDestroyDescriptorPool(_context.GetDevice(), _descriptor_pool, nullptr);
			_descriptor_pool = VK_NULL_HANDLE;
			_descriptor_set = VK_NULL_HANDLE;
		}
		if (_descriptor_set_layout != VK_NULL_HANDLE) {
			vkDestroyDescriptorSetLayout(_context.GetDevice(), _descriptor_set_layout, nullptr);
			_descriptor_set_layout = VK_NULL_HANDLE;
		}
		if (_atlas_sampler != VK_NULL_HANDLE) {
			vkDestroySampler(_context.GetDevice(), _atlas_sampler, nullptr);
			_atlas_sampler = VK_NULL_HANDLE;
		}
		if (_atlas_view != VK_NULL_HANDLE) {
			vkDestroyImageView(_context.GetDevice(), _atlas_view, nullptr);
			_atlas_view = VK_NULL_HANDLE;
		}
		if (_atlas_image != VK_NULL_HANDLE) {
			vmaDestroyImage(_context.GetAllocator(), _atlas_image, _atlas_allocation);
			_atlas_image = VK_NULL_HANDLE;
			_atlas_allocation = VK_NULL_HANDLE;
		}

		_vertex_buffer.reset();
		_vertex_capacity = 0;
		_font_data.reset();
	}
} // namespace roulette
