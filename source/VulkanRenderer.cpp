/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file VulkanRenderer.cpp
 * @brief VulkanRenderer class definition
 */

#include "pch.hpp"                        // Precompiled header

#include "VulkanRenderer.hpp"             // Main header

#include "GuiRenderer.hpp"                // GuiRenderer
#include "exception.hpp"                  // vkException
#include "game.hpp"                       // Game
#include "window.hpp"                     // Window

#include <vulkan/vk_enum_string_helper.h> // string_VkResult

#include <source_location>                // std::source_location

namespace roulette {
	namespace {
		constexpr float selected_chip_scale = 1.08F; ///< Size multiplier for the selected palette chip
		constexpr float selected_chip_lift = 0.08F;  ///< Upward shift as a fraction of the chip height
	} // namespace

	VulkanRenderer::VulkanRenderer(Window& window, const std::string& application_name) :
		_window(window) {
		try {
			_context.emplace(window.GetHandle(), application_name);
			_swapchain.emplace(*_context, window.GetHandle());

			if (!_swapchain->WaitForFramebuffer()) {
				throw std::runtime_error("Window closed before it was shown");
			}

			CreateDescriptorPool(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
			_font_descriptor.emplace(_context->GetDevice(), _descriptor_pool);
			_sprite_descriptor.emplace(_context->GetDevice(), _descriptor_pool);

			_frame_renderer.emplace(*_context, *_swapchain);
			_quad_mesh.emplace(_context->GetAllocator());

			_font_pipeline.emplace(*_context, _swapchain->GetRenderPass(), *_font_descriptor);
			_sprite_pipeline.emplace(*_context, _swapchain->GetRenderPass(), *_sprite_descriptor);
			_table_pipeline.emplace(*_context, _swapchain->GetRenderPass());

			_font_renderer.emplace(*_context, *_font_descriptor, *_font_pipeline,
				"assets/fonts/Encode_Sans_Condensed/EncodeSansCondensed-Regular.ttf");
			_table_renderer.emplace(*_context, *_table_pipeline, *_quad_mesh, 50);
		} catch (...) {
			Destroy();
			throw;
		}
	}

	VulkanRenderer::~VulkanRenderer() {
		Destroy();
	}

	bool VulkanRenderer::RenderFrame(Game& game, GuiRenderer& gui_renderer) {
		const VkResult result = _frame_renderer->DrawFrame(
			[this, &game, &gui_renderer](VkCommandBuffer cmd, VkExtent2D extent) {
			RecordFrame(game, gui_renderer, cmd, extent);
		});

		const bool resized = _window.ConsumeFramebufferResized();
		const bool needs_recreate = result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || resized;
		return !needs_recreate || RecreateSwapchain(gui_renderer);
	}

	void VulkanRenderer::RecordFrame(Game& game, GuiRenderer& gui_renderer, VkCommandBuffer cmd, VkExtent2D extent) {
		game.UpdateFrame(extent);

		if (game.GetSelectedChipIndex()) {
			Sprite& selected_chip = game.GetChipLayout().GetSprite(*game.GetSelectedChipIndex());
			const Rect bounds = selected_chip.GetDisplayBounds(extent);
			const float chip_display_height = game.GetChipDisplayHeight();
			selected_chip.SetDisplayHeight(chip_display_height * selected_chip_scale);
			selected_chip.SetCenter(
				bounds.x + bounds.width * 0.5F, bounds.y + bounds.height * 0.5F - chip_display_height * selected_chip_lift, extent);
		}

		_table_renderer->UpdateInstances(game.GetTableLayout());
		_table_renderer->Record(cmd, extent);

		_font_renderer->BeginFrame();
		for (const TableCell& cell : game.GetTableLayout().GetCells()) {
			_font_renderer->AddText(cell.GetLabel(), cell.GetBounds(), 20.0F);
		}
		_font_renderer->Record(cmd, extent);

		game.GetWheelController().Record(cmd, extent);
		ChipLayout& chip_layout = game.GetChipLayout();
		chip_layout.Record(cmd, extent);
		chip_layout.RecordChips(
			cmd, extent, game.GetChipDisplayHeight(), game.GetWagerBounds(), game.GetModel(), game.GetDraggedPlacedChipIndex());

		if (game.GetDraggedPlacedChipIndex()) {
			// clang-format off
			chip_layout.GetSprite(game.GetModel().GetPlacedChipIndex(
				*game.GetDraggedPlacedChipIndex())).RecordAt(cmd, extent, game.GetDraggedChipBounds());
			// clang-format on
		} else if (game.GetDraggedChipIndex()) {
			chip_layout.GetSprite(*game.GetDraggedChipIndex()).RecordAt(cmd, extent, game.GetDraggedChipBounds());
		}

		gui_renderer.Render(cmd);
	}

	bool VulkanRenderer::RecreateSwapchain(GuiRenderer& gui_renderer) {
		// Swapchain::recreate() blocks while minimized but cannot notice a close request, so check first
		if (!_swapchain->WaitForFramebuffer()) {
			return false;
		}

		if (_swapchain->Recreate()) {
			gui_renderer.SetMinImageCount(_swapchain->GetImageCount());
			_frame_renderer->Recreate();
			return true;
		}

		return false;
	}

	void VulkanRenderer::CreateDescriptorPool(VkDescriptorType type) {
		// Maximum number of texture and font descriptor sets allocated by pipelines
		constexpr std::uint32_t max_sets = 256;

		VkDescriptorPoolSize pool_size{
			.type = type,
			.descriptorCount = max_sets
		};

		VkDescriptorPoolCreateInfo pool_info{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
			.pNext = nullptr,
			.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
			.maxSets = max_sets,
			.poolSizeCount = 1,
			.pPoolSizes = &pool_size,
		};

		const VkResult result = vkCreateDescriptorPool(_context->GetDevice(), &pool_info, nullptr, &_descriptor_pool);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create descriptor pool", result);
		}
	}

	void VulkanRenderer::Destroy() {
		VkDevice device = VK_NULL_HANDLE;

		if (_context.has_value()) {
			device = _context->GetDevice();

			// Must call vkDeviceWaitIdle to flush any pending operations before destroying resources
			const VkResult result = vkDeviceWaitIdle(device);
			if (result != VK_SUCCESS) {
				std::cerr << "Failed to wait for device idle " << string_VkResult(result)
						  << " " << std::source_location::current().function_name() << std::endl;
			}
		}

		// Reverse dependency order
		_table_renderer.reset();
		_font_renderer.reset();

		_table_pipeline.reset();
		_sprite_pipeline.reset();
		_font_pipeline.reset();

		_quad_mesh.reset();
		_frame_renderer.reset();

		// Pool destruction destroys all VkDescriptorSet's so it goes first
		if (device != VK_NULL_HANDLE && _descriptor_pool != VK_NULL_HANDLE) {
			vkDestroyDescriptorPool(device, _descriptor_pool, nullptr);
			_descriptor_pool = VK_NULL_HANDLE;
		}
		_sprite_descriptor.reset();
		_font_descriptor.reset();

		_swapchain.reset();
		_context.reset();
	}
} // namespace roulette
