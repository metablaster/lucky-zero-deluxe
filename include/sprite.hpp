/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file sprite.hpp
 * @brief Sprite class declaration
 */

#ifndef SPRITE_HPP
#define SPRITE_HPP

#include "SpriteDescriptor.hpp" // SpriteDescriptor
#include "SpritePipeline.hpp"   // SpritePipeline
#include "TableCell.hpp"        // Rect // TODO: Decouple
#include "texture.hpp"          // Texture

#include <vulkan/vulkan.h>      // Vulkan API

namespace roulette {
	/**
	 * @brief One positioned instance of a texture rendered by a shared SpritePipeline
	 *
	 * The referenced Texture and SpritePipeline must outlive this sprite.
	 */
	class Sprite {
	public:
		/** @brief Default constructor is disabled */
		Sprite() = delete;

		/**
		 * @brief Creates a drawable image instance from a texture
		 * @param pipeline Shared renderer that must outlive the sprite
		 * @param texture Image data that must outlive the sprite
		 */
		Sprite(VkDevice device, SpriteDescriptor& descriptor,
			SpritePipeline& pipeline, const Texture& texture);

		/** @brief Frees this sprite's texture descriptor set */
		~Sprite();

		/** @brief Copy construction is disabled because the sprite owns a descriptor set */
		Sprite(const Sprite&) = delete;

		/** @brief Copy assignment is disabled because the sprite owns a descriptor set */
		Sprite& operator=(const Sprite&) = delete;

		/** @brief Move construction is disabled to keep resource references stable */
		Sprite(Sprite&&) = delete;

		/** @brief Move assignment is disabled to keep resource references stable */
		Sprite& operator=(Sprite&&) = delete;

		/**
		 * @brief Positions the sprite center, clamped to the framebuffer
		 * @param center_x_px Desired center x-position in framebuffer pixels
		 * @param center_y_px Desired center y-position in framebuffer pixels
		 * @param extent Framebuffer dimensions in pixels
		 */
		void SetCenter(float center_x_px, float center_y_px, VkExtent2D extent) noexcept;

		/**
		 * @brief Gets current framebuffer bounds
		 * @param extent Framebuffer dimensions in pixels
		 * @return Axis-aligned bounds in framebuffer pixels
		 */
		[[nodiscard]] Rect GetDisplayBounds(VkExtent2D extent) const noexcept;

		/**
		 * @brief Gets bounds at an explicit center and display height
		 * @param center_x_px Center x-position in framebuffer pixels
		 * @param center_y_px Center y-position in framebuffer pixels
		 * @param display_height_px Display height in framebuffer pixels
		 * @return Axis-aligned bounds in framebuffer pixels
		 */
		[[nodiscard]] Rect GetDisplayBoundsAt(
			float center_x_px, float center_y_px, float display_height_px) const noexcept;

		/**
		 * @brief Records the sprite at its current position
		 * @param cmd Command buffer currently recording the render pass
		 * @param extent Framebuffer dimensions in pixels
		 */
		void Record(VkCommandBuffer cmd, VkExtent2D extent) const;

		/**
		 * @brief Records the texture at explicit framebuffer bounds
		 * @param cmd Command buffer currently recording the render pass
		 * @param extent Framebuffer dimensions in pixels
		 * @param bounds Bounds in framebuffer pixels
		 */
		void RecordAt(VkCommandBuffer cmd, VkExtent2D extent, const Rect& bounds) const;

		/**
		 * @brief Sets the sprite's display height in framebuffer pixels
		 * @param pixel_height Desired rendered height; width follows the texture aspect ratio
		 */
		void SetDisplayHeight(float pixel_height) noexcept {
			_display_height_px = pixel_height;
		}

		/**
		 * @brief Sets rotation in radians; positive angles rotate clockwise on screen
		 * @param rotation_radians Clockwise screen rotation
		 */
		void SetRotation(float rotation_radians) noexcept {
			_rotation_radians = rotation_radians;
		}

		/** @brief Gets the texture referenced by this sprite */
		[[nodiscard]] const Texture& GetTexture() const noexcept {
			return _texture;
		}

	private:
		VkDevice _device;               ///< Logical device owning these resources
		SpriteDescriptor& _descriptor;  ///< Borrowed sprite descriptor
		SpritePipeline& _pipeline;      ///< Shared renderer, must outlive this sprite
		const Texture& _texture;        ///< Image data, must outlive this sprite

		VkDescriptorSet _texture_set;   ///< Sampler binding allocated from the shared pipeline
		float _center_x_ndc = 0.0F;     ///< Horizontal center in normalized device coordinates
		float _center_y_ndc = 0.0F;     ///< Vertical center in normalized device coordinates
		float _display_height_px;       ///< Desired rendered height in framebuffer pixels
		float _rotation_radians = 0.0F; ///< Clockwise image rotation in radians
	};
} // namespace roulette

#endif // SPRITE_HPP
