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

#include <vulkan/vulkan.h> // Vulkan API's

#include <string>          // std::string
#include <vector>          // std::vector

namespace roulette {
	struct PipelineConfig {
		std::string vertex_shader;
		std::string fragment_shader;
		VkPipelineLayout layout = VK_NULL_HANDLE;              // not owned by Pipeline
		std::vector<VkVertexInputBindingDescription> bindings; // empty = no vertex buffers
		std::vector<VkVertexInputAttributeDescription> attributes;
		VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		VkCullModeFlags cull_mode = VK_CULL_MODE_NONE;
		bool alpha_blending = true;
	};

	class Pipeline {
	public:
		Pipeline(VkDevice device, VkRenderPass render_pass,
			VkPipelineCache cache, const PipelineConfig& config);

		~Pipeline();

		/**
		 * @brief Copy constructor disabled
		 */
		Pipeline(const Pipeline&) = delete;

		/**
		 * @brief Copy assignment disabled
		 */
		Pipeline& operator=(const Pipeline&) = delete;

		void bind(VkCommandBuffer cmd) const;

		VkPipeline GetHandle() const {
			return _pipeline;
		}

		VkPipelineLayout GetLayout() const {
			return _layout;
		}

		static std::vector<char> ReadSpirvFile(const std::string& path);

		static VkShaderModule CreateShaderModule(VkDevice device, const std::vector<char>& code);

	private:
		/**
		 * @brief Release all resources
		 */
		void destroy();

		VkDevice _device;
		VkPipeline _pipeline = VK_NULL_HANDLE;
		VkPipelineLayout _layout = VK_NULL_HANDLE;
	};
} // namespace roulette

#endif // PIPELINE_HPP
