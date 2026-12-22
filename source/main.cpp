/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file main.cpp
 * @brief Program entry point
 */

#include "pch.hpp"       // Precompiled header

#include "exception.hpp" // vkException
#include "log.hpp"       // log_warning
#include "window.hpp"    // Window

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

		constexpr int width = 500;
		constexpr int height = 300;

		window = new Window(width, height, "Lucky Zero Deluxe");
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
}
