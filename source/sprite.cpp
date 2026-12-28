/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file sprite.cpp
 * @brief Sprite class definition
 */

#include "pch.hpp"                        // Precompiled header

#include "sprite.hpp"                     // Main header

#include "exception.hpp"                  // vkException

#include <vulkan/vk_enum_string_helper.h> // string_VkResult

#include <algorithm>                      // std::clamp, std::max
#include <iostream>                       // std::cerr, std::endl
#include <source_location>                // std::source_location

namespace roulette {
	Sprite::Sprite(VkDevice device, SpritePipeline& pipeline, const Texture& texture) :
		_device(device),
		_pipeline(pipeline),
		_texture(texture),
		_texture_set(CreateTextureSet(texture)),
		_display_height_px(static_cast<float>(texture.GetHeight())) { }

	Sprite::~Sprite() {
		const VkResult result = FreeTextureSet(_texture_set);
		if (result != VK_SUCCESS) {
			std::cerr << "Failed to free image texture descriptor set " << string_VkResult(result)
					  << " " << std::source_location::current().function_name() << std::endl;
		}
	}

	void Sprite::SetDisplayHeight(float pixel_height) noexcept {
		_display_height_px = pixel_height;
	}

	void Sprite::SetRotation(float rotation_radians) noexcept {
		_rotation_radians = rotation_radians;
	}

	void Sprite::SetCenter(float center_x_px, float center_y_px, VkExtent2D extent) noexcept {
		if (extent.width == 0 || extent.height == 0) {
			return;
		}

		const Rect bounds = GetDisplayBoundsAt(center_x_px, center_y_px, _display_height_px);
		const float half_width = bounds.width / static_cast<float>(extent.width);
		const float half_height = bounds.height / static_cast<float>(extent.height);
		const float max_x = std::max(0.0F, 1.0F - half_width);
		const float max_y = std::max(0.0F, 1.0F - half_height);

		_center_x_ndc = std::clamp(
			2.0F * center_x_px / static_cast<float>(extent.width) - 1.0F, -max_x, max_x);
		_center_y_ndc = std::clamp(
			2.0F * center_y_px / static_cast<float>(extent.height) - 1.0F, -max_y, max_y);
	}

	Rect Sprite::GetDisplayBounds(VkExtent2D extent) const noexcept {
		if (extent.width == 0 || extent.height == 0) {
			return { };
		}

		const float width_px = _display_height_px * static_cast<float>(_texture.GetWidth()) / static_cast<float>(_texture.GetHeight());
		const float max_x_ndc = std::max(
			0.0F, 1.0F - width_px / static_cast<float>(extent.width));
		const float max_y_ndc = std::max(
			0.0F, 1.0F - _display_height_px / static_cast<float>(extent.height));
		const float center_x = (std::clamp(_center_x_ndc, -max_x_ndc, max_x_ndc) + 1.0F) *
							   0.5F *
							   static_cast<float>(extent.width);
		const float center_y = (std::clamp(_center_y_ndc, -max_y_ndc, max_y_ndc) + 1.0F) *
							   0.5F *
							   static_cast<float>(extent.height);

		return GetDisplayBoundsAt(center_x, center_y, _display_height_px);
	}

	Rect Sprite::GetDisplayBoundsAt(
		float center_x_px, float center_y_px, float display_height_px) const noexcept {
		const float width = display_height_px * static_cast<float>(_texture.GetWidth()) / static_cast<float>(_texture.GetHeight());

		return {
			center_x_px - width * 0.5F,
			center_y_px - display_height_px * 0.5F,
			width,
			display_height_px
		};
	}

	void Sprite::Record(VkCommandBuffer cmd, VkExtent2D extent) const {
		RecordAt(cmd, extent, GetDisplayBounds(extent));
	}

	void Sprite::RecordAt(VkCommandBuffer cmd, VkExtent2D extent, const Rect& bounds) const {
		if (extent.width == 0 || extent.height == 0 || bounds.width <= 0.0F || bounds.height <= 0.0F) {
			return;
		}

		const float push_constants[6] = {
			2.0F * bounds.x / static_cast<float>(extent.width) - 1.0F,
			2.0F * bounds.y / static_cast<float>(extent.height) - 1.0F,
			2.0F * (bounds.x + bounds.width) / static_cast<float>(extent.width) - 1.0F,
			2.0F * (bounds.y + bounds.height) / static_cast<float>(extent.height) - 1.0F,
			_rotation_radians,
			static_cast<float>(extent.width) / static_cast<float>(extent.height)
		};

		VkViewport viewport{ };
		viewport.width = static_cast<float>(extent.width);
		viewport.height = static_cast<float>(extent.height);
		viewport.minDepth = 0.0F;
		viewport.maxDepth = 1.0F;
		vkCmdSetViewport(cmd, 0, 1, &viewport);

		VkRect2D scissor{ };
		scissor.extent = extent;
		vkCmdSetScissor(cmd, 0, 1, &scissor);

		_pipeline.Bind(cmd);
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
			_pipeline.GetLayout(), 0, 1, &_texture_set, 0, nullptr);
		vkCmdPushConstants(cmd, _pipeline.GetLayout(), VK_SHADER_STAGE_VERTEX_BIT,
			0, sizeof(push_constants), push_constants);
		vkCmdDraw(cmd, 6, 1, 0, 0);
	}

	VkDescriptorSet Sprite::CreateTextureSet(const Texture& texture) {
		if (texture.GetDevice() != _device) {
			throw std::invalid_argument("Image sprite texture belongs to a different Vulkan device");
		}

		VkDescriptorSetLayout descriptor_set_layout = _pipeline.GetSetLayout();

		VkDescriptorSetAllocateInfo allocate_info{ };
		allocate_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		allocate_info.descriptorPool = _pipeline.GetDescriptorPool();
		allocate_info.descriptorSetCount = 1;
		allocate_info.pSetLayouts = &descriptor_set_layout;

		VkDescriptorSet set = VK_NULL_HANDLE;
		const VkResult result = vkAllocateDescriptorSets(_device, &allocate_info, &set);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to allocate image texture descriptor set", result);
		}

		VkDescriptorImageInfo image_info{ };
		image_info.sampler = texture.GetSampler();
		image_info.imageView = texture.GetView();
		image_info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		VkWriteDescriptorSet write{ };
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = set;
		write.dstBinding = 0;
		write.descriptorCount = 1;
		write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		write.pImageInfo = &image_info;
		vkUpdateDescriptorSets(_device, 1, &write, 0, nullptr);
		return set;
	}

	VkResult Sprite::FreeTextureSet(VkDescriptorSet texture_set) noexcept {
		return vkFreeDescriptorSets(_device, _pipeline.GetDescriptorPool(), 1, &texture_set);
	}
} // namespace roulette
