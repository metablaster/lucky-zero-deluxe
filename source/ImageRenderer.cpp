/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file ImageRenderer.cpp
 * @brief ImageRenderer class definition
 */

#include "pch.hpp"           // Precompiled header

#include "ImageRenderer.hpp" // Main header

#include "exception.hpp"     // vkException

#include <algorithm>         // std::clamp, std::max
#include <memory>            // std::make_unique

namespace roulette {
	ImageRenderer::ImageRenderer(VkRenderPass render_pass, VkPipelineCache pipeline_cache, const Texture& texture) :
		_device(texture.GetDevice()),
		_texture(texture),
		_display_height_px(static_cast<float>(texture.GetHeight())) {
		// Descriptor set layout: one combined image sampler for the fragment shader
		VkDescriptorSetLayoutBinding binding{ };
		binding.binding = 0;
		binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		binding.descriptorCount = 1;
		binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		VkDescriptorSetLayoutCreateInfo dslci{ };
		dslci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		dslci.bindingCount = 1;
		dslci.pBindings = &binding;

		VkResult result = vkCreateDescriptorSetLayout(_device, &dslci, nullptr, &_set_layout);
		if (result != VK_SUCCESS) {
			destroy();
			throw vkException("Failed to create descriptor set layout", result);
		}

		// Pipeline layout: the quad position is passed as a push constant (NDC rect)
		VkPushConstantRange pcr{ };
		pcr.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
		pcr.offset = 0;
		pcr.size = sizeof(float) * 4;

		VkPipelineLayoutCreateInfo plci{ };
		plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		plci.setLayoutCount = 1;
		plci.pSetLayouts = &_set_layout;
		plci.pushConstantRangeCount = 1;
		plci.pPushConstantRanges = &pcr;

		result = vkCreatePipelineLayout(_device, &plci, nullptr, &_pipeline_layout);
		if (result != VK_SUCCESS) {
			destroy();
			throw vkException("Failed to create pipeline layout", result);
		}

		// Descriptor pool and set
		VkDescriptorPoolSize pool_size{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 };
		VkDescriptorPoolCreateInfo dpci{ };
		dpci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		dpci.maxSets = 1;
		dpci.poolSizeCount = 1;
		dpci.pPoolSizes = &pool_size;

		result = vkCreateDescriptorPool(_device, &dpci, nullptr, &_pool);
		if (result != VK_SUCCESS) {
			destroy();
			throw vkException("Failed to create texture descriptor pool", result);
		}

		VkDescriptorSetAllocateInfo dsai{ };
		dsai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		dsai.descriptorPool = _pool;
		dsai.descriptorSetCount = 1;
		dsai.pSetLayouts = &_set_layout;

		result = vkAllocateDescriptorSets(_device, &dsai, &_set);
		if (result != VK_SUCCESS) {
			destroy();
			throw vkException("Failed to allocate descriptor set", result);
		}

		VkDescriptorImageInfo dii{ };
		dii.sampler = _texture.GetSampler();
		dii.imageView = _texture.GetView();
		dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		VkWriteDescriptorSet write{ };
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = _set;
		write.dstBinding = 0;
		write.descriptorCount = 1;
		write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		write.pImageInfo = &dii;
		vkUpdateDescriptorSets(_device, 1, &write, 0, nullptr);

		// No bindings or attributes: the quad comes from the shader
		PipelineConfig config;
		config.vertex_shader = "shaders/texture.vert.spv";
		config.fragment_shader = "shaders/texture.frag.spv";
		config.layout = _pipeline_layout; // ImageRenderer keeps ownership
		config.alpha_blending = true;

		try {
			_pipeline = std::make_unique<Pipeline>(_device, render_pass, pipeline_cache, config);
		} catch (...) {
			destroy();
			throw;
		}
	}

	ImageRenderer::~ImageRenderer() {
		destroy();
	}

	void ImageRenderer::SetDisplayHeight(float pixel_height) noexcept {
		_display_height_px = pixel_height;
	}

	void ImageRenderer::Record(VkCommandBuffer cmd, VkExtent2D extent) {
		if (extent.width == 0 || extent.height == 0) {
			return;
		}

		const float texture_width = static_cast<float>(_texture.GetWidth());
		const float texture_height = static_cast<float>(_texture.GetHeight());
		const float display_width_px = _display_height_px * texture_width / texture_height;
		const float width = 2.0F * display_width_px / static_cast<float>(extent.width);
		const float height = 2.0F * _display_height_px / static_cast<float>(extent.height);

		// How far the image center can move before its edge reaches the NDC edge.
		// If the image is larger than the window, no movement is allowed.
		_max_offset_x = std::max(0.0F, 1.0F - width / 2.0F);
		_max_offset_y = std::max(0.0F, 1.0F - height / 2.0F);

		// The second clamp in Record handles window resizes. The allowed range shrinks
		// when the window does, pulling the image back onto the surface on the next frame.
		_offset_x = std::clamp(_offset_x, -_max_offset_x, _max_offset_x);
		_offset_y = std::clamp(_offset_y, -_max_offset_y, _max_offset_y);

		RecordAt(cmd, extent, GetDisplayBounds(extent));
	}

