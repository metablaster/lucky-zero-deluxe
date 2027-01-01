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
#include "GameModel.hpp"        // GameModel
#include "SpriteController.hpp" // SpriteController
#include "TableLayout.hpp"      // TableLayout, Rect, Pocket
#include "WheelController.hpp"  // WheelController, WheelDefinition

#include <imgui.h>              // ImVec2
#include <vulkan/vulkan.h>      // Vulkan API

#include <chrono>               // std::chrono::steady_clock
#include <cstddef>              // std::size_t
#include <filesystem>           // std::filesystem::path
#include <optional>             // std::optional
#include <vector>               // std::vector

struct ma_engine;

namespace roulette {
	class Window;
	class VulkanRenderer;

	/**
	 * @brief Ochestrates the game state, table layout, wheel, spin history, and chips
	 *
	 * Game is the main entry point for the game logic.
	 * It manages the table layout, wheel, chips, and spin history.
	 * It also handles user input and updates the game state accordingly.
	 * Audio is also managed by the Game class, which uses the miniaudio engine to play sounds.
	 */
	class Game {
	public:
		/** @brief Audio configuration settings */
		struct AudioSettings {
			bool use_male_narator = false; ///< If true male narator is used, female otherwise
		} audio_settings;

		/** @brief Default constructor is disabled */
		Game() = delete;

		/**
		 * @brief Creates a new game instance with the given window, renderer, and audio engine
		 *
		 * @param window Reference to the window instance
		 * @param renderer Reference to the Vulkan renderer instance
		 * @param audio_engine Reference to the miniaudio engine instance
		 */
		Game(Window& window, VulkanRenderer& renderer, ma_engine& audio_engine);

		/** @brief Game destructor */
		~Game() = default;

		/** @brief Copy constructor is disabled */
		Game(const Game&) = delete;

		/** @brief Copy assignment is disabled */
		Game& operator=(const Game&) = delete;

		/** @brief Move constructor is disabled */
		Game(Game&&) = delete;

		/** @brief Move assignment is disabled */
		Game& operator=(Game&&) = delete;

		/** @brief Returns whether spinning is allowed */
		bool IsSpinEnabled() const noexcept;

		/** @brief Returns whether bet undo is allowed */
		bool IsUndoEnabled() const noexcept;

		/** @brief Returns whether bet redo is allowed */
		bool IsRedoEnabled() const noexcept;

		/** @brief Returns whether re-bet is allowed */
		bool IsRebetEnabled() const noexcept;

		/** @brief Returns whether clear all bets is allowed */
		bool IsClearEnabled() const noexcept;

		/** @brief Starts a non-blocking wheel spin that lands on the requested number */
		void SpinWheel();

		/** @brief Removes previously placed bet */
		void UndoBet();

		/** @brief Places previously removed bet */
		void RedoBet();

		/**
		 * @brief Re-bets all bets placed in previous round
		 *
		 * Existing wagers are returned first, and the previous bets drift back
		 * onto the table after those return animations finish.
		 * @return false if not enough bankroll, true if successful
		 */
		bool Rebet();

		/** @brief Clears wagers with return drifts and resets undo/redo history */
		void ClearBets();

		/** @brief Sets the table layout configuration */
		void SetTableLayout(LayoutConfig config);

		/** @brief Selects wheel art and pocket layout, keeping the table layout in sync */
		void SetWheelDefinition(WheelDefinition definition);

		/**
		 * @brief Callback for when chips get dragged or moved to bet spot
		 *
		 * @param chip_index Palette chip index
		 * @param bet_index Index into the target wager bounds
		 * @return true if placement should be allowed, false otherwise
		 */
		[[nodiscard]] bool OnPlaceRequested(std::size_t chip_index, std::size_t bet_index);

		/**
		 * @brief Callback for when chips get removed from bet spot
		 *
		 * @param chip_index Palette chip index
		 * @param bet_index Index into the target wager bounds
		 * @param chip_id Unique chip ID
		 */
		void OnRemoveRequested(std::size_t chip_index, std::size_t bet_index, std::size_t chip_id);

		/**
		 * @brief Callback for when chips get moved from one bet spot to another
		 *
		 * @param bet The chip being moved
		 * @param to_index Index into the target wager bounds
		 * @return true if move should be allowed, false otherwise
		 */
		[[nodiscard]] bool OnMoveRequested(const Bet& bet, std::size_t to_index);

