/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file game.hpp
 * @brief Game class declaration
 */

#ifndef GAME_HPP
#define GAME_HPP

#include "ChipLayout.hpp"       // ChipLayout
#include "SpriteController.hpp" // SpriteController
#include "TableLayout.hpp"      // TableLayout, Rect, Pocket
#include "WheelController.hpp"  // WheelController, WheelDefinition

#include <vulkan/vulkan.h>      // Vulkan API

#include <cstddef>              // std::size_t
#include <optional>             // std::optional
#include <vector>               // std::vector

namespace roulette {
	class Window;
	class VulkanRenderer;

	class Game {
	public:
		Game(Window& window, VulkanRenderer& renderer);

		/** @brief Destructor, releases all resources in dependency order */
		~Game();

		/** @brief Copy constructor disabled */
		Game(const Game&) = delete;

		/** @brief Copy assignment disabled */
		Game& operator=(const Game&) = delete;

		/** @brief Move constructor is disabled */
		Game(Game&&) = delete;

		/** @brief Move assignment is disabled */
		Game& operator=(Game&&) = delete;

		void UpdateFrame(VkExtent2D extent);

		/** @brief Starts a non-blocking wheel spin that lands on the requested number */
		void SpinWheel();

		/** @brief Selects wheel art and pocket layout, keeping the table layout in sync */
		void SetWheelDefinition(WheelDefinition definition);

		/** @brief Clears placed chips, drifts, and active table-chip interaction */
		void ClearChipBets();

		[[nodiscard]] inline TableLayout& GetTableLayout() noexcept;
		[[nodiscard]] inline const TableLayout& GetTableLayout() const noexcept;
		[[nodiscard]] inline WheelController& GetWheelController() noexcept;
		[[nodiscard]] inline const WheelController& GetWheelController() const noexcept;
		[[nodiscard]] inline ChipLayout& GetChipLayout() noexcept;
		[[nodiscard]] inline const ChipLayout& GetChipLayout() const noexcept;
		[[nodiscard]] inline const std::vector<Rect>& GetWagerBounds() const noexcept;
		[[nodiscard]] inline float GetChipDisplayHeight() const noexcept;
		[[nodiscard]] inline const std::optional<std::size_t>& GetDraggedChipIndex() const noexcept;
		[[nodiscard]] inline const std::optional<std::size_t>& GetDraggedPlacedChipIndex() const noexcept;
		[[nodiscard]] inline const std::optional<std::size_t>& GetSelectedChipIndex() const noexcept;
		[[nodiscard]] inline const Rect& GetDraggedChipBounds() const noexcept;

	private:
		/** @brief Applies a queued wheel change before recording the next frame */
		void ApplyPendingWheelDefinition();

		/**
		 * @brief Handles chip selection, placement and dragging, and updates wager hover
		 * @param extent Current framebuffer extent
		 */
		void UpdateChipDrag(VkExtent2D extent);

		/** @brief Releases all resources, safe to call more than once */
		void Destroy();

		/*
		 * Declared in dependency order, Destroy() releases them in reverse
		 */

	private:
		Window& _window;
		std::optional<WheelController> _wheel_controller;         ///< Renders and animates the roulette wheel
		std::optional<ChipLayout> _chip_layout;                   ///< Owns and arranges the denomination chips
		SpriteController _sprite_controller;                      ///< Handles clickable and draggable image targets
		TableLayout _table_layout;                                ///< Layout and cell data for the table
		std::vector<Rect> _wager_bounds;
		std::optional<std::size_t> _dragged_chip_index;           ///< Denomination of the temporary dragged copy
		std::optional<std::size_t> _dragged_placed_chip_index;    ///< Existing wager chip being moved
		std::optional<std::size_t> _selected_chip_index;          ///< Selected denomination shown raised and enlarged
		std::optional<WheelDefinition> _pending_wheel_definition; ///< Wheel change applied before recording the next frame
		std::optional<Pocket> _spin_result;                       ///< Pocket to highlight when the active spin completes
		bool _winning_highlight_active = false;                   ///< Whether the ball result is currently blinking on the table
		bool _wager_interaction_locked = false;                   ///< Whether chip dragging and wager hover are disabled during spin resolution
		Rect _dragged_chip_bounds{ };
		float _drag_anchor_x = 0.0F;                              ///< Cursor-to-chip-center offset in NDC
		float _drag_anchor_y = 0.0F;                              ///< Cursor-to-chip-center offset in NDC
		float _chip_display_height = 0.0F;
	};

	TableLayout& Game::GetTableLayout() noexcept {
		return _table_layout;
	}

	const TableLayout& Game::GetTableLayout() const noexcept {
		return _table_layout;
	}

	WheelController& Game::GetWheelController() noexcept {
		return *_wheel_controller;
	}

	const WheelController& Game::GetWheelController() const noexcept {
		return *_wheel_controller;
	}

	ChipLayout& Game::GetChipLayout() noexcept {
		return *_chip_layout;
	}

	const ChipLayout& Game::GetChipLayout() const noexcept {
		return *_chip_layout;
	}

	const std::vector<Rect>& Game::GetWagerBounds() const noexcept {
		return _wager_bounds;
	}

	float Game::GetChipDisplayHeight() const noexcept {
		return _chip_display_height;
	}

	const std::optional<std::size_t>& Game::GetDraggedChipIndex() const noexcept {
		return _dragged_chip_index;
	}

	const std::optional<std::size_t>& Game::GetDraggedPlacedChipIndex() const noexcept {
		return _dragged_placed_chip_index;
	}

	const std::optional<std::size_t>& Game::GetSelectedChipIndex() const noexcept {
		return _selected_chip_index;
	}

	const Rect& Game::GetDraggedChipBounds() const noexcept {
		return _dragged_chip_bounds;
	}
} // namespace roulette

#endif // GAME_HPP
