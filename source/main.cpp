/*
 * roulette - a roulette game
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

		window = new Window(300, 200, "Vulkan");
		window->Run();
		status = EXIT_SUCCESS;
	} catch (const std::runtime_error& re) {
		std::cerr << re.what() << std::endl;
	} catch (const vkException& ex) {
		std::cerr << ex.message() << std::endl;
	}

	delete window;
	glfwTerminate();
	return status;
}
