/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file ChipLayout.hpp
 * @brief ChipLayout class declaration
 */

#ifndef CHIP_LAYOUT_HPP
#define CHIP_LAYOUT_HPP

#include "ImageRenderer.hpp" // ImageRenderer
#include "texture.hpp"       // Texture

#include <vulkan/vulkan.h>   // Vulkan API

#include <array>             // std::array
#include <cstddef>           // std::size_t
#include <cstdint>           // std::uint8_t
#include <memory>            // std::unique_ptr

namespace roulette {
	enum class ChipDenomination : std::uint8_t {
		Chip1   = 1,  ///< $1 chip
		Chip5   = 5,  ///< $5 chip
		Chip25  = 25, ///< $25 chip
		Chip50  = 50, ///< $50 chip
		Chip100 = 100 ///< $100 chip
	};

	class ChipLayout {
	public:
		inline static constexpr int chip_count = 5;            ///< Count of chip denominations
		inline static constexpr float chip_scale = 0.85F;      ///< Scale factor for chip display size relative to the table cell
		inline static constexpr float default_spacing = 16.0F; ///< Gap between neighboring chips, in pixels

		/**
		 * @brief Loads the denomination textures and creates their image renderers
		 * @param spacing Gap between neighboring chips, in pixels
		 * @throw vkException or std::runtime_error on failure
		 */
		ChipLayout(VkPhysicalDevice physical_device, VkDevice device, VkCommandPool command_pool,
			VkQueue graphics_queue, VkRenderPass render_pass, VkPipelineCache pipeline_cache,
			float spacing = default_spacing);
		~ChipLayout() = default;

		/**
		 * @brief Copy constructor disabled
		 */
		ChipLayout(const ChipLayout&) = delete;

		/**
		 * @brief Copy assignment disabled
		 */
		ChipLayout& operator=(const ChipLayout&) = delete;

		/**
		 * @brief Move constructor disabled
		 */
		ChipLayout(ChipLayout&&) = delete;

		/**
		 * @brief Move assignment disabled
		 */
		ChipLayout& operator=(ChipLayout&&) = delete;

		/** @brief Sets the gap between neighboring chips, clamping negative values to zero */
		void SetSpacing(float spacing) noexcept;

		/**
		 * @brief Centers the chip row in the area below the table
		 * @param available_width Full window width, in framebuffer pixels
		 * @param available_height Full window height, in framebuffer pixels
		 * @param area_height Height reserved below the table, in pixels
		 * @param display_height Chip height relative to the number 1 table cell
		 * @param extent Current swapchain extent
		 */
		void Layout(float available_width, float available_height, float area_height,
			float display_height, VkExtent2D extent);

		/** @brief Gets the image renderer for a denomination by row index */
		[[nodiscard]] ImageRenderer& GetRenderer(std::size_t index);

		/** @brief Gets the image renderer for a denomination by row index */
		[[nodiscard]] const ImageRenderer& GetRenderer(std::size_t index) const;

		/** @brief Records every chip into the active render pass */
		void Record(VkCommandBuffer cmd, VkExtent2D extent);

	private:
		std::array<std::unique_ptr<Texture>, chip_count> _textures;        ///< Chip images, kept alive for their renderers
		std::array<std::unique_ptr<ImageRenderer>, chip_count> _renderers; ///< Renderers for the palette chips
		float _spacing = default_spacing;                                  ///< Horizontal gap between adjacent palette chips, in pixels
	};
} // namespace roulette

#endif // CHIP_LAYOUT_HPP
