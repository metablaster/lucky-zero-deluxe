/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file ImagePipeline.cpp
 * @brief Shared image rendering pipeline definition
 */

#include "pch.hpp"           // Precompiled header

#include "ImagePipeline.hpp" // Main header

#include "exception.hpp"     // vkException

#include <cstdint>           // std::uint32_t
#include <stdexcept>         // std::invalid_argument

namespace roulette {
	namespace {
		/** @brief Maximum number of texture descriptor sets allocated by this pipeline */
		constexpr std::uint32_t max_texture_sets = 512;
	}

	ImagePipeline::ImagePipeline(VkDevice device, VkRenderPass render_pass,
		VkPipelineCache pipeline_cache) :
		_device(device) {
		try {
			VkDescriptorSetLayoutBinding binding{ };
			binding.binding = 0;
			binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			binding.descriptorCount = 1;
			binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

			VkDescriptorSetLayoutCreateInfo set_layout_info{ };
			set_layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
			set_layout_info.bindingCount = 1;
			set_layout_info.pBindings = &binding;

			VkResult result = vkCreateDescriptorSetLayout(_device, &set_layout_info, nullptr, &_set_layout);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to create image descriptor set layout", result);
			}

			VkPushConstantRange push_constant{ };
			push_constant.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
			push_constant.offset = 0;
			push_constant.size = sizeof(float) * 6;

			VkPipelineLayoutCreateInfo pipeline_layout_info{ };
			pipeline_layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
			pipeline_layout_info.setLayoutCount = 1;
			pipeline_layout_info.pSetLayouts = &_set_layout;
			pipeline_layout_info.pushConstantRangeCount = 1;
			pipeline_layout_info.pPushConstantRanges = &push_constant;

			result = vkCreatePipelineLayout(_device, &pipeline_layout_info, nullptr, &_pipeline_layout);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to create image pipeline layout", result);
			}

			VkDescriptorPoolSize pool_size{
				VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, max_texture_sets
			};

			VkDescriptorPoolCreateInfo pool_info{ };
			pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
			pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
			pool_info.maxSets = max_texture_sets;
			pool_info.poolSizeCount = 1;
			pool_info.pPoolSizes = &pool_size;

			result = vkCreateDescriptorPool(_device, &pool_info, nullptr, &_descriptor_pool);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to create image descriptor pool", result);
			}

			PipelineConfig config;
			config.vertex_shader = "shaders/texture.vert.spv";
			config.fragment_shader = "shaders/texture.frag.spv";
			config.layout = _pipeline_layout;
			config.alpha_blending = true;
			_pipeline = std::make_unique<Pipeline>(
				_device, render_pass, pipeline_cache, config);
		} catch (...) {
			destroy();
			throw;
		}
	}

	ImagePipeline::~ImagePipeline() {
		destroy();
	}

	void ImagePipeline::Record(VkCommandBuffer cmd, VkExtent2D extent,
		VkDescriptorSet texture_set, const Rect& bounds, float rotation_radians) const {
		if (extent.width == 0 || extent.height == 0 || bounds.width <= 0.0F || bounds.height <= 0.0F) {
			return;
		}

		const float push_constants[6] = {
			2.0F * bounds.x / static_cast<float>(extent.width) - 1.0F,
			2.0F * bounds.y / static_cast<float>(extent.height) - 1.0F,
			2.0F * (bounds.x + bounds.width) / static_cast<float>(extent.width) - 1.0F,
			2.0F * (bounds.y + bounds.height) / static_cast<float>(extent.height) - 1.0F,
			rotation_radians,
			static_cast<float>(extent.width) / static_cast<float>(extent.height)
		};

		VkViewport viewport{ };
		viewport.width = static_cast<float>(extent.width);
		viewport.height = static_cast<float>(extent.height);
		viewport.minDepth = 0.0F;
		viewport.maxDepth = 1.0F;
		vkCmdSetViewport(cmd, 0, 1, &viewport);

		VkRect2D scissor{ };
		scissor.extent = extent;
		vkCmdSetScissor(cmd, 0, 1, &scissor);

		_pipeline->bind(cmd);
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
			_pipeline_layout, 0, 1, &texture_set, 0, nullptr);
		vkCmdPushConstants(cmd, _pipeline_layout, VK_SHADER_STAGE_VERTEX_BIT,
			0, sizeof(push_constants), push_constants);
		vkCmdDraw(cmd, 6, 1, 0, 0);
	}

	VkDescriptorSet ImagePipeline::CreateTextureSet(const Texture& texture) {
		if (texture.GetDevice() != _device) {
			throw std::invalid_argument("Image sprite texture belongs to a different Vulkan device");
		}

		VkDescriptorSetAllocateInfo allocate_info{ };
		allocate_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		allocate_info.descriptorPool = _descriptor_pool;
		allocate_info.descriptorSetCount = 1;
		allocate_info.pSetLayouts = &_set_layout;

		VkDescriptorSet set = VK_NULL_HANDLE;
		const VkResult result = vkAllocateDescriptorSets(_device, &allocate_info, &set);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to allocate image texture descriptor set", result);
		}

		VkDescriptorImageInfo image_info{ };
		image_info.sampler = texture.GetSampler();
		image_info.imageView = texture.GetView();
		image_info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		VkWriteDescriptorSet write{ };
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = set;
		write.dstBinding = 0;
		write.descriptorCount = 1;
		write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		write.pImageInfo = &image_info;
		vkUpdateDescriptorSets(_device, 1, &write, 0, nullptr);
		return set;
	}

	VkResult ImagePipeline::FreeTextureSet(VkDescriptorSet texture_set) noexcept {
		return vkFreeDescriptorSets(_device, _descriptor_pool, 1, &texture_set);
	}

	void ImagePipeline::destroy() noexcept {
		_pipeline.reset();

		if (_descriptor_pool != VK_NULL_HANDLE) {
			vkDestroyDescriptorPool(_device, _descriptor_pool, nullptr);
			_descriptor_pool = VK_NULL_HANDLE;
		}
		if (_pipeline_layout != VK_NULL_HANDLE) {
			vkDestroyPipelineLayout(_device, _pipeline_layout, nullptr);
			_pipeline_layout = VK_NULL_HANDLE;
		}
		if (_set_layout != VK_NULL_HANDLE) {
			vkDestroyDescriptorSetLayout(_device, _set_layout, nullptr);
			_set_layout = VK_NULL_HANDLE;
		}
	}
} // namespace roulette
