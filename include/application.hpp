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
 * High level overview of the code structure
 *
 * App
 *	- Window						(GLFW window, input state, framebuffer size, resize flag)
 *	- VulkanContext					(instance, surface, physical/logical device, queues, allocator)
 *	- VulkanRenderer				(frame orchestration: acquire, record, submit, present)
 *		- Swapchain					(images, views, framebuffers; recreated on resize)
 *		- ResourceManager/Assets	(Textures, sprite atlas, shared samplers, ImageController)
 *		- Pipeline(s)				(sprites, chips, table, font)
 *		- FontRenderer				(text rendering on table cells; name pending)
 *		- GuiRenderer				(ImGui init, NewFrame, draw data recorded last in the same pass)
 *	- Game							(Phase state machine, request queue, validates actions, resolves bets, pays out)
 *		- GameModel					(Player bankroll in integer units, BetBoard, phase, last result, RNG)
 *		- WheelController			(Wheel and ball animation; spinTo(result); reports when the spin finishes)
 *		- Layouts					(TableLayout, ChipLayout, read state and push requests only)
 */

#ifndef APPLICATION_HPP
#define APPLICATION_HPP

#include <memory> // std::unique_ptr
#include <string> // std::string

namespace roulette {
	class Window;
	class VulkanRenderer;
	class Game;
	class GuiRenderer;

	class Application {
	public:
		/**
		 * @brief Creates the window and all Vulkan and UI state
		 * @param width Initial client width in pixels
		 * @param height Initial client height in pixels
		 * @param title Window title
		 * @throw std::invalid_argument if chip or wheel animation settings are invalid
		 * @throw std::runtime_error or vkException on initialization failure
		 */
		Application(const std::string& name);

		/** @brief Destructor, releases all resources in dependency order */
		~Application();

		/** @brief Copy constructor disabled */
		Application(const Application&) = delete;

		/** @brief Copy assignment disabled */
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
		/** @brief Releases all resources, safe to call more than once */
		void Destroy();

		/*
		 * Declared in construction order, Destroy() releases them in reverse
		 */

	private:
		std::unique_ptr<Window> _window;
		std::unique_ptr<VulkanRenderer> _vulkan_renderer;
		std::unique_ptr<Game> _game;
		std::unique_ptr<GuiRenderer> _gui_renderer;
		bool _glfw_initialized = false;
	};
} // namespace roulette

#endif // APPLICATION_HPP
