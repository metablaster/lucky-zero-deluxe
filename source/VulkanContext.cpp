/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file VulkanContext.cpp
 * @brief VulkanContext class definition
 */

#include "pch.hpp"           // Precompiled header

#include "VulkanContext.hpp" // Main header

#include "exception.hpp"     // vkException
#include "version.hpp"       // Project version

#ifndef GLFW_INCLUDE_VULKAN
	#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>                   // GLFW API
#include <vulkan/vk_enum_string_helper.h> // string_VkResult

#include <cstddef>                        // std::size_t
#include <cstdint>                        // std::uint32_t
#include <cstring>                        // std::strcmp
#include <filesystem>                     // std::filesystem
#include <fstream>                        // std::ifstream, std::ofstream
#include <iostream>                       // std::cerr, std::endl
#include <iterator>                       // std::istreambuf_iterator
#include <optional>                       // std::optional
#include <set>                            // std::set
#include <source_location>                // std::source_location
#include <stdexcept>                      // std::runtime_error
#include <string>                         // std::string
#include <system_error>                   // std::error_code
#include <vector>                         // std::vector

namespace roulette {
	namespace {
#ifdef ROULETE_DEBUG
		constexpr bool vk_enable_validation = true;
#else
		constexpr bool vk_enable_validation = false;
#endif

		constexpr const char* vk_validation_layer = "VK_LAYER_KHRONOS_validation";
		constexpr const char* vk_pipeline_cache_path = "pipeline_cache.bin";

		const std::vector<const char*> vk_device_extensions = {
			VK_KHR_SWAPCHAIN_EXTENSION_NAME,
		};

		/**
		 * @brief Prints validation layer messages to stderr
		 */
		VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(
			VkDebugUtilsMessageSeverityFlagBitsEXT severity,
			[[maybe_unused]] VkDebugUtilsMessageTypeFlagsEXT type,
			const VkDebugUtilsMessengerCallbackDataEXT* data,
			[[maybe_unused]] void* user_data) {
			if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
				std::cerr << "[Vulkan] " << data->pMessage << std::endl;
			}

			return VK_FALSE;
		}

		/**
		 * @brief Checks whether the Khronos validation layer is installed
		 * @return true if vk_validation_layer is listed by the Vulkan loader
		 */
		bool IsValidationLayerAvailable() {
			std::uint32_t count = 0;
			vkEnumerateInstanceLayerProperties(&count, nullptr);

			std::vector<VkLayerProperties> layers(count);
			vkEnumerateInstanceLayerProperties(&count, layers.data());

			for (const auto& layer : layers) {
				if (std::strcmp(layer.layerName, vk_validation_layer) == 0) {
					return true;
				}
			}

			return false;
		}

		/**
		 * @brief Queue family indices found on a physical device
		 */
		struct QueueFamilies {
			std::optional<std::uint32_t> graphics;
			std::optional<std::uint32_t> present;

			bool complete() const {
				return graphics && present;
			}
		};