		/**
		 * @brief Checks whether a chip can be placed on a bet spot
		 *
		 * @param chip_index Palette chip index
		 * @param to_index Index into the target wager bounds
		 * @return true if the chip can be placed, false if limit would be exceeded
		 * 		   or if the chip is already placed there
		 */
		[[nodiscard]] bool CanPlaceChip(std::size_t chip_index, std::size_t to_index);

		/**
		 * @brief Gets the framebuffer bounds of a placed chip
		 *
		 * @param chip_index Index into the placed chips in game model
		 * @param display_height Height of a chip in framebuffer pixels
		 * @param wager_bounds Hit bounds for current wager spots
		 * @return Rect in framebuffer pixels of the placed chip
		 */
		[[nodiscard]] Rect GetPlacedChipBounds(std::size_t chip_index,
			float display_height, const std::vector<Rect>& wager_bounds) const;

		/**
		 * @brief Updates the game state and animations for the next frame
		 *
		 * @param extent Current framebuffer dimensions
		 */
		void UpdateFrame(VkExtent2D extent);

		[[nodiscard]] TableLayout& GetTableLayout() noexcept {
			return _table_layout;
		}

		[[nodiscard]] const TableLayout& GetTableLayout() const noexcept {
			return _table_layout;
		}

		[[nodiscard]] WheelController& GetWheelController() noexcept {
			return *_wheel_controller;
		}

		[[nodiscard]] const WheelController& GetWheelController() const noexcept {
			return *_wheel_controller;
		}

		[[nodiscard]] ChipLayout& GetChipLayout() noexcept {
			return *_chip_layout;
		}

		[[nodiscard]] const ChipLayout& GetChipLayout() const noexcept {
			return *_chip_layout;
		}

		[[nodiscard]] const std::vector<Rect>& GetWagerBounds() const noexcept {
			return _wager_bounds;
		}

		[[nodiscard]] float GetChipDisplayHeight() const noexcept {
			return _chip_display_height;
		}

		[[nodiscard]] const std::optional<std::size_t>& GetDraggedChipIndex() const noexcept {
			return _dragged_chip_index;
		}

		[[nodiscard]] const std::optional<std::size_t>& GetDraggedPlacedChipIndex() const noexcept {
			return _dragged_placed_chip_index;
		}

		[[nodiscard]] const std::optional<std::size_t>& GetSelectedChipIndex() const noexcept {
			return _selected_chip_index;
		}

		[[nodiscard]] const Rect& GetDraggedChipBounds() const noexcept {
			return _dragged_chip_bounds;
		}

		/** @brief Returns game model */
		[[nodiscard]] const GameModel& GetModel() const noexcept {
			return _model;
		}

		/** @brief Type alias for the tooltip clock */
		using TooltipClock = std::chrono::steady_clock;

		/** @brief Returns table limit hit tooltip data */
		[[nodiscard]] auto& GetLimitTooltip() {
			return _limit_tooltip_info;
		}

		/** @brief Returns table limit hit tooltip timer */
		[[nodiscard]] TooltipClock::time_point GetLimitTooltipTimeout() const {
			return _limit_tooltip_expiry;
		}

		/** @brief Returns the winnings from the last spin inclding winning bets */
		[[nodiscard]] std::size_t GetLastSpinWinnings() const noexcept {
			return _last_spin_wining_bets + _last_net_winnings;
		}

		/** @brief Returns the winnings from the last spin as a string */
		[[nodiscard]] std::string GetLastSpinWinningsString() const {
			return std::to_string(GetLastSpinWinnings()) + " (+" + std::to_string(_last_net_winnings) + ")";;
		}

		/** @brief Returns the losses from the last spin */
		[[nodiscard]] std::size_t GetLastSpinLoses() const noexcept {
			return _last_spin_loses;
		}

		/** @brief Returns the losses from the last spin as a string */
		[[nodiscard]] std::string GetLastSpinLosesString() const {
			return std::to_string(_last_spin_loses);
		}

	private:
		/** @brief Applies a queued table layout change before recording the next frame */
		void ApplyPendingTableLayout();

		/** @brief Applies a queued wheel change before recording the next frame */
		void ApplyPendingWheelDefinition();

		/** @brief Resets interaction and animations variables*/
		void ResetInteractionAndAnimations();

