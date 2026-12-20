#include "ImageRender.hpp"
/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file ImageRenderer.cpp
 * @brief ImageRender class definition
 */

#include "pch.hpp"         // Precompiled header

#include "ImageRender.hpp" // Main header
#include "exception.hpp"   // vkException

namespace roulette {
	static std::vector<char> ReadSpirvFile(const std::string& path) {
		std::ifstream file(path, std::ios::ate | std::ios::binary);
		if (!file) {
			throw std::runtime_error("Failed to open shader file " + path);
		}
		std::vector<char> code(static_cast<size_t>(file.tellg()));
		file.seekg(0);
		file.read(code.data(), static_cast<std::streamsize>(code.size()));
		return code;
	}

	ImageRenderer::ImageRenderer(VkRenderPass render_pass, const Texture& texture) :
		_device(texture.device()),
		_texture(texture) {
		// Descriptor set layout: one combined image sampler for the fragment shader
		VkDescriptorSetLayoutBinding binding{ };
		binding.binding = 0;
		binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		binding.descriptorCount = 1;
		binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		VkDescriptorSetLayoutCreateInfo dslci{ };
		dslci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		dslci.bindingCount = 1;
		dslci.pBindings = &binding;
		VkResult result = vkCreateDescriptorSetLayout(_device, &dslci, nullptr, &_set_layout);
		if (result != VK_SUCCESS) {
			// Cleanup();
			throw vkException("Failed to create descriptor set layout", result);
		}

		// Pipeline layout: the quad position is passed as a push constant (NDC rect)
		VkPushConstantRange pcr{ };
		pcr.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
		pcr.offset = 0;
		pcr.size = sizeof(float) * 4;

		VkPipelineLayoutCreateInfo plci{ };
		plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		plci.setLayoutCount = 1;
		plci.pSetLayouts = &_set_layout;
		plci.pushConstantRangeCount = 1;
		plci.pPushConstantRanges = &pcr;
		result = vkCreatePipelineLayout(_device, &plci, nullptr, &_pipeline_layout);
		if (result != VK_SUCCESS) {
			// Cleanup();
			throw vkException("Failed to create pipeline layout", result);
		}

		// Descriptor pool and set
		VkDescriptorPoolSize pool_size{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 };
		VkDescriptorPoolCreateInfo dpci{ };
		dpci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		dpci.maxSets = 1;
		dpci.poolSizeCount = 1;
		dpci.pPoolSizes = &pool_size;
		result = vkCreateDescriptorPool(_device, &dpci, nullptr, &_pool);
		if (result != VK_SUCCESS) {
			// Cleanup();
			throw vkException("Failed to create texture descriptor pool", result);
		}

		VkDescriptorSetAllocateInfo dsai{ };
		dsai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		dsai.descriptorPool = _pool;
		dsai.descriptorSetCount = 1;
		dsai.pSetLayouts = &_set_layout;
		result = vkAllocateDescriptorSets(_device, &dsai, &_set);
		if (result != VK_SUCCESS) {
			// Cleanup();
			throw vkException("Failed to allocate descriptor set", result);
		}

		VkDescriptorImageInfo dii{ };
		dii.sampler = _texture.sampler();
		dii.imageView = _texture.view();
		dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		VkWriteDescriptorSet write{ };
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = _set;
		write.dstBinding = 0;
		write.descriptorCount = 1;
		write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		write.pImageInfo = &dii;
		vkUpdateDescriptorSets(_device, 1, &write, 0, nullptr);

		// Shaders, compiled to SPIR-V beforehand (see the notes below)
		const auto vert_code = ReadSpirvFile("shaders/texture.vert.spv");
		const auto frag_code = ReadSpirvFile("shaders/texture.frag.spv");

		VkShaderModuleCreateInfo smci{ };
		smci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		smci.codeSize = vert_code.size();
		smci.pCode = reinterpret_cast<const uint32_t*>(vert_code.data());
		VkShaderModule vert_module = VK_NULL_HANDLE;
		result = vkCreateShaderModule(_device, &smci, nullptr, &vert_module);
		if (result != VK_SUCCESS) {
			// Cleanup();
			throw vkException("Failed to create vertex shader module", result);
		}

		smci.codeSize = frag_code.size();
		smci.pCode = reinterpret_cast<const uint32_t*>(frag_code.data());
		VkShaderModule frag_module = VK_NULL_HANDLE;
		result = vkCreateShaderModule(_device, &smci, nullptr, &frag_module);
		if (result != VK_SUCCESS) {
			vkDestroyShaderModule(_device, vert_module, nullptr);
			// Cleanup();
			throw vkException("Failed to create fragment shader module", result);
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

		VkPipelineInputAssemblyStateCreateInfo input_assembly{ };
		input_assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		input_assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

		VkPipelineViewportStateCreateInfo viewport_state{ };
		viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewport_state.viewportCount = 1;
		viewport_state.scissorCount = 1;

		VkPipelineRasterizationStateCreateInfo raster{ };
		raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		raster.polygonMode = VK_POLYGON_MODE_FILL;
		raster.cullMode = VK_CULL_MODE_NONE;
		raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
		raster.lineWidth = 1.0F;

		VkPipelineMultisampleStateCreateInfo multisample{ };
		multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

		// Standard alpha blending so transparent PNG pixels show the background
		VkPipelineColorBlendAttachmentState blend_att{ };
		blend_att.blendEnable = VK_TRUE;
		blend_att.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
		blend_att.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		blend_att.colorBlendOp = VK_BLEND_OP_ADD;
		blend_att.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
		blend_att.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		blend_att.alphaBlendOp = VK_BLEND_OP_ADD;
		blend_att.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

		VkPipelineColorBlendStateCreateInfo blend{ };
		blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		blend.attachmentCount = 1;
		blend.pAttachments = &blend_att;

		// Viewport and scissor are dynamic, so resizing needs no pipeline rebuild
		VkDynamicState dyn_states[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
		VkPipelineDynamicStateCreateInfo dynamic{ };
		dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
		dynamic.dynamicStateCount = 2;
		dynamic.pDynamicStates = dyn_states;

		VkGraphicsPipelineCreateInfo gpci{ };
		gpci.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		gpci.stageCount = 2;
		gpci.pStages = stages;
		gpci.pVertexInputState = &vertex_input;
		gpci.pInputAssemblyState = &input_assembly;
		gpci.pViewportState = &viewport_state;
		gpci.pRasterizationState = &raster;
		gpci.pMultisampleState = &multisample;
		gpci.pColorBlendState = &blend;
		gpci.pDynamicState = &dynamic;
		gpci.layout = _pipeline_layout;
		gpci.renderPass = render_pass;
		gpci.subpass = 0;
		result = vkCreateGraphicsPipelines(_device, VK_NULL_HANDLE, 1, &gpci, nullptr, &_pipeline);

		// Shader modules are only needed while creating the pipeline
		vkDestroyShaderModule(_device, frag_module, nullptr);
		vkDestroyShaderModule(_device, vert_module, nullptr);

		if (result != VK_SUCCESS) {
			// Cleanup();
			throw vkException("Failed to create texture graphics pipeline", result);
		}
	}

	ImageRenderer::~ImageRenderer() {
		if (_pipeline != VK_NULL_HANDLE)
			vkDestroyPipeline(_device, _pipeline, nullptr);

		if (_pipeline_layout != VK_NULL_HANDLE)
			vkDestroyPipelineLayout(_device, _pipeline_layout, nullptr);

		if (_set_layout != VK_NULL_HANDLE)
			vkDestroyDescriptorSetLayout(_device, _set_layout, nullptr);

		// Freeing the pool also frees _set, so _set needs no separate call.
		if (_pool != VK_NULL_HANDLE)
			vkDestroyDescriptorPool(_device, _pool, nullptr);
	}

	void ImageRenderer::Record(VkCommandBuffer cmd, VkExtent2D extent) {
		// Texture size in pixels, scaled to NDC (-1..1 spans the full window).
		// Quad is centered on the origin.
		const float width = 2.0F * static_cast<float>(_texture.width()) / static_cast<float>(extent.width);
		const float height = 2.0F * static_cast<float>(_texture.height()) / static_cast<float>(extent.height);
		_ndc_width = width;
		_ndc_height = height;

		struct QuadPush {
			float rect[4]; // x0, y0, x1, y1 in NDC
		} push;

		// How far the image center can move before its edge reaches the NDC edge.
		// If the image is larger than the window, no movement is allowed.
		_max_offset_x = std::max(0.0F, 1.0F - width / 2.0F);
		_max_offset_y = std::max(0.0F, 1.0F - height / 2.0F);

		// The second clamp in Record handles window resizes. If the window shrinks,
		// the allowed range shrinks too, and the image is pulled back onto the surface on the next frame
		_offset_x = std::clamp(_offset_x, -_max_offset_x, _max_offset_x);
		_offset_y = std::clamp(_offset_y, -_max_offset_y, _max_offset_y);

		push.rect[0] = -width / 2.0F + _offset_x;
		push.rect[1] = -height / 2.0F + _offset_y;
		push.rect[2] = width / 2.0F + _offset_x;
		push.rect[3] = height / 2.0F + _offset_y;

		VkViewport viewport{ };
		viewport.x = 0.0F;
		viewport.y = 0.0F;
		viewport.width = static_cast<float>(extent.width);
		viewport.height = static_cast<float>(extent.height);
		viewport.minDepth = 0.0F;
		viewport.maxDepth = 1.0F;
		vkCmdSetViewport(cmd, 0, 1, &viewport);

		VkRect2D scissor{ };
		scissor.offset = { 0, 0 };
		scissor.extent = extent;
		vkCmdSetScissor(cmd, 0, 1, &scissor);

		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, _pipeline);
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, _pipeline_layout, 0, 1, &_set, 0, nullptr);

		vkCmdPushConstants(cmd, _pipeline_layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);

		vkCmdDraw(cmd, 6, 1, 0, 0);
	}

	void ImageRenderer::AddOffset(float dx_ndc, float dy_ndc) {
		_offset_x = std::clamp(_offset_x + dx_ndc, -_max_offset_x, _max_offset_x);
		_offset_y = std::clamp(_offset_y + dy_ndc, -_max_offset_y, _max_offset_y);
	}

	bool ImageRenderer::Contains(float x_ndc, float y_ndc) const {
		return std::abs(x_ndc - _offset_x) <= _ndc_width * 0.5F && std::abs(y_ndc - _offset_y) <= _ndc_height * 0.5F;
	}
} // namespace roulette
