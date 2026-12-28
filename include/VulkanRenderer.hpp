/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file VulkanRenderer.hpp
 * @brief VulkanRenderer class declaration
 */

#ifndef VULKAN_RENDERER_HPP
#define VULKAN_RENDERER_HPP

#include "FontRenderer.hpp"   // FontRenderer
#include "FrameRenderer.hpp"  // FrameRenderer
#include "QuadMesh.hpp"       // QuadMesh
#include "SpritePipeline.hpp" // SpritePipeline
#include "TableRenderer.hpp"  // TableRenderer
#include "VulkanContext.hpp"  // VulkanContext
#include "pipeline.hpp"       // Pipeline
#include "swapchain.hpp"      // Swapchain

#include <vulkan/vulkan.h>    // Vulkan API

#include <optional>           // std::optional
#include <string>             // std::string

namespace roulette {
	class Game;
	class GuiRenderer;
	class Window;

	class VulkanRenderer {
	public:
		VulkanRenderer(Window& window, const std::string& application_name);

		/** @brief Destructor, releases all resources in dependency order */
		~VulkanRenderer();

		/** @brief Copy constructor disabled */
		VulkanRenderer(const VulkanRenderer&) = delete;

		/** @brief Copy assignment disabled */
		VulkanRenderer& operator=(const VulkanRenderer&) = delete;

		/** @brief Move constructor is disabled */
		VulkanRenderer(VulkanRenderer&&) = delete;

		/** @brief Move assignment is disabled */
		VulkanRenderer& operator=(VulkanRenderer&&) = delete;

		[[nodiscard]] bool RenderFrame(Game& game, GuiRenderer& gui_renderer);

		[[nodiscard]] VulkanContext& GetContext() noexcept {
			return *_context;
		}

		[[nodiscard]] SpritePipeline& GetSpritePipeline() noexcept {
			return *_sprite_pipeline;
		}

		[[nodiscard]] Swapchain& GetSwapchain() noexcept {
			return *_swapchain;
		}

	private:
		/**
		 * @brief Records table, text, image, and UI draw commands inside the render pass
		 * @param cmd Command buffer in recording state
		 * @param extent Swapchain extent
		 */
		void RecordFrame(Game& game, GuiRenderer& gui_renderer, VkCommandBuffer cmd, VkExtent2D extent);

		/**
		 * @brief Recreates the swapchain and dependent frame resources
		 * @param gui_renderer ImGui renderer instance
		 * @return false if the window was closed while waiting
		 */
		[[nodiscard]] bool RecreateSwapchain(GuiRenderer& gui_renderer);

		/** @brief Releases all resources, safe to call more than once */
		void Destroy();

		/*
		 * Declared in dependency order, Destroy() releases them in reverse
		 */

	private:
		Window& _window;
		std::optional<VulkanContext> _context;                    ///< Owning context
		std::optional<Swapchain> _swapchain;                      ///< Swapchain, destroy after image views and framebuffers
		std::optional<FrameRenderer> _frame_renderer;             ///< Drives per-frame acquire, record, submit and present, destroy before the swapchain
		std::optional<SpritePipeline> _sprite_pipeline;           ///< Shared image rendering resources
		std::optional<QuadMesh> _cell_mesh;                       ///< Shared unit quad used by the table renderer
		VkPipelineLayout _table_pipeline_layout = VK_NULL_HANDLE; ///< Push-constant layout used by the table pipeline
		std::optional<Pipeline> _table_pipeline;                  ///< Graphics pipeline used by the table renderer
		std::optional<TableRenderer> _table_renderer;             ///< Draws the table cells
		std::optional<FontRenderer> _font_renderer;               ///< Draws text labels using the SDF font atlas
	};
} // namespace roulette

#endif // VULKAN_RENDERER_HPP
