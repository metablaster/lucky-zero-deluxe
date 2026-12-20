/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file VulkanContext.cpp
 * @brief VulkanContext class definition
 */

#include "pch.hpp"           // Precompiled header

#include "VulkanContext.hpp" // Main header

namespace roulette {
	namespace {
#ifdef ROULETE_NDEBUG
		constexpr bool kEnableValidation = false;
#else
		constexpr bool kEnableValidation = true;
#endif

		constexpr const char* kValidationLayer = "VK_LAYER_KHRONOS_validation";
		constexpr const char* kPipelineCachePath = "pipeline_cache.bin";

		const std::vector<const char*> kDeviceExtensions = {
			VK_KHR_SWAPCHAIN_EXTENSION_NAME,
		};

		/**
		 * @brief Prints validation layer messages to stderr.
		 */
		VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
			VkDebugUtilsMessageSeverityFlagBitsEXT severity,
			VkDebugUtilsMessageTypeFlagsEXT /*type*/,
			const VkDebugUtilsMessengerCallbackDataEXT* data,
			void* /*userData*/) {
			if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
				std::cerr << "[Vulkan] " << data->pMessage << std::endl;
			}
			return VK_FALSE;
		}

		/**
		 * @brief Queue family indices found on a physical device.
		 */
		struct QueueFamilies {
			std::optional<uint32_t> graphics;
			std::optional<uint32_t> present;

			bool complete() const {
				return graphics && present;
			}
		};

		/**
		 * @brief Finds graphics and present queue families for a physical device.
		 * @param device Physical device to inspect.
		 * @param surface Surface the present queue must support.
		 * @return The discovered families. Check complete() before use.
		 */
		QueueFamilies findQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface) {
			QueueFamilies result;

			uint32_t count = 0;
			vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
			std::vector<VkQueueFamilyProperties> families(count);
			vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());

			for (uint32_t i = 0; i < count; ++i) {
				if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
					result.graphics = i;
				}

				VkBool32 presentSupport = VK_FALSE;
				vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentSupport);
				if (presentSupport) {
					result.present = i;
				}

				if (result.complete()) {
					break;
				}
			}
			return result;
		}

		/**
		 * @brief Checks that a physical device supports every required device extension.
		 * @param device Physical device to check.
		 * @return True if all extensions in kDeviceExtensions are available.
		 */
		bool supportsRequiredExtensions(VkPhysicalDevice device) {
			uint32_t count = 0;
			vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr);
			std::vector<VkExtensionProperties> available(count);
			vkEnumerateDeviceExtensionProperties(device, nullptr, &count, available.data());

			std::set<std::string> required(kDeviceExtensions.begin(), kDeviceExtensions.end());
			for (const auto& ext : available) {
				required.erase(ext.extensionName);
			}
			return required.empty();
		}

		/**
		 * @brief Reads a binary file into memory.
		 * @param path File to read.
		 * @return File contents, or an empty vector if the file does not exist.
		 */
		std::vector<char> readFileIfExists(const char* path) {
			std::ifstream file(path, std::ios::binary);
			if (!file) {
				return { };
			}
			return std::vector<char>(std::istreambuf_iterator<char>(file), { });
		}
	} // namespace

	VulkanContext::VulkanContext(GLFWwindow* window) {
		createInstance();
		createSurface(window);
		pickPhysicalDevice();
		createDevice();
		createAllocator();
		createCommandPool();
		createPipelineCache();
	}

	VulkanContext::~VulkanContext() {
		if (_device != VK_NULL_HANDLE) {
			vkDeviceWaitIdle(_device);
			savePipelineCache();
			vkDestroyPipelineCache(_device, _pipeline_cache, nullptr);
			vkDestroyCommandPool(_device, _command_pool, nullptr);
		}

		// The allocator must be destroyed before the device it allocates from.
		if (_allocator != VK_NULL_HANDLE) {
			vmaDestroyAllocator(_allocator);
		}

		if (_device != VK_NULL_HANDLE) {
			vkDestroyDevice(_device, nullptr);
		}

		if (_surface != VK_NULL_HANDLE) {
			vkDestroySurfaceKHR(_instance, _surface, nullptr);
		}

		if (_debug_messenger != VK_NULL_HANDLE) {
			auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
				vkGetInstanceProcAddr(_instance, "vkDestroyDebugUtilsMessengerEXT"));
			if (destroy) {
				destroy(_instance, _debug_messenger, nullptr);
			}
		}

		if (_instance != VK_NULL_HANDLE) {
			vkDestroyInstance(_instance, nullptr);
		}
	}

	void VulkanContext::createInstance() {
		VkApplicationInfo appInfo{ };
		appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		appInfo.pApplicationName = "Roulette";
		appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
		appInfo.apiVersion = VK_API_VERSION_1_2;

		uint32_t glfwExtCount = 0;
		const char** glfwExts = glfwGetRequiredInstanceExtensions(&glfwExtCount);
		std::vector<const char*> extensions(glfwExts, glfwExts + glfwExtCount);

		if (kEnableValidation) {
			extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
		}

		VkInstanceCreateInfo createInfo{ };
		createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
		createInfo.pApplicationInfo = &appInfo;
		createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
		createInfo.ppEnabledExtensionNames = extensions.data();

		VkDebugUtilsMessengerCreateInfoEXT debugInfo{ };
		if (kEnableValidation) {
			debugInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
			debugInfo.messageSeverity =
				VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
				VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
			debugInfo.messageType =
				VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
				VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
				VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
			debugInfo.pfnUserCallback = debugCallback;

			const char* layer = kValidationLayer;
			createInfo.enabledLayerCount = 1;
			createInfo.ppEnabledLayerNames = &layer;
			createInfo.pNext = &debugInfo;
		}

		if (vkCreateInstance(&createInfo, nullptr, &_instance) != VK_SUCCESS) {
			throw std::runtime_error("failed to create Vulkan instance");
		}

		if (kEnableValidation) {
			auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
				vkGetInstanceProcAddr(_instance, "vkCreateDebugUtilsMessengerEXT"));
			if (!create || create(_instance, &debugInfo, nullptr, &_debug_messenger) != VK_SUCCESS) {
				throw std::runtime_error("failed to create debug messenger");
			}
		}
	}

	void VulkanContext::createSurface(GLFWwindow* window) {
		if (glfwCreateWindowSurface(_instance, window, nullptr, &_surface) != VK_SUCCESS) {
			throw std::runtime_error("failed to create window surface");
		}
	}

	void VulkanContext::pickPhysicalDevice() {
		uint32_t count = 0;
		vkEnumeratePhysicalDevices(_instance, &count, nullptr);
		if (count == 0) {
			throw std::runtime_error("no Vulkan-capable GPU found");
		}
		std::vector<VkPhysicalDevice> devices(count);
		vkEnumeratePhysicalDevices(_instance, &count, devices.data());

		for (VkPhysicalDevice device : devices) {
			QueueFamilies families = findQueueFamilies(device, _surface);
			if (families.complete() && supportsRequiredExtensions(device)) {
				_physical_device = device;
				_graphics_family = *families.graphics;
				_present_family = *families.present;
				return;
			}
		}
		throw std::runtime_error("no suitable GPU found");
	}

	void VulkanContext::createDevice() {
		std::set<uint32_t> uniqueFamilies = { _graphics_family, _present_family };
		const float priority = 1.0F;

		std::vector<VkDeviceQueueCreateInfo> queueInfos;
		for (uint32_t family : uniqueFamilies) {
			VkDeviceQueueCreateInfo queueInfo{ };
			queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
			queueInfo.queueFamilyIndex = family;
			queueInfo.queueCount = 1;
			queueInfo.pQueuePriorities = &priority;
			queueInfos.push_back(queueInfo);
		}

		VkDeviceCreateInfo createInfo{ };
		createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
		createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueInfos.size());
		createInfo.pQueueCreateInfos = queueInfos.data();
		createInfo.enabledExtensionCount = static_cast<uint32_t>(kDeviceExtensions.size());
		createInfo.ppEnabledExtensionNames = kDeviceExtensions.data();

		if (vkCreateDevice(_physical_device, &createInfo, nullptr, &_device) != VK_SUCCESS) {
			throw std::runtime_error("failed to create logical device");
		}

		vkGetDeviceQueue(_device, _graphics_family, 0, &_graphics_queue);
		vkGetDeviceQueue(_device, _present_family, 0, &_present_queue);
	}

	void VulkanContext::createAllocator() {
		VmaAllocatorCreateInfo info{ };
		info.physicalDevice = _physical_device;
		info.device = _device;
		info.instance = _instance;
		info.vulkanApiVersion = VK_API_VERSION_1_2;

		if (vmaCreateAllocator(&info, &_allocator) != VK_SUCCESS) {
			throw std::runtime_error("failed to create VMA allocator");
		}
	}

	void VulkanContext::createCommandPool() {
		VkCommandPoolCreateInfo info{ };
		info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		info.queueFamilyIndex = _graphics_family;

		if (vkCreateCommandPool(_device, &info, nullptr, &_command_pool) != VK_SUCCESS) {
			throw std::runtime_error("failed to create command pool");
		}
	}

	void VulkanContext::createPipelineCache() {
		std::vector<char> initialData = readFileIfExists(kPipelineCachePath);

		VkPipelineCacheCreateInfo info{ };
		info.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
		info.initialDataSize = initialData.size();
		info.pInitialData = initialData.empty() ? nullptr : initialData.data();

		if (vkCreatePipelineCache(_device, &info, nullptr, &_pipeline_cache) != VK_SUCCESS) {
			// A stale or corrupt cache file is not fatal; start with an empty cache.
			info.initialDataSize = 0;
			info.pInitialData = nullptr;
			if (vkCreatePipelineCache(_device, &info, nullptr, &_pipeline_cache) != VK_SUCCESS) {
				throw std::runtime_error("failed to create pipeline cache");
			}
		}
	}

	void VulkanContext::savePipelineCache() {
		size_t size = 0;
		if (vkGetPipelineCacheData(_device, _pipeline_cache, &size, nullptr) != VK_SUCCESS || size == 0) {
			return;
		}
		std::vector<char> data(size);
		if (vkGetPipelineCacheData(_device, _pipeline_cache, &size, data.data()) != VK_SUCCESS) {
			return;
		}
		std::ofstream file(kPipelineCachePath, std::ios::binary);
		file.write(data.data(), static_cast<std::streamsize>(size));
	}
} // namespace roulette
