/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file main.cpp
 * @brief Program entry point
 */

#include "pch.hpp"         // Precompiled header

#include "application.hpp" // Applicaition
#include "exception.hpp"   // vkException
#include "log.hpp"         // log_warning

#if !TEST_DECOUPLE
	#include "window.hpp"
#endif

#ifndef GLFW_INCLUDE_VULKAN
	#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h> // GLFW API

#include <cstdlib>      // EXIT_FAILURE, EXIT_SUCCESS
#include <iostream>     // std::cerr, std::endl
#include <stdexcept>    // standard exceptions
#include <string>       // std::string

using namespace roulette;

int main(/* int argc, char* argv[] */) {
#if !TEST_DECOUPLE
	Application* app = nullptr;
	int status = EXIT_FAILURE;

	try {
		app = new Application("Lucky Zero Deluxe");
		app->Run();
		status = EXIT_SUCCESS;
	} catch (const vkException& ex) {
		std::cerr << ex.message() << std::endl;
	} catch (const std::runtime_error& ex) {
		std::cerr << ex.what() << std::endl;
	} catch (const std::invalid_argument& ex) {
		std::cerr << ex.what() << std::endl;
	} catch (const std::out_of_range& ex) {
		std::cerr << ex.what() << std::endl;
	} catch (const std::logic_error& ex) {
		std::cerr << ex.what() << std::endl;
	}

	delete app;
	return status;

#else
	Window* window = nullptr;
	int status = EXIT_FAILURE;

	try {
		if (glfwInit() != GLFW_TRUE) {
			const char* description;
			static_cast<void>(glfwGetError(&description));

			if (description) {
				throw std::runtime_error(std::string("Failed to init GLFW ") + description);
			}

			throw std::runtime_error("Failed to init GLFW");
		}

		window = new Window(Window::min_width, Window::min_height, "Lucky Zero Deluxe");
		window->Run();
		status = EXIT_SUCCESS;
	} catch (const vkException& ex) {
		std::cerr << ex.message() << std::endl;
	} catch (const std::runtime_error& ex) {
		std::cerr << ex.what() << std::endl;
	} catch (const std::invalid_argument& ex) {
		std::cerr << ex.what() << std::endl;
	} catch (const std::out_of_range& ex) {
		std::cerr << ex.what() << std::endl;
	} catch (const std::logic_error& ex) {
		std::cerr << ex.what() << std::endl;
	}

	delete window;
	glfwTerminate();
	return status;
#endif
}
