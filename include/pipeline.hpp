/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file pipeline.hpp
 * @brief Pipeline class declaration
 */

#ifndef PIPELINE_HPP
#define PIPELINE_HPP

#include <vulkan/vulkan.h>

#include <string> // std::string
#include <vector> // std::vector

namespace roulette {
	struct PipelineConfig {
		std::string vertex_shader;
		std::string fragment_shader;
		VkPipelineLayout layout;
		VkVertexInputBindingDescription binding;
		std::vector<VkVertexInputAttributeDescription> attributes;
		bool alpha_blending = true;
	};

	class Pipeline {
	public:
		Pipeline(VkDevice device, VkRenderPass render_pass,
			VkPipelineCache cache, const PipelineConfig& config);
		~Pipeline();

		// Non-copyable: the class owns a VkPipeline handle.
		Pipeline(const Pipeline&) = delete;
		Pipeline& operator=(const Pipeline&) = delete;

		void bind(VkCommandBuffer cmd) const;

		// Pipeline.h (add inside class Pipeline, in the public section)
		VkPipeline GetHandle() const {
			return _pipeline;
		}

		VkPipelineLayout GetLayout() const {
			return _layout;
		}

	private:
		VkDevice _device;
		VkPipeline _pipeline = VK_NULL_HANDLE;
		VkPipelineLayout _layout = VK_NULL_HANDLE;
	};
} // namespace roulette

#endif // PIPELINE_HPP
