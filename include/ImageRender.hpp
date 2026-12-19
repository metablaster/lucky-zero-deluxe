/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file ImageRenderer.hpp
 * @brief ImageRender class declaration
 */

#ifndef IMAGE_RENDER_HPP
#define IMAGE_RENDER_HPP

#include "dynamic.hpp" // ROULETTE_EXPORT
#include "texture.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h> // GLFWwindow

namespace roulette {
	// image_renderer.hpp
	class ROULETTE_EXPORT ImageRenderer {
	public:
		ImageRenderer(VkRenderPass render_pass, const Texture& texture);
		~ImageRenderer();
		void Record(VkCommandBuffer cmd, VkExtent2D extent) const;

	private:
		VkDevice _device;
		const Texture& _texture; // must outlive the renderer
		VkDescriptorSetLayout _set_layout = VK_NULL_HANDLE;
		VkDescriptorPool _pool = VK_NULL_HANDLE;
		VkDescriptorSet _set = VK_NULL_HANDLE;
		VkPipelineLayout _pipeline_layout = VK_NULL_HANDLE;
		VkPipeline _pipeline = VK_NULL_HANDLE;
	};
} // namespace roulette

#endif // IMAGE_RENDER_HPP
