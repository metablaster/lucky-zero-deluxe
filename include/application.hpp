/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file application.hpp
 * @brief Application class declaration
 *
 * High level overview of the code hierarchy, indicating who owns/does what (or should do)
 *
 * Application						(Top level class, runs the main loop)
 *	- Window						(GLFW window, input state, framebuffer size/resize)
 *	- VulkanRenderer (class)		(Vulkan rendering on window surface, various shared resources)
 *		- VulkanContext	(class)		(Instance, surface, physical/logical device, queues, allocator)
 *		- Swapchain	(class)			(Images, views, framebuffers, recreated on resize)
 *		- Descriptors				(FontDescriptor, SpriteDescriptor)
 *		- FrameRenderer	(class)		(Frame rendering, consider coupling into VulkanRenderer)
 *		- Pipelines					(FontPipeline, SpritePipeline, Tableipeline)
 *		- Renderers					(FontRenderer, TableRenderer)
 *		- Resources					(Texture, Sprite, SpriteController)
 *	- Helpers						(AllocatedBuffer, Color, vkException, Log)
 *	- GuiRenderer (class)			(ImGui init, NewFrame, draw data recorded last in the same pass)
 *	- Game							(Phase state machine, request queue, validates actions, resolves bets, pays out)
 *		- GameModel (class)			(Player bankroll in integer units, placed bets, phase, last result, RNG)
 *		- WheelController (class)	(Wheel and ball animation, SpinWheel, reports when the spin finishes)
 *		- Layouts					(TableLayout, ChipLayout, read state and push requests only)
 *		- Audio playback			(music, sound effects)
 */

#ifndef APPLICATION_HPP
#define APPLICATION_HPP

#include <memory> // std::unique_ptr
#include <string> // std::string

struct ma_engine;

namespace roulette {
	class Window;
	class VulkanRenderer;
	class Game;
	class GuiRenderer;

	/**
	 * @brief Top level application class that owns the window, Vulkan renderer, and game state
	 */
	class Application {
	public:
		/** @brief Default constructor is disabled */
		Application() = delete;

		/**
		 * @brief Creates the window and all Vulkan and UI state
		 * @param name Application name and indirectly window title
		 * @throw std::invalid_argument if chip or wheel animation settings are invalid
		 * @throw std::runtime_error or vkException on initialization failure
		 */
		Application(const std::string& name);

		/** @brief Destructor, releases all resources in dependency order */
		~Application();

		/** @brief Copy constructor is disabled */
		Application(const Application&) = delete;

		/** @brief Copy assignment is disabled */
		Application& operator=(const Application&) = delete;

		/** @brief Move constructor is disabled */
		Application(Application&&) = delete;

		/** @brief Move assignment is disabled */
		Application& operator=(Application&&) = delete;

		/**
		 * @brief Runs the main loop until the window is closed
		 * @throw vkException on unrecoverable Vulkan failure
		 */
		void Run();

	private:
		/** @brief Releases owned resources in reverse dependency order, safe to call more than once */
		void Destroy();

		/*
		 * Declared in dependency order, Destroy() releases owned members in reverse
		 */

	private:
		bool _glfw_initialized = false;                   ///< Status about whether GLFW was initilized
		ma_engine _audio_engine;                          ///< Miniaudio engine

		std::unique_ptr<Window> _window;                  ///< Owning GLFW window
		std::unique_ptr<VulkanRenderer> _vulkan_renderer; ///< Owning Vulkan renderer
		std::unique_ptr<Game> _game;                      ///< Owning game state
		std::unique_ptr<GuiRenderer> _gui_renderer;       ///< Owning ImGui renderer
	};
} // namespace roulette

#endif // APPLICATION_HPP