	void ImageRenderer::RecordAt(VkCommandBuffer cmd, VkExtent2D extent, const Rect& bounds) {
		if (extent.width == 0 || extent.height == 0 || bounds.width <= 0.0F || bounds.height <= 0.0F) {
			return;
		}

		struct QuadPush {
			float rect[4]; // x0, y0, x1, y1 in NDC
		} push;

		push.rect[0] = 2.0F * bounds.x / static_cast<float>(extent.width) - 1.0F;
		push.rect[1] = 2.0F * bounds.y / static_cast<float>(extent.height) - 1.0F;
		push.rect[2] = 2.0F * (bounds.x + bounds.width) / static_cast<float>(extent.width) - 1.0F;
		push.rect[3] = 2.0F * (bounds.y + bounds.height) / static_cast<float>(extent.height) - 1.0F;

		VkViewport viewport{ };
		viewport.x = 0.0F;
		viewport.y = 0.0F;
		viewport.width = static_cast<float>(extent.width);
		viewport.height = static_cast<float>(extent.height);
		viewport.minDepth = 0.0F;
		viewport.maxDepth = 1.0F;
		vkCmdSetViewport(cmd, 0, 1, &viewport);

		VkRect2D scissor{ };
		scissor.offset = { 0, 0 };
		scissor.extent = extent;
		vkCmdSetScissor(cmd, 0, 1, &scissor);

		_pipeline->bind(cmd);
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, _pipeline_layout, 0, 1, &_set, 0, nullptr);

		vkCmdPushConstants(cmd, _pipeline_layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);

		vkCmdDraw(cmd, 6, 1, 0, 0);
	}

	Rect ImageRenderer::GetDisplayBounds(VkExtent2D extent) const noexcept {
		if (extent.width == 0 || extent.height == 0) {
			return { };
		}

		const float center_x = (0.5F + _offset_x * 0.5F) * static_cast<float>(extent.width);
		const float center_y = (0.5F + _offset_y * 0.5F) * static_cast<float>(extent.height);
		return GetDisplayBoundsAt(center_x, center_y, _display_height_px);
	}

	Rect ImageRenderer::GetDisplayBoundsAt(
		float center_x_px, float center_y_px, float display_height_px) const noexcept {
		const float texture_width = static_cast<float>(_texture.GetWidth());
		const float texture_height = static_cast<float>(_texture.GetHeight());
		const float display_width_px = display_height_px * texture_width / texture_height;

		return Rect{
			center_x_px - display_width_px * 0.5F,
			center_y_px - display_height_px * 0.5F,
			display_width_px,
			display_height_px
		};
	}

	void ImageRenderer::SetCenter(float center_x_px, float center_y_px, VkExtent2D extent) noexcept {
		if (extent.width == 0 || extent.height == 0) {
			return;
		}

		const float texture_width = static_cast<float>(_texture.GetWidth());
		const float texture_height = static_cast<float>(_texture.GetHeight());
		const float display_width_px = _display_height_px * texture_width / texture_height;
		const float width = 2.0F * display_width_px / static_cast<float>(extent.width);
		const float height = 2.0F * _display_height_px / static_cast<float>(extent.height);

		_max_offset_x = std::max(0.0F, 1.0F - width / 2.0F);
		_max_offset_y = std::max(0.0F, 1.0F - height / 2.0F);
		_offset_x = std::clamp(2.0F * center_x_px / static_cast<float>(extent.width) - 1.0F,
			-_max_offset_x, _max_offset_x);
		_offset_y = std::clamp(2.0F * center_y_px / static_cast<float>(extent.height) - 1.0F,
			-_max_offset_y, _max_offset_y);
	}

	void ImageRenderer::AddOffset(float dx_ndc, float dy_ndc) {
		_offset_x = std::clamp(_offset_x + dx_ndc, -_max_offset_x, _max_offset_x);
		_offset_y = std::clamp(_offset_y + dy_ndc, -_max_offset_y, _max_offset_y);
	}

	bool ImageRenderer::contains(float x_ndc, float y_ndc, VkExtent2D extent) const {
		if (extent.width == 0 || extent.height == 0) {
			return false;
		}

		const Rect bounds = GetDisplayBounds(extent);
		if (bounds.width <= 0.0F || bounds.height <= 0.0F) {
			return false;
		}

		const float pixel_x = (x_ndc + 1.0F) * 0.5F * static_cast<float>(extent.width);
		const float pixel_y = (y_ndc + 1.0F) * 0.5F * static_cast<float>(extent.height);
		if (pixel_x < bounds.x || pixel_x > bounds.x + bounds.width || pixel_y < bounds.y || pixel_y > bounds.y + bounds.height) {
			return false;
		}

		const float u = (pixel_x - bounds.x) / bounds.width;
		const float v = (pixel_y - bounds.y) / bounds.height;
		return _texture.IsVisibleAt(u, v);
	}

	void ImageRenderer::destroy() {
		_pipeline.reset(); // must go before the layout it was built from

		if (_pipeline_layout != VK_NULL_HANDLE) {
			vkDestroyPipelineLayout(_device, _pipeline_layout, nullptr);
			_pipeline_layout = VK_NULL_HANDLE;
		}

		if (_set_layout != VK_NULL_HANDLE) {
			vkDestroyDescriptorSetLayout(_device, _set_layout, nullptr);
			_set_layout = VK_NULL_HANDLE;
		}

		// Freeing the pool also frees _set, so _set needs no separate call.
		if (_pool != VK_NULL_HANDLE) {
			vkDestroyDescriptorPool(_device, _pool, nullptr);
			_pool = VK_NULL_HANDLE;
		}
	}
} // namespace roulette