		/**
		 * @brief Finds graphics and present queue families for a physical device
		 * @param device Physical device to inspect
		 * @param surface Surface the present queue must support
		 * @return The discovered families, check complete() before use
		 */
		QueueFamilies FindQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface) {
			QueueFamilies result;

			std::uint32_t count = 0;
			vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);

			std::vector<VkQueueFamilyProperties> families(count);
			vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());

			for (std::uint32_t index = 0; index < count; ++index) {
				if (families[index].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
					result.graphics = index;
				}

				VkBool32 present_support = VK_FALSE;
				vkGetPhysicalDeviceSurfaceSupportKHR(device, index, surface, &present_support);

				if (present_support) {
					result.present = index;
				}

				if (result.complete()) {
					break;
				}
			}

			return result;
		}

		/**
		 * @brief Checks that a physical device supports every required device extension
		 * @param device Physical device to check
		 * @return true if all extensions in vk_device_extensions are available
		 */
		bool SupportsRequiredExtensions(VkPhysicalDevice device) {
			std::uint32_t count = 0;
			vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr);

			std::vector<VkExtensionProperties> available(count);
			vkEnumerateDeviceExtensionProperties(device, nullptr, &count, available.data());

			std::set<std::string> required(vk_device_extensions.begin(), vk_device_extensions.end());

			for (const auto& ext_prop : available) {
				required.erase(ext_prop.extensionName);
			}

			return required.empty();
		}

		/**
		 * @brief Reads a binary file into memory
		 * @param path File to read
		 * @return File contents, or an empty vector if the file does not exist
		 */
		std::vector<char> ReadFileIfExists(const char* path) {
			std::ifstream file(path, std::ios::binary);

			if (file.fail()) {
				return { };
			}
			return std::vector<char>(std::istreambuf_iterator<char>(file), { });
		}
	} // namespace

	VulkanContext::VulkanContext(GLFWwindow* window, const std::string& program_name) {
		try {
			CreateInstance(program_name);
			CreateWindowSurface(window);
			PickPhysicalDevice();
			CreateDevice();
			CreateAllocator();
			CreateCommandPool();
			CreatePipelineCache();
		} catch (const vkException&) {
			Destroy();
			throw;
		} catch (const std::runtime_error&) {
			Destroy();
			throw;
		}
	}

	VulkanContext::~VulkanContext() {
		Destroy();
	}

	void VulkanContext::CreateInstance(const std::string& program_name) {
		VkApplicationInfo app_info{ };
		app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		app_info.pApplicationName = program_name.c_str();
		app_info.applicationVersion = VK_MAKE_API_VERSION(MAJOR, MINOR, REVISION, PATCH);
		app_info.apiVersion = VK_API_VERSION_1_4;

		const bool use_validation = vk_enable_validation && IsValidationLayerAvailable();
		if (vk_enable_validation && !use_validation) {
			std::cerr << "[Vulkan] " << vk_validation_layer
					  << " not found, continuing without validation" << std::endl;
		}

		// Ask GLFW which instance extensions it needs (e.g. VK_KHR_surface, platform surface)
		std::uint32_t ext_count = 0;
		const char** glfw_exts = glfwGetRequiredInstanceExtensions(&ext_count);
		std::vector<const char*> extensions(glfw_exts, glfw_exts + ext_count);

		if (use_validation) {
			extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
		}

		VkInstanceCreateInfo inst_info{ };
		inst_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
		inst_info.pApplicationInfo = &app_info;
		inst_info.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size());
		inst_info.ppEnabledExtensionNames = extensions.data();

		// Declared at function scope so the pointers stay valid until vkCreateInstance returns
		VkDebugUtilsMessengerCreateInfoEXT debug_info{ };
		const char* layers[] = { vk_validation_layer };

		if (use_validation) {
			debug_info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
			debug_info.messageSeverity =
				VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
				VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
			debug_info.messageType =
				VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
				VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
				VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
			debug_info.pfnUserCallback = DebugCallback;

			inst_info.enabledLayerCount = 1;
			inst_info.ppEnabledLayerNames = layers;
			inst_info.pNext = &debug_info;
		}

		VkResult result = vkCreateInstance(&inst_info, nullptr, &_instance);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create Vulkan instance", result);
		}

		if (use_validation) {
			auto func = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
				vkGetInstanceProcAddr(_instance, "vkCreateDebugUtilsMessengerEXT"));

			if (func == nullptr) {
				throw std::runtime_error("Failed to obtain vkCreateDebugUtilsMessengerEXT function");
			} else {
				result = func(_instance, &debug_info, nullptr, &_debug_messenger);

				if (result != VK_SUCCESS) {
					throw vkException("Failed to create debug messenger", result);
				}
			}
		}
	}

	void VulkanContext::CreateWindowSurface(GLFWwindow* window) {
		// Create the surface that Vulkan will present to
		const VkResult result = glfwCreateWindowSurface(_instance, window, nullptr, &_surface);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create window surface", result);
		}
	}

	void VulkanContext::PickPhysicalDevice() {
		std::uint32_t dev_count = 0;
		VkResult result = vkEnumeratePhysicalDevices(_instance, &dev_count, nullptr);
		if (dev_count == 0) {
			throw vkException("No Vulkan-capable GPU found", result);
		}

		std::vector<VkPhysicalDevice> devices(dev_count);
		result = vkEnumeratePhysicalDevices(_instance, &dev_count, devices.data());
		if (result != VK_SUCCESS) {
			throw vkException("Failed to enumerate physical devices", result);
		}

		for (VkPhysicalDevice device : devices) {
			QueueFamilies families = FindQueueFamilies(device, _surface);

			if (families.complete() && SupportsRequiredExtensions(device)) {
				_physical_device = device;
				_graphics_queue_family = *families.graphics;
				_present_queue_family = *families.present;
				return;
			}
		}

		throw std::runtime_error("No suitable GPU found");
	}

	void VulkanContext::CreateDevice() {
		std::set<std::uint32_t> unique_families = { _graphics_queue_family, _present_queue_family };
		const float priority = 1.0F;

		std::vector<VkDeviceQueueCreateInfo> queue_infos;

		for (std::uint32_t family : unique_families) {
			VkDeviceQueueCreateInfo queue_info{ };
			queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
			queue_info.queueFamilyIndex = family;
			queue_info.queueCount = 1;
			queue_info.pQueuePriorities = &priority;
			queue_infos.push_back(queue_info);
		}

		VkDeviceCreateInfo create_info{ };
		create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
		create_info.queueCreateInfoCount = static_cast<std::uint32_t>(queue_infos.size());
		create_info.pQueueCreateInfos = queue_infos.data();
		create_info.enabledExtensionCount = static_cast<std::uint32_t>(vk_device_extensions.size());
		create_info.ppEnabledExtensionNames = vk_device_extensions.data();

		const VkResult result = vkCreateDevice(_physical_device, &create_info, nullptr, &_device);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create logical device", result);
		}

		vkGetDeviceQueue(_device, _graphics_queue_family, 0, &_graphics_queue);
		vkGetDeviceQueue(_device, _present_queue_family, 0, &_present_queue);
	}

	void VulkanContext::CreateAllocator() {
		VmaAllocatorCreateInfo info{ };
		info.physicalDevice = _physical_device;
		info.device = _device;
		info.instance = _instance;
		info.vulkanApiVersion = VK_API_VERSION_1_4;

		const VkResult result = vmaCreateAllocator(&info, &_allocator);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create VMA allocator", result);
		}
	}

	void VulkanContext::CreateCommandPool() {
		VkCommandPoolCreateInfo info{ };
		info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		info.queueFamilyIndex = _graphics_queue_family;

		const VkResult result = vkCreateCommandPool(_device, &info, nullptr, &_command_pool);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create command pool", result);
		}
	}

	void VulkanContext::CreatePipelineCache() {
		std::vector<char> initial_data = ReadFileIfExists(vk_pipeline_cache_path);

		VkPipelineCacheCreateInfo info{ };
		info.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
		info.initialDataSize = initial_data.size();
		info.pInitialData = initial_data.empty() ? nullptr : initial_data.data();

		VkResult result = vkCreatePipelineCache(_device, &info, nullptr, &_pipeline_cache);
		if (result != VK_SUCCESS) {
			// A stale or corrupt cache file is not fatal, start with an empty cache
			info.initialDataSize = 0;
			info.pInitialData = nullptr;

			result = vkCreatePipelineCache(_device, &info, nullptr, &_pipeline_cache);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to create pipeline cache", result);
			}
		}
	}

	void VulkanContext::SavePipelineCache() {
		if (_device == VK_NULL_HANDLE || _pipeline_cache == VK_NULL_HANDLE) {
			std::cerr << "Writing pipeline cache aborted, preconditions not met" << std::endl;
			return;
		}

		// Query the size first, then fetch the data
		std::size_t size = 0;
		VkResult result = vkGetPipelineCacheData(_device, _pipeline_cache, &size, nullptr);
		if (result != VK_SUCCESS || size == 0) {
			std::cerr << "Failed to retrieve pipeline cache size" << std::endl;
			return;
		}

		std::vector<char> data(size);
		// Require VK_SUCCESS: VK_INCOMPLETE means the blob is partial and must not be saved
		result = vkGetPipelineCacheData(_device, _pipeline_cache, &size, data.data());
		if (result != VK_SUCCESS) {
			std::cerr << "Failed to retrieve pipeline cache data" << std::endl;
			return;
		}

		// The driver may report fewer bytes than the initial query
		data.resize(size);

		const std::filesystem::path final_path = "pipeline_cache.bin";
		const std::filesystem::path temp_path = "pipeline_cache.bin.tmp";

		{
			std::ofstream file(temp_path, std::ios::binary | std::ios::trunc);
			if (file.fail()) {
				std::cerr << "Failed to open " << temp_path << " for writing" << std::endl;
				return;
			}

			file.write(data.data(), static_cast<std::streamsize>(data.size()));
			file.close(); // Flush errors are only reported here

			if (file.fail()) {
				std::cerr << "Failed to write temporary pipeline cache" << std::endl;
				std::error_code error_code;
				std::filesystem::remove(temp_path, error_code);
				return;
			}
		}

		// Replace the old cache only after the new one is fully written
		std::error_code error_code;
		std::filesystem::rename(temp_path, final_path, error_code);
		if (error_code) {
			std::cerr << "Failed to replace pipeline cache: " << error_code.message() << std::endl;
			std::filesystem::remove(temp_path, error_code);
		}
	}

	void VulkanContext::Destroy() {
		if (_device != VK_NULL_HANDLE) {
			const VkResult result = vkDeviceWaitIdle(_device);
			if (result != VK_SUCCESS) {
				std::cerr << "Failed to wait for device idle " << string_VkResult(result)
						  << " " << std::source_location::current().function_name() << std::endl;
			}

			if (_pipeline_cache != VK_NULL_HANDLE) {
				SavePipelineCache();
				vkDestroyPipelineCache(_device, _pipeline_cache, nullptr);
				_pipeline_cache = VK_NULL_HANDLE;
			}

			if (_command_pool != VK_NULL_HANDLE) {
				vkDestroyCommandPool(_device, _command_pool, nullptr);
				_command_pool = VK_NULL_HANDLE;
			}
		}

		// The allocator must be destroyed before the device it allocates from
		if (_allocator != VK_NULL_HANDLE) {
			vmaDestroyAllocator(_allocator);
			_allocator = VK_NULL_HANDLE;
		}

		if (_device != VK_NULL_HANDLE) {
			vkDestroyDevice(_device, nullptr);
			_device = VK_NULL_HANDLE;
		}

		if (_surface != VK_NULL_HANDLE) {
			vkDestroySurfaceKHR(_instance, _surface, nullptr);
			_surface = VK_NULL_HANDLE;
		}

		if (_debug_messenger != VK_NULL_HANDLE) {
			auto func = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
				vkGetInstanceProcAddr(_instance, "vkDestroyDebugUtilsMessengerEXT"));

			if (func == nullptr) {
				std::cerr << "Failed to obtain vkDestroyDebugUtilsMessengerEXT function" << std::endl;
			} else {
				func(_instance, _debug_messenger, nullptr);
				_debug_messenger = VK_NULL_HANDLE;
			}
		}

		if (_instance != VK_NULL_HANDLE) {
			// Also destroys VkPhysicalDevice and VkQueue
			vkDestroyInstance(_instance, nullptr);
			_instance = VK_NULL_HANDLE;
		}
	}
} // namespace roulette