		/**
		 * @brief Handles chip selection, placement and dragging, and updates wager hover
		 * @param extent Current framebuffer extent
		 */
		void UpdateChipDrag(VkExtent2D extent);

		/**
		 * @brief Drifts a placed chip back to the palette
		 *
		 * @param bet The chip being drifted back to the palette
		 */
		void DriftPlacedChipToPalette(const Bet& bet);

		/**
		 * @brief Drifts a palette chip to a wager spot
		 *
		 * @param bet The chip being drifted to the wager spot
		 */
		void DriftPaletteChipToWager(const Bet& bet);

		/**
		 * @brief Moves a chip on the table with drift animation from one wager spot to another
		 *
		 * @param bet The chip being moved
		 * @param to_index Index into the spot to move the chip to
		 */
		void MoveChipOnTable(const Bet& bet, std::size_t to_index);

		/**
		 * @brief Play sound for spin result
		 *
		 * @param pocket spin result
		 */
		void PlaySpinResult(Pocket pocket);

		/**
		 * @brief Play sound when the wheel is spinned
		 */
		void PlaySpinSound();

		/**
		 * @brief Play sound when a chip is selected
		 */
		void PlayChipSelected();

		/** @brief Play sound when chip is placed */
		void PlayChipPlaced();

		/** @brief Play sound when chips are won */
		void PlayChipsWin();

		/**
		 * @brief Play audio file
		 *
		 * @param path Relative path to audio file
		 */
		void PlaySound(std::filesystem::path path);

	private:
		Window& _window;                                                   ///< Borrowed window
		ma_engine& _audio_engine;                                          ///< Borrowed audio
		GameModel _model;                                                  ///< Game state
		TableLayout _table_layout;                                         ///< Layout and cell data for the table
		SpriteController _sprite_controller;                               ///< Handles clickable and draggable image targets

		std::optional<WheelController> _wheel_controller;                  ///< Renders and animates the roulette wheel
		std::optional<ChipLayout> _chip_layout;                            ///< Owns and arranges inexed chips

		std::vector<Rect> _wager_bounds;                                   ///< Hit regions of bet spots
		std::optional<std::size_t> _dragged_chip_index;                    ///< Chip index of the temporary dragged copy
		std::optional<std::size_t> _dragged_placed_chip_index;             ///< Existing wager chip being moved
		std::optional<std::size_t> _selected_chip_index;                   ///< Selected chip index shown raised and enlarged
		std::optional<WheelDefinition> _pending_wheel_definition;          ///< Wheel change applied before recording the next frame
		std::optional<LayoutConfig> _pending_table_layout;                 ///< Table layout applied before recording the next frame
		std::optional<Pocket> _spin_result;                                ///< Pocket to highlight when the active spin completes
		std::vector<Bet> _pending_rebet_bets;                              ///< Previous-round wagers waiting for current drifts to finish

		bool _winning_highlight_active = false;                            ///< Whether the ball result is currently blinking on the table
		bool _wager_interaction_locked = false;                            ///< Whether chip dragging and wager hover are disabled during spin resolution
		Rect _dragged_chip_bounds{ };                                      ///< Bounds of the dragged chip in framebuffer coordinates
		float _drag_anchor_x = 0.0F;                                       ///< Cursor-to-chip-center offset in NDC
		float _drag_anchor_y = 0.0F;                                       ///< Cursor-to-chip-center offset in NDC
		float _chip_display_height = 0.0F;                                 ///< Height of the chip display area in framebuffer coordinates, used to scale chips and wagers

		TooltipClock::time_point _limit_tooltip_expiry;                    ///< Table limit hit tooltip timer
		std::optional<std::pair<ImVec2, std::string>> _limit_tooltip_info; ///< Table limit hit tooltip data
		static constexpr auto _tooltip_duration = std::chrono::seconds(3); ///< Table limit hit tooltip duration

		VkExtent2D _frame_extent{ 0, 0 };                                  ///< Extent of the last frame, used by undo and redo drifts
		bool _replaying_history = false;                                   ///< True while game-controlled chip changes suppress new history entries

		std::size_t _last_spin_loses = 0;                                  ///< Losses from the last spin
		std::size_t _last_net_winnings = 0;                                ///< Net winnings from the last spin
		std::size_t _last_spin_wining_bets = 0;                            ///< Total value of winning bets from the last spin
	};
} // namespace roulette

#endif // GAME_HPP
