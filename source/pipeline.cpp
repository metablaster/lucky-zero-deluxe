/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file pipeline.cpp
 * @brief Pipeline class definition
 */

#include "pch.hpp"       // Precompiled header

#include "pipeline.hpp"  // Main header

#include "exception.hpp" // vkException

namespace roulette {
	std::vector<char> Pipeline::ReadSpirvFile(const std::string& path) {
		std::ifstream file(path, std::ios::ate | std::ios::binary);
		if (!file.is_open()) {
			throw std::runtime_error("Failed to open shader file " + path);
		}

		std::vector<char> code(static_cast<size_t>(file.tellg()));
		file.seekg(0);
		file.read(code.data(), static_cast<std::streamsize>(code.size()));
		file.close();

		return code;
	}

	VkShaderModule Pipeline::CreateShaderModule(VkDevice device, const std::vector<char>& code) {
		VkShaderModuleCreateInfo info{ };
		info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		info.codeSize = code.size();
		info.pCode = reinterpret_cast<const uint32_t*>(code.data());

		VkShaderModule module = VK_NULL_HANDLE;
		const VkResult result = vkCreateShaderModule(device, &info, nullptr, &module);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create shader module", result);
		}

		return module;
	}

	Pipeline::Pipeline(VkDevice device, VkRenderPass render_pass,
		VkPipelineCache cache, const PipelineConfig& config) :
		_device(device),
		_layout(config.layout) {
		std::vector<char> vert_code{ };
		std::vector<char> frag_code{ };
		try {
			// Shaders, compiled to SPIR-V beforehand (see the notes below)
			vert_code = Pipeline::ReadSpirvFile(config.vertex_shader);
			frag_code = Pipeline::ReadSpirvFile(config.fragment_shader);
		} catch (const std::runtime_error& ex) {
			destroy();
			throw;
		}

		VkShaderModule vert_module = VK_NULL_HANDLE;
		VkShaderModule frag_module = VK_NULL_HANDLE;
		try {
			// Shader modules are only needed while the pipeline is being created
			vert_module = CreateShaderModule(device, vert_code);
			frag_module = CreateShaderModule(device, frag_code);
		} catch (const vkException& ex) {
			vkDestroyShaderModule(device, vert_module, nullptr);
			vkDestroyShaderModule(device, frag_module, nullptr);
			destroy();
			throw;
		}

		VkPipelineShaderStageCreateInfo stages[2]{ };
		stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
		stages[0].module = vert_module;
		stages[0].pName = "main";

		stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		stages[1].module = frag_module;
		stages[1].pName = "main";

		VkPipelineVertexInputStateCreateInfo vertex_input{ };
		vertex_input.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
		vertex_input.vertexBindingDescriptionCount = static_cast<uint32_t>(config.bindings.size());
		vertex_input.pVertexBindingDescriptions = config.bindings.empty() ? nullptr : config.bindings.data();
		vertex_input.vertexAttributeDescriptionCount = static_cast<uint32_t>(config.attributes.size());
		vertex_input.pVertexAttributeDescriptions = config.attributes.empty() ? nullptr : config.attributes.data();

		VkPipelineInputAssemblyStateCreateInfo input_assembly{ };
		input_assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		input_assembly.topology = config.topology;

		// Viewport and scissor are dynamic, so the pipeline survives window resizes
		VkPipelineViewportStateCreateInfo viewport_state{ };
		viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewport_state.viewportCount = 1;
		viewport_state.scissorCount = 1;

		VkPipelineRasterizationStateCreateInfo rasterizer{ };
		rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
		rasterizer.cullMode = config.cull_mode;
		rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
		rasterizer.lineWidth = 1.0F;

		VkPipelineMultisampleStateCreateInfo multisampling{ };
		multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

		// Standard alpha blending so transparent PNG pixels show the background
		VkPipelineColorBlendAttachmentState blend_attachment{ };
		blend_attachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
		if (config.alpha_blending) {
			blend_attachment.blendEnable = VK_TRUE;
			blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
			blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
			blend_attachment.colorBlendOp = VK_BLEND_OP_ADD;
			blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
			blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
			blend_attachment.alphaBlendOp = VK_BLEND_OP_ADD;
		}

		VkPipelineColorBlendStateCreateInfo color_blend{ };
		color_blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		color_blend.attachmentCount = 1;
		color_blend.pAttachments = &blend_attachment;

		// Viewport and scissor are dynamic, so resizing needs no pipeline rebuild
		VkDynamicState dyn_states[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
		VkPipelineDynamicStateCreateInfo dynamic_state{ };
		dynamic_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
		dynamic_state.dynamicStateCount = 2;
		dynamic_state.pDynamicStates = dyn_states;

		VkGraphicsPipelineCreateInfo info{ };
		info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		info.stageCount = 2;
		info.pStages = stages;
		info.pVertexInputState = &vertex_input;
		info.pInputAssemblyState = &input_assembly;
		info.pViewportState = &viewport_state;
		info.pRasterizationState = &rasterizer;
		info.pMultisampleState = &multisampling;
		info.pColorBlendState = &color_blend;
		info.pDynamicState = &dynamic_state;
		info.layout = _layout;
		info.renderPass = render_pass;
		info.subpass = 0;

		const VkResult result = vkCreateGraphicsPipelines(device, cache, 1, &info, nullptr, &_pipeline);

		// The modules can be destroyed once the pipeline exists, whether or not creation succeeded.
		vkDestroyShaderModule(device, vert_module, nullptr);
		vkDestroyShaderModule(device, frag_module, nullptr);

		if (result != VK_SUCCESS) {
			destroy();
			throw vkException("failed to create graphics pipeline", result);
		}
	}

	Pipeline::~Pipeline() {
		destroy();
	}

	void Pipeline::bind(VkCommandBuffer cmd) const {
		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, _pipeline);
	}

	void Pipeline::destroy() {
		if (_pipeline != VK_NULL_HANDLE) {
			vkDestroyPipeline(_device, _pipeline, nullptr);
			_pipeline = VK_NULL_HANDLE;
		}

		// _layout is owned by the caller and is not destroyed here
	}
} // namespace roulette
