/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file ChipLayout.cpp
 * @brief ChipLayout class definition
 */

#include "pch.hpp"        // Precompiled header

#include "ChipLayout.hpp" // Main header

#include <algorithm>      // std::max

namespace roulette {
	namespace {
		constexpr const char* chip_paths[ChipLayout::chip_count] = {
			"assets/icons/Chip_1_96x96.png",
			"assets/icons/Chip_5_96x96.png",
			"assets/icons/Chip_25_96x96.png",
			"assets/icons/Chip_50_96x96.png",
			"assets/icons/Chip_100_96x96.png"
		};
	}

	ChipLayout::ChipLayout(VkPhysicalDevice physical_device, VkDevice device, VkCommandPool command_pool,
		VkQueue graphics_queue, VkRenderPass render_pass, VkPipelineCache pipeline_cache, float spacing) {
		SetSpacing(spacing);

		for (std::size_t index = 0; index < _textures.size(); ++index) {
			_textures[index] = std::make_unique<Texture>(
				physical_device, device, command_pool, graphics_queue, chip_paths[index]);
			_renderers[index] = std::make_unique<ImageRenderer>(
				render_pass, pipeline_cache, *_textures[index]);
		}
	}

	void ChipLayout::SetSpacing(float spacing) noexcept {
		_spacing = std::max(0.0F, spacing);
	}

	void ChipLayout::Layout(float available_width, float available_height, float area_height,
		float display_height, VkExtent2D extent) {
		std::array<float, chip_count> display_widths{ };
		float total_width = _spacing * static_cast<float>(chip_count - 1);

		for (std::size_t index = 0; index < _renderers.size(); ++index) {
			const Texture& texture = *_textures[index];
			display_widths[index] = display_height *
									static_cast<float>(texture.GetWidth()) /
									static_cast<float>(texture.GetHeight());
			total_width += display_widths[index];
			_renderers[index]->SetDisplayHeight(display_height);
		}

		float left = (available_width - total_width) * 0.5F;
		const float center_y = available_height - area_height * 0.5F;

		for (std::size_t index = 0; index < _renderers.size(); ++index) {
			_renderers[index]->SetCenter(left + display_widths[index] * 0.5F, center_y, extent);
			left += display_widths[index] + _spacing;
		}
	}

	ImageRenderer& ChipLayout::GetRenderer(std::size_t index) {
		return *_renderers.at(index);
	}

	const ImageRenderer& ChipLayout::GetRenderer(std::size_t index) const {
		return *_renderers.at(index);
	}

	void ChipLayout::Record(VkCommandBuffer cmd, VkExtent2D extent) {
		for (const auto& renderer : _renderers) {
			renderer->Record(cmd, extent);
		}
	}
} // namespace roulette
