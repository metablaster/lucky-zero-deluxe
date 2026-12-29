/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file pipeline.hpp
 * @brief Pipeline class declaration
 */

#ifndef PIPELINE_HPP
#define PIPELINE_HPP

#include <vulkan/vulkan.h> // Vulkan API

#include <cstdint>         // std::uint32_t
#include <string>          // std::string
#include <vector>          // std::vector

namespace roulette {
	/**
	 * @brief Describes how a graphics pipeline should be built
	 *
	 * Shaders are loaded from precompiled SPIR-V files.
	 * The layout is not owned by the Pipeline, so the caller must keep it alive for
	 * as long as the pipeline exists and destroy it afterwards.
	 */
	struct PipelineConfig {
		std::string vertex_shader;                                          ///< Path to the compiled vertex shader (*.spv)
		std::string fragment_shader;                                        ///< Path to the compiled fragment shader (*.spv)
		VkPipelineLayout layout = VK_NULL_HANDLE;                           ///< Descriptor and push constant layout, not owned
		std::vector<VkVertexInputBindingDescription> bindings;              ///< Vertex buffer bindings, empty
		std::vector<VkVertexInputAttributeDescription> attributes;          ///< Vertex attributes, empty
		VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; ///< Primitive assembly topology
		VkCullModeFlags cull_mode = VK_CULL_MODE_NONE;                      ///< Face culling mode
		VkFrontFace font_face = VK_FRONT_FACE_COUNTER_CLOCKWISE;            ///< Font face
		bool alpha_blending = true;                                         ///< Enables standard alpha blending on the color attachment
	};

	/**
	 * @brief Owns a Vulkan graphics pipeline
	 *
	 * The viewport and scissor are dynamic state, so they must be set with
	 * vkCmdSetViewport and vkCmdSetScissor before drawing with this pipeline.
	 * The pipeline is non-copyable and releases its VkPipeline on destruction.
	 */
	class Pipeline {
	public:
		/** @brief Default constructor is disabled */
		Pipeline() = delete;

		/**
		 * @brief Creates a graphics pipeline
		 * @param device Logical device that creates the pipeline
		 * @param render_pass Render pass the pipeline is used with, subpass 0 is used
		 * @param cache Pipeline cache to speed up creation, VK_NULL_HANDLE is allowed
		 * @param config Shader paths, layout, vertex input and fixed-function state
		 * @throw std::runtime_error if a shader file cannot be read
		 * @throw vkException if shader module or pipeline creation fails
		 */
		Pipeline(VkDevice device, VkRenderPass render_pass, VkPipelineCache cache, const PipelineConfig& config);

		/** @brief Pipeline destructor */
		~Pipeline();

		/** @brief Copy constructor is disabled */
		Pipeline(const Pipeline&) = delete;

		/** @brief Copy assignment is disabled */
		Pipeline& operator=(const Pipeline&) = delete;

		/** @brief Move constructor is disabled */
		Pipeline(Pipeline&&) = delete;

		/** @brief Move assignment is disabled */
		Pipeline& operator=(Pipeline&&) = delete;

		/**
		 * @brief Binds this pipeline for graphics work in a command buffer
		 * @param cmd Command buffer in the recording state
		 */
		void Bind(VkCommandBuffer cmd) const;

		/**
		 * @brief Reads a compiled SPIR-V file into memory
		 * @param path Path to the *.spv file
		 * @return File contents as bytes
		 * @throw std::runtime_error if the file read failed
		 */
		[[nodiscard]] static std::vector<std::uint32_t> ReadSpirvFile(const std::string& path);

		/**
		 * @brief Creates a shader module from SPIR-V bytes
		 * @param device Logical device that owns the module
		 * @param code SPIR-V bytecode
		 * @return The new VkShaderModule, the caller must destroy it
		 * @throw vkException if module creation fails
		 */
		[[nodiscard]] static VkShaderModule CreateShaderModule(VkDevice device, const std::vector<std::uint32_t>& code);

		/**
		 * @brief Gets the underlying Vulkan pipeline handle
		 * @return The VkPipeline handle
		 */
		[[nodiscard]] VkPipeline GetHandle() const noexcept {
			return _pipeline;
		}

		/**
		 * @brief Gets the pipeline layout used to create this pipeline
		 * @return The VkPipelineLayout handle, owned by the caller
		 */
		[[nodiscard]] VkPipelineLayout GetLayout() const noexcept {
			return _layout;
		}

	private:
		/** @brief Releases owned resources in reverse dependency order, safe to call more than once */
		void Destroy() noexcept;

		/*
		 * Declared in dependency order, Destroy() releases owned members in reverse
		 */

	private:
		VkDevice _device;                          ///< Device that owns the pipeline
		VkPipeline _pipeline = VK_NULL_HANDLE;     ///< Vulkan pipeline handle
		VkPipelineLayout _layout = VK_NULL_HANDLE; ///< Layout reference, not owned
	};
} // namespace roulette

#endif // PIPELINE_HPP
