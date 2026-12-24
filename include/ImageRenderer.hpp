/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file ImageRenderer.hpp
 * @brief ImageRenderer class declaration
 */

#ifndef IMAGE_RENDERER_HPP
#define IMAGE_RENDERER_HPP

#include "TableCell.hpp"   // Rect
#include "pipeline.hpp"    // Pipeline
#include "texture.hpp"     // Texture

#include <vulkan/vulkan.h> // Vulkan API

#include <memory>          // std::unique_ptr

namespace roulette {
	/**
	 * @class ImageRenderer
	 * @brief Image rendering class including drag support and hittest
	 */
	class ImageRenderer {
	public:
		/**
		 * @brief Creates the pipeline and descriptor resources needed to draw a texture
		 *
		 * Builds the pipeline layout (_pipeline_layout), the descriptor set layout
		 * (_set_layout), and the descriptor set that binds the texture's sampler
		 * and image view at set 0, binding 0.
		 * The graphics pipeline is created against the given render pass
		 *
		 * The renderer keeps a reference to @p texture, not a copy. The texture
		 * must outlive this object, so the ImageRenderer must be destroyed before
		 * the Texture.
		 *
		 * @param render_pass The render pass the pipeline will be used with
		 * @param pipeline_cache Pipeline cache, there should be only one per program
		 * @param texture The texture to draw, must remain valid for the lifetime of this object
		 * @throw vkException on failure
		 */
		ImageRenderer(VkRenderPass render_pass, VkPipelineCache pipeline_cache, const Texture& texture);

		/**
		 * @brief Image Renderer destructor
		 */
		~ImageRenderer();

		/**
		 * @brief Copy constructor disabled
		 */
		ImageRenderer(const ImageRenderer&) = delete;

		/**
		 * @brief Copy assignment disabled
		 */
		ImageRenderer& operator=(const ImageRenderer&) = delete;

		/**
		 * @brief Sets the image's displayed height in framebuffer pixels
		 *
		 * The image width is derived from the texture aspect ratio.
		 * @param pixel_height Target image height; zero hides the image
		 */
		void SetDisplayHeight(float pixel_height) noexcept;

		/**
		 * @brief Records the draw commands that render the image into a command buffer
		 *
		 * Converts the target display height to NDC using the current swapchain extent
		 * and preserves the texture's aspect ratio
		 * The quad is centered on the origin and then shifted by the current drag offset
		 * The resulting corners are sent to the vertex shader as a push constant
		 * The offset is clamped here, so it stays valid after a resize
		 *
		 * The command buffer must be in the recording state and must be inside an
		 * active render pass that uses the render pass this renderer was created with
		 *
		 * @param cmd    Command buffer to record into. Must be in the recording state
		 *               and inside a render pass compatible with this renderer
		 * @param extent Current swapchain extent in pixels
		 *
		 * @pre The Texture passed to the constructor must still be alive
		 * @see AddOffset()
		 */
		void Record(VkCommandBuffer cmd, VkExtent2D extent);

		/**
		 * @brief Records this texture at explicit framebuffer bounds without changing its drag state
		 * @param cmd Command buffer inside the active render pass
		 * @param extent Current swapchain extent in pixels
		 * @param bounds Image bounds in framebuffer pixels
		 */
		void RecordAt(VkCommandBuffer cmd, VkExtent2D extent, const Rect& bounds);

		/**
		 * @brief Gets the image's axis-aligned bounds in framebuffer pixels
		 * @param extent Current swapchain extent in pixels
		 * @return Image bounds, or an empty rectangle if the extent is zero
		 */
		[[nodiscard]] Rect GetDisplayBounds(VkExtent2D extent) const noexcept;

		/**
		 * @brief Gets bounds at an explicit center and display height
		 * @param center_x_px Horizontal center in framebuffer pixels
		 * @param center_y_px Vertical center in framebuffer pixels
		 * @param display_height_px Image height in framebuffer pixels
		 */
		[[nodiscard]] Rect GetDisplayBoundsAt(
			float center_x_px, float center_y_px, float display_height_px) const noexcept;

		/**
		 * @brief Positions the image center at framebuffer coordinates
		 *
		 * The requested center is clamped to the allowed offset for the current
		 * display size and extent. Does nothing if the extent is zero.
		 *
		 * @param center_x_px Horizontal center position in framebuffer pixels
		 * @param center_y_px Vertical center position in framebuffer pixels
		 * @param extent Current swapchain extent in pixels
		 */
		void SetCenter(float center_x_px, float center_y_px, VkExtent2D extent) noexcept;

		/**
		 * @brief Moves the image by a delta in normalized device coordinates (NDC)
		 *
		 * The offset accumulates across calls and is clamped so the image stays
		 * within the NDC range [-1, 1] on both axes
		 * The limits are updated by Record() and SetCenter() from the current image
		 * and extent, so the clamp adapts when the window is resized.
		 *
		 * @param dx_ndc Horizontal change in NDC units. Positive values move the
		 *               image right. One full window width is 2.0 NDC units
		 * @param dy_ndc Vertical change in NDC units. Positive values move the
		 *               image down, since Vulkan's y axis points down
		 *
		 * @note Convert a pixel delta with 2.0F * delta_px / window_size before
		 *       calling this function
		 * @see Record()
		 */
		void AddOffset(float dx_ndc, float dy_ndc);

		/**
		 * @brief Tests whether a point in NDC lies within the image bounds
		 *
		 * The image is centered at the current offset (_offset_x, _offset_y).
		 * Its bounds are calculated from the current extent and display height.
		 * The hit is accepted only when the texture's sampled alpha is nonzero,
		 * so transparent pixels outside the visible image do not count.
		 *
		 * @param x_ndc Horizontal position in NDC, in the range [-1, 1]
		 * @param y_ndc Vertical position in NDC, in the range [-1, 1], with y pointing down
		 * @param extent Current swapchain extent in pixels
		 * @return true if the point lies inside or on the edge of the image, false otherwise
		 */
		[[nodiscard]] bool contains(float x_ndc, float y_ndc, VkExtent2D extent) const;

	private:
		/**
		 * @brief Release all resources
		 */
		void destroy();

		float _offset_x = 0.0F;                             ///< Horizontal image offset in NDC, applied to the quad corners
		float _offset_y = 0.0F;                             ///< Vertical image offset in NDC, applied to the quad corners
		float _max_offset_x = 0.0F;                         ///< Largest allowed horizontal offset, keeping the image inside [-1, 1]
		float _max_offset_y = 0.0F;                         ///< Largest allowed vertical offset, keeping the image inside [-1, 1]

		VkDevice _device;                                   ///< Logical device used to create and destroy Vulkan objects
		const Texture& _texture;                            ///< Texture drawn by this renderer. Must outlive the renderer
		float _display_height_px;                           ///< Desired rendered height, independent of texture resolution
		VkDescriptorSetLayout _set_layout = VK_NULL_HANDLE; ///< Layout for set 0, binding 0 (combined image sampler)
		VkDescriptorPool _pool = VK_NULL_HANDLE;            ///< Pool the descriptor set is allocated from
		VkDescriptorSet _set = VK_NULL_HANDLE;              ///< Descriptor set that binds the texture's sampler and view.
		VkPipelineLayout _pipeline_layout = VK_NULL_HANDLE; ///< Pipeline layout holding the set layout and the rect push constant
		std::unique_ptr<Pipeline> _pipeline;                ///< Graphics pipeline that draws the textured quad
	};
} // namespace roulette

#endif // IMAGE_RENDERER_HPP
