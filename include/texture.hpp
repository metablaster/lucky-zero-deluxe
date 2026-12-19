/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file texture.hpp
 * @brief Texture class declaration
 */

#ifndef TEXTURE_HPP
#define TEXTURE_HPP

#include "dynamic.hpp" // ROULETTE_EXPORT

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h> // GLFWwindow

#include <string>

namespace roulette {
	class ROULETTE_EXPORT Texture {
	public:
		Texture(VkPhysicalDevice phy_device, VkDevice device,
			VkCommandPool pool, VkQueue queue, const std::string& path);
		~Texture();
		Texture(const Texture&) = delete;
		Texture& operator=(const Texture&) = delete;

		VkImageView view() const {
			return _view;
		}

		VkSampler sampler() const {
			return _sampler;
		}

		uint32_t width() const {
			return _width;
		}

		uint32_t height() const {
			return _height;
		}

		VkDevice device() const {
			return _device;
		}

	private:
		void CreateBuffer(VkPhysicalDevice phy_device, VkDeviceSize size, VkBufferUsageFlags usage,
			VkMemoryPropertyFlags props, VkBuffer& buffer, VkDeviceMemory& memory);
		uint32_t FindMemoryType(
			VkPhysicalDevice phy_device, uint32_t type_filter, VkMemoryPropertyFlags props);

		VkDevice _device;
		VkImage _image = VK_NULL_HANDLE;
		VkDeviceMemory _memory = VK_NULL_HANDLE;
		VkImageView _view = VK_NULL_HANDLE;
		VkSampler _sampler = VK_NULL_HANDLE;
		uint32_t _width = 0, _height = 0;
	};
} // namespace roulette

#endif // TEXTURE_HPP
