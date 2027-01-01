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

#include "FontDescriptor.hpp"   // FontDescriptor
#include "FontPipeline.hpp"     // FontPipeline
#include "FontRenderer.hpp"     // FontRenderer
#include "FrameRenderer.hpp"    // FrameRenderer
#include "QuadMesh.hpp"         // QuadMesh
#include "SpriteDescriptor.hpp" // SpriteDescriptor
#include "SpritePipeline.hpp"   // SpritePipeline
#include "TablePipeline.hpp"    // TablePipeline
#include "TableRenderer.hpp"    // TableRenderer
#include "VulkanContext.hpp"    // VulkanContext
#include "swapchain.hpp"        // Swapchain

#include <vulkan/vulkan.h>      // Vulkan API

#include <optional>             // std::optional
#include <string>               // std::string

namespace roulette {
	class Game;
	class GuiRenderer;
	class Window;

	/** @brief Renderer for the game's Vulkan graphics */
	class VulkanRenderer {
	public:
		/** @brief Default constructor is disabled */
		VulkanRenderer() = delete;

		VulkanRenderer(Window& window, const std::string& application_name);

		/** @brief Destructor, releases all resources in dependency order */
		~VulkanRenderer();

		/** @brief Copy constructor is disabled */
		VulkanRenderer(const VulkanRenderer&) = delete;

		/** @brief Copy assignment is disabled */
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

		[[nodiscard]] SpriteDescriptor& GetSpriteDescriptor() noexcept {
			return *_sprite_descriptor;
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

		/**
		 * @brief Creates a shared descriptor pool
		 *
		 * @param type Type of descriptor to create
		 */
		void CreateDescriptorPool(VkDescriptorType type);

		/** @brief Releases owned resources in reverse dependency order, safe to call more than once */
		void Destroy();

		/*
		 * Declared in dependency order, Destroy() releases owned members in reverse
		 */

	private:
		Window& _window;                                    ///< Window used for Vulkan surface and swapchain, not owned by VulkanRenderer
		std::optional<VulkanContext> _context;              ///< Owning context
		std::optional<Swapchain> _swapchain;                ///< Swapchain, destroy after image views and framebuffers

		VkDescriptorPool _descriptor_pool = VK_NULL_HANDLE; ///< Shared descriptor pool VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER
		std::optional<FontDescriptor> _font_descriptor;     ///< Font atlas descriptor, used by FontPipeline and FontRenderer
		std::optional<SpriteDescriptor> _sprite_descriptor; ///< Sprite descriptor, used by SpritePipeline and SpriteRenderer

		std::optional<FrameRenderer> _frame_renderer;       ///< Drives per-frame acquire, record, submit and present, destroy before the swapchain
		std::optional<QuadMesh> _quad_mesh;                 ///< Quad geometry drawn once per instance

		std::optional<FontPipeline> _font_pipeline;         ///< Graphics pipeline used for glyphs
		std::optional<SpritePipeline> _sprite_pipeline;     ///< Shared image rendering resources
		std::optional<TablePipeline> _table_pipeline;       ///< Graphics pipeline used by the table renderer

		std::optional<FontRenderer> _font_renderer;         ///< Draws text labels using the SDF font atlas
		std::optional<TableRenderer> _table_renderer;       ///< Draws the table cells
	};
} // namespace roulette

#endif // VULKAN_RENDERER_HPP
