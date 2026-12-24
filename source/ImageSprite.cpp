/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file ImageSprite.cpp
 * @brief Textured image instance definition
 */

#include "pch.hpp"                        // Precompiled header

#include "ImageSprite.hpp"                // Main header

#include <vulkan/vk_enum_string_helper.h> // string_VkResult

#include <algorithm>                      // std::clamp, std::max
#include <iostream>                       // std::cerr, std::endl

namespace roulette {
	ImageSprite::ImageSprite(ImagePipeline& pipeline, const Texture& texture) :
		_pipeline(pipeline),
		_texture(texture),
		_texture_set(pipeline.CreateTextureSet(texture)),
		_display_height_px(static_cast<float>(texture.GetHeight())) {
	}

	ImageSprite::~ImageSprite() {
		const VkResult result = _pipeline.FreeTextureSet(_texture_set);
		if (result != VK_SUCCESS) {
			std::cerr << "Failed to free image texture descriptor set "
					  << string_VkResult(result) << std::endl;
		}
	}

	void ImageSprite::SetDisplayHeight(float pixel_height) noexcept {
		_display_height_px = pixel_height;
	}

	void ImageSprite::SetRotation(float rotation_radians) noexcept {
		_rotation_radians = rotation_radians;
	}

	void ImageSprite::SetCenter(float center_x_px, float center_y_px, VkExtent2D extent) noexcept {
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

	Rect ImageSprite::GetDisplayBounds(VkExtent2D extent) const noexcept {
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

	Rect ImageSprite::GetDisplayBoundsAt(
		float center_x_px, float center_y_px, float display_height_px) const noexcept {
		const float width = display_height_px * static_cast<float>(_texture.GetWidth()) / static_cast<float>(_texture.GetHeight());

		return {
			center_x_px - width * 0.5F,
			center_y_px - display_height_px * 0.5F,
			width,
			display_height_px
		};
	}

	void ImageSprite::Record(VkCommandBuffer cmd, VkExtent2D extent) const {
		RecordAt(cmd, extent, GetDisplayBounds(extent));
	}

	void ImageSprite::RecordAt(VkCommandBuffer cmd, VkExtent2D extent, const Rect& bounds) const {
		_pipeline.Record(cmd, extent, _texture_set, bounds, _rotation_radians);
	}
} // namespace roulette
