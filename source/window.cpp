/*
 * roulette - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file window.cpp
 * @brief Window class definition
 */

#include "pch.hpp"       // Precompiled header

#include "window.hpp"    // Main header

#include "exception.hpp" // vkException

namespace roulette {
	Window::Window(int width, int height, const std::string& title) {
		glfwSetErrorCallback(Window::glfwErrorCallback);

		if (glfwVulkanSupported() != GLFW_TRUE) {
			Cleanup();
			throw std::runtime_error("Vulkan loader/ICD not found");
		}

		// Tell GLFW not to create an OpenGL context
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

		_window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
		if (_window == nullptr) {
			Cleanup();
			throw std::runtime_error("Failed to create GLFW window");
		}

		glfwSetWindowUserPointer(_window, this);
		glfwSetFramebufferSizeCallback(_window, [](GLFWwindow* window, int, int) {
			static_cast<Window*>(glfwGetWindowUserPointer(window))->OnResize();
		});

		CreateInstance(title.c_str());
		CreateWindowSurface();
		CreateLogicalDevice();

		vkGetDeviceQueue(_device, _queue_family_index, 0, &_queue);

		if (!WaitForFramebuffer()) {
			Cleanup();
			throw std::runtime_error("Window closed before it was shown");
		}

		CreateSwapchain();
		CreateRenderPass();
		CreateFrameBuffers();

		// Create command pool
		VkCommandPoolCreateInfo cpci{ };
		cpci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		cpci.queueFamilyIndex = _queue_family_index;
		cpci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

		VkResult result = vkCreateCommandPool(_device, &cpci, nullptr, &_pool);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create command pool", result);
		}

		AllocateCommandBuffers();
		CreateSemaphores();
		CreateRenderFinishedSemaphores();

		_texture.emplace(_phy_device, _device, _pool, _queue, "assets/Chip_50_64x64.png");
		_image_renderer.emplace(_render_pass, *_texture);

#if 0
		LoadTexture("assets/Chip_50_64x64.png");
		CreateTexturePipeline();
#endif

		InitImGui();
	}

	Window::~Window() {
		Cleanup();
	}

	void Window::Run() {
		VkResult result = VK_SUCCESS;
		VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

		// Main loop
		while (!glfwWindowShouldClose(_window)) {
			glfwPollEvents();

			result = vkWaitForFences(_device, 1, &_in_flight, VK_TRUE, UINT64_MAX);
			if (result != VK_SUCCESS) {
				Cleanup();
				throw vkException("Failed to wait for fences", result);
			}

			uint32_t index = 0;
			result = vkAcquireNextImageKHR(_device, _swapchain, UINT64_MAX, _image_available, VK_NULL_HANDLE, &index);
			switch (result) {
				case VK_SUCCESS:
				case VK_SUBOPTIMAL_KHR:
					break;
				case VK_ERROR_OUT_OF_DATE_KHR:
					if (RecreateSwapchain()) {
						continue;
					}
					return;
				default:
					Cleanup();
					throw vkException("Failed to acquire swapchain image", result);
			}

			// Reset the fence only after a successful acquire, so a skipped frame can't leave it unsignalled
			result = vkResetFences(_device, 1, &_in_flight);
			if (result != VK_SUCCESS) {
				Cleanup();
				throw vkException("Failed to reset fences", result);
			}

			RenderUI();
			RecordCommandBuffer(index, ImGui::GetDrawData());

			VkSubmitInfo si{ };
			si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
			si.waitSemaphoreCount = 1;
			si.pWaitSemaphores = &_image_available;
			si.pWaitDstStageMask = &wait_stage;
			si.commandBufferCount = 1;
			si.pCommandBuffers = &_cmd_buffers[index];
			si.signalSemaphoreCount = 1;
			si.pSignalSemaphores = &_render_finished[index];

			result = vkQueueSubmit(_queue, 1, &si, _in_flight);
			if (result != VK_SUCCESS) {
				Cleanup();
				throw vkException("Failed to submit queue", result);
			}

			VkPresentInfoKHR pi{ };
			pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
			pi.waitSemaphoreCount = 1;
			pi.pWaitSemaphores = &_render_finished[index];
			pi.swapchainCount = 1;
			pi.pSwapchains = &_swapchain;
			pi.pImageIndices = &index;

			// Present
			result = vkQueuePresentKHR(_queue, &pi);
			if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || _framebuffer_resized) {
				_framebuffer_resized = false;
				if (!RecreateSwapchain()) {
					return;
				}
			} else if (result != VK_SUCCESS) {
				Cleanup();
				throw vkException("Queue not present", result);
			}
		}
	}

	void Window::CreateInstance(const std::string& program_name) {
		// Ask GLFW which instance extensions it needs (e.g. VK_KHR_surface, platform surface)
		uint32_t ext_count = 0;
		const char** extensions = glfwGetRequiredInstanceExtensions(&ext_count);

		VkApplicationInfo app_info{ };
		app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		app_info.pApplicationName = program_name.c_str();
		app_info.apiVersion = VK_API_VERSION_1_0;

		VkInstanceCreateInfo inst_ci{ };
		inst_ci.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
		inst_ci.pApplicationInfo = &app_info;
		inst_ci.enabledExtensionCount = ext_count;
		inst_ci.ppEnabledExtensionNames = extensions;

		const VkResult result = vkCreateInstance(&inst_ci, nullptr, &_instance);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create instance", result);
		}
	}

	void Window::CreateWindowSurface() {
		// Create the surface that Vulkan will present to
		const VkResult result = glfwCreateWindowSurface(_instance, _window, nullptr, &_surface);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create window surface", result);
		}
	}

	void Window::CreateLogicalDevice() {
		// Physical device and a queue family that can draw and present
		uint32_t dev_count = 0;
		VkResult result = vkEnumeratePhysicalDevices(_instance, &dev_count, nullptr);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to get count of physical devices", result);
		}

		std::vector<VkPhysicalDevice> devices(dev_count);
		result = vkEnumeratePhysicalDevices(_instance, &dev_count, devices.data());
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to enumerate physical devices", result);
		}

		for (VkPhysicalDevice device : devices) {
			uint32_t queue_count = 0;
			vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_count, nullptr);
			std::vector<VkQueueFamilyProperties> queue_family(queue_count);
			vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_count, queue_family.data());

			for (uint32_t index = 0; index < queue_count; ++index) {
				VkBool32 present = VK_FALSE;
				result = vkGetPhysicalDeviceSurfaceSupportKHR(device, index, _surface, &present);
				if (result != VK_SUCCESS) {
					Cleanup();
					throw vkException("Failed to get physical device surface support", result);
				}

				if (present == VK_TRUE && (queue_family[index].queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
					_phy_device = device;
					_queue_family_index = index;
					break;
				}
			}
			if (_phy_device) {
				break;
			}
		}

		if (!_phy_device) {
			Cleanup();
			throw std::runtime_error("No suitable GPU found");
		}

		// Logical device with the swapchain extension
		float queue_priority = 1.0F;

		VkDeviceQueueCreateInfo dev_queue_ci{ };
		dev_queue_ci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		dev_queue_ci.queueFamilyIndex = _queue_family_index;
		dev_queue_ci.queueCount = 1;
		dev_queue_ci.pQueuePriorities = &queue_priority;

		const char* dev_exts[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

		VkDeviceCreateInfo device_ci{ };
		device_ci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
		device_ci.queueCreateInfoCount = 1;
		device_ci.pQueueCreateInfos = &dev_queue_ci;
		device_ci.enabledExtensionCount = 1;
		device_ci.ppEnabledExtensionNames = dev_exts;

		result = vkCreateDevice(_phy_device, &device_ci, nullptr, &_device);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create device", result);
		}
	}

	/* Helper method for CreateSwapchain() */
	static VkCompositeAlphaFlagBitsKHR ChooseCompositeAlpha(VkCompositeAlphaFlagsKHR supported) {
		constexpr VkCompositeAlphaFlagBitsKHR preferred[] = {
			VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
			VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
			VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
			VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
		};

		for (VkCompositeAlphaFlagBitsKHR flag : preferred) {
			if (supported & flag) {
				return flag;
			}
		}

		// The spec requires at least one bit to be set, so this should not be reached
		throw std::runtime_error("Surface reports no supported composite alpha mode");
	}

	void Window::CreateSwapchain(VkSwapchainKHR old_swapchain) {
		// Swapchain
		VkSurfaceCapabilitiesKHR caps;
		VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(_phy_device, _surface, &caps);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to get device surface capabilities", result);
		}

		uint32_t fmt_count = 0;
		result = vkGetPhysicalDeviceSurfaceFormatsKHR(_phy_device, _surface, &fmt_count, nullptr);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to get count of physical device surface formats", result);
		}

		std::vector<VkSurfaceFormatKHR> formats(fmt_count);
		result = vkGetPhysicalDeviceSurfaceFormatsKHR(_phy_device, _surface, &fmt_count, formats.data());
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to get physical device surface format", result);
		}
		if (formats.empty()) {
			Cleanup();
			throw std::runtime_error("No surface formats available");
		}

		_surface_format = formats[0];
		for (const auto& sf_format : formats) {
			if (sf_format.format == VK_FORMAT_B8G8R8A8_SRGB && sf_format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
				_surface_format = sf_format;
				break;
			}
		}

		_extent = caps.currentExtent;
		if (_extent.width == UINT32_MAX) {
			int width;
			int height;
			glfwGetFramebufferSize(_window, &width, &height);

			_extent.width = std::clamp(static_cast<uint32_t>(width), caps.minImageExtent.width, caps.maxImageExtent.width);
			_extent.height = std::clamp(static_cast<uint32_t>(height), caps.minImageExtent.height, caps.maxImageExtent.height);
		}

		uint32_t image_count = caps.minImageCount + 1;
		if (caps.maxImageCount > 0 && image_count > caps.maxImageCount) {
			image_count = caps.maxImageCount;
		}

		VkSwapchainCreateInfoKHR swapchain_ci{ };
		swapchain_ci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		swapchain_ci.surface = _surface;
		swapchain_ci.minImageCount = image_count;
		swapchain_ci.imageFormat = _surface_format.format;
		swapchain_ci.imageColorSpace = _surface_format.colorSpace;
		swapchain_ci.imageExtent = _extent;
		swapchain_ci.imageArrayLayers = 1;
		swapchain_ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		swapchain_ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		swapchain_ci.preTransform = caps.currentTransform;
		swapchain_ci.compositeAlpha = ChooseCompositeAlpha(caps.supportedCompositeAlpha);
		swapchain_ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; // always supported
		swapchain_ci.clipped = VK_TRUE;
		swapchain_ci.oldSwapchain = old_swapchain;

		result = vkCreateSwapchainKHR(_device, &swapchain_ci, nullptr, &_swapchain);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create swap chain", result);
		}

		result = vkGetSwapchainImagesKHR(_device, _swapchain, &_swap_images_count, nullptr);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to get swap chain image count", result);
		}

		std::vector<VkImage> images(_swap_images_count);
		result = vkGetSwapchainImagesKHR(_device, _swapchain, &_swap_images_count, images.data());
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to enumerate swap chain images", result);
		}

		_views.resize(_swap_images_count);
		for (uint32_t index = 0; index < _swap_images_count; ++index) {
			VkImageViewCreateInfo img_view_ci{ };
			img_view_ci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			img_view_ci.image = images[index];
			img_view_ci.viewType = VK_IMAGE_VIEW_TYPE_2D;
			img_view_ci.format = _surface_format.format;
			img_view_ci.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

			result = vkCreateImageView(_device, &img_view_ci, nullptr, &_views[index]);
			if (result != VK_SUCCESS) {
				Cleanup();
				throw vkException("Failed to create image view", result);
			}
		}
	}

	void Window::CreateRenderPass() {
		// Render pass: clear the colour attachment, then transition to present
		VkAttachmentDescription att_desc{ };
		att_desc.format = _surface_format.format;
		att_desc.samples = VK_SAMPLE_COUNT_1_BIT;
		att_desc.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		att_desc.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		att_desc.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		att_desc.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		att_desc.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		att_desc.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

		VkAttachmentReference color_ref{ 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };

		VkSubpassDescription subpass{ };
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &color_ref;

		VkSubpassDependency dep{ };
		dep.srcSubpass = VK_SUBPASS_EXTERNAL;
		dep.dstSubpass = 0;
		dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

		VkRenderPassCreateInfo rend_pass_ci{ };
		rend_pass_ci.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		rend_pass_ci.attachmentCount = 1;
		rend_pass_ci.pAttachments = &att_desc;
		rend_pass_ci.subpassCount = 1;
		rend_pass_ci.pSubpasses = &subpass;
		rend_pass_ci.dependencyCount = 1;
		rend_pass_ci.pDependencies = &dep;

		const VkResult result = vkCreateRenderPass(_device, &rend_pass_ci, nullptr, &_render_pass);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create render pass", result);
		}
	}

	void Window::CreateFrameBuffers() {
		_frame_buffers.resize(_swap_images_count);

		for (uint32_t index = 0; index < _swap_images_count; ++index) {
			VkFramebufferCreateInfo fbci{ };
			fbci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			fbci.renderPass = _render_pass;
			fbci.attachmentCount = 1;
			fbci.pAttachments = &_views[index];
			fbci.width = _extent.width;
			fbci.height = _extent.height;
			fbci.layers = 1;

			const VkResult result = vkCreateFramebuffer(_device, &fbci, nullptr, &_frame_buffers[index]);
			if (result != VK_SUCCESS) {
				Cleanup();
				throw vkException("Failed to create frame buffer", result);
			}
		}
	}

	void Window::AllocateCommandBuffers() {
		// Command buffers: one per swapchain image, each recording the clear
		VkCommandBufferAllocateInfo cbai{ };
		cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		cbai.commandPool = _pool;
		cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		cbai.commandBufferCount = _swap_images_count;

		_cmd_buffers.resize(_swap_images_count);
		VkResult result = vkAllocateCommandBuffers(_device, &cbai, _cmd_buffers.data());
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to allocate command buffers", result);
		}
	}

	void Window::RecordCommandBuffer(uint32_t index, ImDrawData* draw_data) {
		VkCommandBuffer cmd = _cmd_buffers[index];

		VkResult result = vkResetCommandBuffer(cmd, 0);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to reset command buffer", result);
		}

		VkCommandBufferBeginInfo bi{ };
		bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		result = vkBeginCommandBuffer(cmd, &bi);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to begin command buffer", result);
		}

		VkClearValue clear{ };
		clear.color = { { 0.44F, 0.54F, 0.59F, 1.0F } };

		VkRenderPassBeginInfo rbi{ };
		rbi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		rbi.renderPass = _render_pass;
		rbi.framebuffer = _frame_buffers[index];
		rbi.renderArea = { { 0, 0 }, _extent };
		rbi.clearValueCount = 1;
		rbi.pClearValues = &clear;
		vkCmdBeginRenderPass(cmd, &rbi, VK_SUBPASS_CONTENTS_INLINE);

		// Your own draw calls go here, before ImGui
		// vkCmdBindPipeline(...); vkCmdDraw(...);
		_image_renderer->Record(cmd, _extent);

		if (draw_data != nullptr) {
			ImGui_ImplVulkan_RenderDrawData(draw_data, cmd);
		}

		vkCmdEndRenderPass(cmd);

		result = vkEndCommandBuffer(cmd);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to end command buffer", result);
		}
	}

	void Window::CreateSemaphores() {
		// Synchronisation
		VkSemaphoreCreateInfo semaphore_info{ };
		semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		VkResult result = vkCreateSemaphore(_device, &semaphore_info, nullptr, &_image_available);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create image available semaphore", result);
		}

		VkFenceCreateInfo fence_info{ };
		fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fence_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;

		result = vkCreateFence(_device, &fence_info, nullptr, &_in_flight);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create fence", result);
		}
	}

	void Window::CreateRenderFinishedSemaphores() {
		// Synchronisation
		VkSemaphoreCreateInfo semaphore_info{ };
		semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		_render_finished.resize(_swap_images_count);
		for (uint32_t index = 0; index < _swap_images_count; ++index) {
			VkResult result = vkCreateSemaphore(_device, &semaphore_info, nullptr, &_render_finished[index]);
			if (result != VK_SUCCESS) {
				Cleanup();
				throw vkException("Failed to create semaphore", result);
			}
		}
	}

	void Window::InitImGui() {
		VkDescriptorPoolSize pool_sizes[] = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 16 } };

		VkDescriptorPoolCreateInfo pool_ci{ };
		pool_ci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		pool_ci.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
		pool_ci.maxSets = 16;
		pool_ci.poolSizeCount = 1;
		pool_ci.pPoolSizes = pool_sizes;

		VkResult result = vkCreateDescriptorPool(_device, &pool_ci, nullptr, &_imgui_pool);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create ImGui descriptor pool", result);
		}

		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImGui::StyleColorsDark();

		if (!ImGui_ImplGlfw_InitForVulkan(_window, true)) {
			throw std::runtime_error("Failed to initialize GLFW/ImGui for Vulkan");
		}

		ImGui_ImplVulkan_InitInfo init_info{ };
		init_info.Instance = _instance;
		init_info.PhysicalDevice = _phy_device;
		init_info.Device = _device;
		init_info.QueueFamily = _queue_family_index;
		init_info.Queue = _queue;
		init_info.DescriptorPool = _imgui_pool;
		init_info.MinImageCount = _swap_images_count;
		init_info.ImageCount = _swap_images_count;
		init_info.Subpass = 0;
		init_info.MSAASamples = VK_SAMPLE_COUNT_1_BIT;

		_imgui_initialized = ImGui_ImplVulkan_Init(&init_info, _render_pass);
		if (!_imgui_initialized) {
			throw std::runtime_error("Failed to initialize ImGui");
		}
	}

#if 0
	void Window::CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
		VkMemoryPropertyFlags props, VkBuffer& buffer, VkDeviceMemory& memory) {
		VkBufferCreateInfo bci{ };
		bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
		bci.size = size;
		bci.usage = usage;
		bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		VkResult result = vkCreateBuffer(_device, &bci, nullptr, &buffer);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create buffer", result);
		}

		VkMemoryRequirements req{ };
		vkGetBufferMemoryRequirements(_device, buffer, &req);

		VkMemoryAllocateInfo mai{ };
		mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		mai.allocationSize = req.size;
		mai.memoryTypeIndex = FindMemoryType(req.memoryTypeBits, props);
		result = vkAllocateMemory(_device, &mai, nullptr, &memory);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to allocate buffer memory", result);
		}
		vkBindBufferMemory(_device, buffer, memory, 0);
	}

	uint32_t Window::FindMemoryType(uint32_t type_filter, VkMemoryPropertyFlags props) {
		VkPhysicalDeviceMemoryProperties mem{ };
		vkGetPhysicalDeviceMemoryProperties(_phy_device, &mem);
		for (uint32_t i = 0; i < mem.memoryTypeCount; ++i) {
			if ((type_filter & (1U << i)) && (mem.memoryTypes[i].propertyFlags & props) == props) {
				return i;
			}
		}
		Cleanup();
		throw std::runtime_error("No suitable memory type found");
	}

	void Window::LoadTexture(const std::string& path) {
		int w = 0, h = 0, channels = 0;
		// Force 4 channels so the data matches VK_FORMAT_R8G8B8A8_SRGB
		stbi_uc* pixels = stbi_load(path.c_str(), &w, &h, &channels, STBI_rgb_alpha);
		if (pixels == nullptr) {
			Cleanup();
			throw std::runtime_error("Failed to load image " + path + ": " + stbi_failure_reason());
		}
		_tex_width = static_cast<uint32_t>(w);
		_tex_height = static_cast<uint32_t>(h);
		const VkDeviceSize size = static_cast<VkDeviceSize>(w) * h * 4;

		// Staging buffer in host-visible memory
		VkBuffer staging = VK_NULL_HANDLE;
		VkDeviceMemory staging_mem = VK_NULL_HANDLE;
		CreateBuffer(size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, staging, staging_mem);
		void* data = nullptr;
		vkMapMemory(_device, staging_mem, 0, size, 0, &data);
		memcpy(data, pixels, static_cast<size_t>(size));
		vkUnmapMemory(_device, staging_mem);
		stbi_image_free(pixels);

		// Device-local image. The sRGB format matches the sRGB swapchain, so colours come out correct
		VkImageCreateInfo ici{ };
		ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		ici.imageType = VK_IMAGE_TYPE_2D;
		ici.format = VK_FORMAT_R8G8B8A8_SRGB;
		ici.extent = { _tex_width, _tex_height, 1 };
		ici.mipLevels = 1;
		ici.arrayLayers = 1;
		ici.samples = VK_SAMPLE_COUNT_1_BIT;
		ici.tiling = VK_IMAGE_TILING_OPTIMAL;
		ici.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		ici.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		VkResult result = vkCreateImage(_device, &ici, nullptr, &_tex_image);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create texture image", result);
		}

		VkMemoryRequirements req{ };
		vkGetImageMemoryRequirements(_device, _tex_image, &req);
		VkMemoryAllocateInfo mai{ };
		mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		mai.allocationSize = req.size;
		mai.memoryTypeIndex = FindMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		result = vkAllocateMemory(_device, &mai, nullptr, &_tex_memory);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to allocate texture memory", result);
		}
		vkBindImageMemory(_device, _tex_image, _tex_memory, 0);

		// Copy staging buffer into the image using a one-time command buffer
		VkCommandBufferAllocateInfo cbai{ };
		cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		cbai.commandPool = _pool;
		cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		cbai.commandBufferCount = 1;
		VkCommandBuffer cmd = VK_NULL_HANDLE;
		vkAllocateCommandBuffers(_device, &cbai, &cmd);

		VkCommandBufferBeginInfo bi{ };
		bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
		vkBeginCommandBuffer(cmd, &bi);

		VkImageMemoryBarrier barrier{ };
		barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
		barrier.image = _tex_image;
		barrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;

		// Undefined -> transfer destination
		barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		barrier.srcAccessMask = 0;
		barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
			0, 0, nullptr, 0, nullptr, 1, &barrier);

		VkBufferImageCopy region{ };
		region.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
		region.imageExtent = { _tex_width, _tex_height, 1 };
		vkCmdCopyBufferToImage(cmd, staging, _tex_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

		// Transfer destination -> shader read
		barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
		vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
			0, 0, nullptr, 0, nullptr, 1, &barrier);

		vkEndCommandBuffer(cmd);
		VkSubmitInfo si{ };
		si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		si.commandBufferCount = 1;
		si.pCommandBuffers = &cmd;
		vkQueueSubmit(_queue, 1, &si, VK_NULL_HANDLE);
		vkQueueWaitIdle(_queue); // Fine for a one-off load at startup
		vkFreeCommandBuffers(_device, _pool, 1, &cmd);

		vkDestroyBuffer(_device, staging, nullptr);
		vkFreeMemory(_device, staging_mem, nullptr);

		// Image view
		VkImageViewCreateInfo ivci{ };
		ivci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		ivci.image = _tex_image;
		ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
		ivci.format = VK_FORMAT_R8G8B8A8_SRGB;
		ivci.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		result = vkCreateImageView(_device, &ivci, nullptr, &_tex_view);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create texture image view", result);
		}

		// Sampler
		VkSamplerCreateInfo sci{ };
		sci.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
		sci.magFilter = VK_FILTER_LINEAR;
		sci.minFilter = VK_FILTER_LINEAR;
		sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		sci.maxLod = 0.0F;
		result = vkCreateSampler(_device, &sci, nullptr, &_tex_sampler);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create sampler", result);
		}
	}

	static std::vector<char> ReadSpirvFile(const std::string& path) {
		std::ifstream file(path, std::ios::ate | std::ios::binary);
		if (!file) {
			throw std::runtime_error("Failed to open shader file " + path);
		}
		std::vector<char> code(static_cast<size_t>(file.tellg()));
		file.seekg(0);
		file.read(code.data(), static_cast<std::streamsize>(code.size()));
		return code;
	}

	void Window::CreateTexturePipeline() {
		// Descriptor set layout: one combined image sampler for the fragment shader
		VkDescriptorSetLayoutBinding binding{ };
		binding.binding = 0;
		binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		binding.descriptorCount = 1;
		binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		VkDescriptorSetLayoutCreateInfo dslci{ };
		dslci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		dslci.bindingCount = 1;
		dslci.pBindings = &binding;
		VkResult result = vkCreateDescriptorSetLayout(_device, &dslci, nullptr, &_tex_set_layout);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create descriptor set layout", result);
		}

		// Pipeline layout: the quad position is passed as a push constant (NDC rect)
		VkPushConstantRange pcr{ };
		pcr.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
		pcr.offset = 0;
		pcr.size = sizeof(float) * 4;

		VkPipelineLayoutCreateInfo plci{ };
		plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		plci.setLayoutCount = 1;
		plci.pSetLayouts = &_tex_set_layout;
		plci.pushConstantRangeCount = 1;
		plci.pPushConstantRanges = &pcr;
		result = vkCreatePipelineLayout(_device, &plci, nullptr, &_tex_pipeline_layout);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create pipeline layout", result);
		}

		// Descriptor pool and set
		VkDescriptorPoolSize pool_size{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 };
		VkDescriptorPoolCreateInfo dpci{ };
		dpci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		dpci.maxSets = 1;
		dpci.poolSizeCount = 1;
		dpci.pPoolSizes = &pool_size;
		result = vkCreateDescriptorPool(_device, &dpci, nullptr, &_tex_pool);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create texture descriptor pool", result);
		}

		VkDescriptorSetAllocateInfo dsai{ };
		dsai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		dsai.descriptorPool = _tex_pool;
		dsai.descriptorSetCount = 1;
		dsai.pSetLayouts = &_tex_set_layout;
		result = vkAllocateDescriptorSets(_device, &dsai, &_tex_set);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to allocate descriptor set", result);
		}

		VkDescriptorImageInfo dii{ };
		dii.sampler = _tex_sampler;
		dii.imageView = _tex_view;
		dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		VkWriteDescriptorSet write{ };
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = _tex_set;
		write.dstBinding = 0;
		write.descriptorCount = 1;
		write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		write.pImageInfo = &dii;
		vkUpdateDescriptorSets(_device, 1, &write, 0, nullptr);

		// Shaders, compiled to SPIR-V beforehand (see the notes below)
		const auto vert_code = ReadSpirvFile("shaders/texture.vert.spv");
		const auto frag_code = ReadSpirvFile("shaders/texture.frag.spv");

		VkShaderModuleCreateInfo smci{ };
		smci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		smci.codeSize = vert_code.size();
		smci.pCode = reinterpret_cast<const uint32_t*>(vert_code.data());
		VkShaderModule vert_module = VK_NULL_HANDLE;
		result = vkCreateShaderModule(_device, &smci, nullptr, &vert_module);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create vertex shader module", result);
		}

		smci.codeSize = frag_code.size();
		smci.pCode = reinterpret_cast<const uint32_t*>(frag_code.data());
		VkShaderModule frag_module = VK_NULL_HANDLE;
		result = vkCreateShaderModule(_device, &smci, nullptr, &frag_module);
		if (result != VK_SUCCESS) {
			vkDestroyShaderModule(_device, vert_module, nullptr);
			Cleanup();
			throw vkException("Failed to create fragment shader module", result);
		}

		VkPipelineShaderStageCreateInfo stages[2]{ };
		stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
		stages[0].module = vert_module;
		stages[0].pName = "main";
		stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		stages[1].module = frag_module;
		stages[1].pName = "main";

		VkPipelineVertexInputStateCreateInfo vertex_input{ };
		vertex_input.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

		VkPipelineInputAssemblyStateCreateInfo input_assembly{ };
		input_assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		input_assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

		VkPipelineViewportStateCreateInfo viewport_state{ };
		viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewport_state.viewportCount = 1;
		viewport_state.scissorCount = 1;

		VkPipelineRasterizationStateCreateInfo raster{ };
		raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		raster.polygonMode = VK_POLYGON_MODE_FILL;
		raster.cullMode = VK_CULL_MODE_NONE;
		raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
		raster.lineWidth = 1.0F;

		VkPipelineMultisampleStateCreateInfo multisample{ };
		multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

		// Standard alpha blending so transparent PNG pixels show the background
		VkPipelineColorBlendAttachmentState blend_att{ };
		blend_att.blendEnable = VK_TRUE;
		blend_att.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
		blend_att.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		blend_att.colorBlendOp = VK_BLEND_OP_ADD;
		blend_att.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
		blend_att.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		blend_att.alphaBlendOp = VK_BLEND_OP_ADD;
		blend_att.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

		VkPipelineColorBlendStateCreateInfo blend{ };
		blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		blend.attachmentCount = 1;
		blend.pAttachments = &blend_att;

		// Viewport and scissor are dynamic, so resizing needs no pipeline rebuild
		VkDynamicState dyn_states[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
		VkPipelineDynamicStateCreateInfo dynamic{ };
		dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
		dynamic.dynamicStateCount = 2;
		dynamic.pDynamicStates = dyn_states;

		VkGraphicsPipelineCreateInfo gpci{ };
		gpci.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		gpci.stageCount = 2;
		gpci.pStages = stages;
		gpci.pVertexInputState = &vertex_input;
		gpci.pInputAssemblyState = &input_assembly;
		gpci.pViewportState = &viewport_state;
		gpci.pRasterizationState = &raster;
		gpci.pMultisampleState = &multisample;
		gpci.pColorBlendState = &blend;
		gpci.pDynamicState = &dynamic;
		gpci.layout = _tex_pipeline_layout;
		gpci.renderPass = _render_pass;
		gpci.subpass = 0;
		result = vkCreateGraphicsPipelines(_device, VK_NULL_HANDLE, 1, &gpci, nullptr, &_tex_pipeline);

		// Shader modules are only needed while creating the pipeline
		vkDestroyShaderModule(_device, frag_module, nullptr);
		vkDestroyShaderModule(_device, vert_module, nullptr);

		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to create texture graphics pipeline", result);
		}
	}
#endif

	void Window::RenderUI() {
		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		ImGui::Begin("Debug");
		ImGui::Text("Framerate: %.1f FPS", ImGui::GetIO().Framerate);
		ImGui::End();

		ImGui::Render();
	}

	bool Window::WaitForFramebuffer() {
		int width = 0, height = 0;
		glfwGetFramebufferSize(_window, &width, &height);

		while (width == 0 || height == 0) {
			if (glfwWindowShouldClose(_window)) {
				return false;
			}
			glfwWaitEvents();
			glfwGetFramebufferSize(_window, &width, &height);
		}

		return true;
	}

	void Window::OnResize() {
		_framebuffer_resized = true;
	}

	bool Window::RecreateSwapchain() {
		VkResult result = vkDeviceWaitIdle(_device);
		if (result != VK_SUCCESS) {
			Cleanup();
			throw vkException("Failed to wait for device idle", result);
		}

		// Pause while minimised (framebuffer size is zero)
		if (!WaitForFramebuffer()) {
			return false; // window was closed, not an error
		}

		VkSwapchainKHR old_swapchain = _swapchain; // just a copy of the handle value

		// Destroy only what depends on the swapchain
		for (auto semaphore : _render_finished) {
			vkDestroySemaphore(_device, semaphore, nullptr);
		}
		_render_finished.clear();

		for (auto buffer : _frame_buffers) {
			vkDestroyFramebuffer(_device, buffer, nullptr);
		}
		_frame_buffers.clear();

		vkFreeCommandBuffers(_device, _pool, static_cast<uint32_t>(_cmd_buffers.size()), _cmd_buffers.data());
		_cmd_buffers.clear();

		for (auto view : _views) {
			vkDestroyImageView(_device, view, nullptr);
		}
		_views.clear();

		// Create the new swapchain, telling the driver it may reuse resources from the old one
		// queries caps/extent, creates swapchain and image views
		CreateSwapchain(old_swapchain);

		// Only now is it safe to destroy the old swapchain
		if (old_swapchain != VK_NULL_HANDLE) {
			vkDestroySwapchainKHR(_device, old_swapchain, nullptr);
		}

		// Rebuild with the current size
		CreateFrameBuffers();
		AllocateCommandBuffers(); // allocate and record, using the new extent
		CreateRenderFinishedSemaphores();

		return true;
	}

	void Window::glfwErrorCallback(int code, const char* description) {
		std::cerr << "GLFW error: " << code << " " << description << std::endl;
	}

	void Window::Cleanup() {
		if (_device != VK_NULL_HANDLE) {
			const VkResult result = vkDeviceWaitIdle(_device);
			if (result != VK_SUCCESS) {
				std::cerr << "Failed to wait for device idle " << string_VkResult(result) << std::endl;
			}

			_image_renderer.reset(); // destroys pipeline and descriptors first
			_texture.reset();        // then image, memory, view, and sampler

			vkDestroyFence(_device, _in_flight, nullptr);
			for (auto semaphore : _render_finished) {
				vkDestroySemaphore(_device, semaphore, nullptr);
			}
			vkDestroySemaphore(_device, _image_available, nullptr);

			ShutdownImGui();

			// _cmd_buffers are freed when the command pool is destroyed
			vkDestroyCommandPool(_device, _pool, nullptr);
			for (auto buffer : _frame_buffers) {
				vkDestroyFramebuffer(_device, buffer, nullptr);
			}

#if 0
			vkDestroyPipeline(_device, _tex_pipeline, nullptr);
			vkDestroyPipelineLayout(_device, _tex_pipeline_layout, nullptr);
			vkDestroyDescriptorPool(_device, _tex_pool, nullptr);
			vkDestroyDescriptorSetLayout(_device, _tex_set_layout, nullptr);
			vkDestroySampler(_device, _tex_sampler, nullptr);
			vkDestroyImageView(_device, _tex_view, nullptr);
			vkDestroyImage(_device, _tex_image, nullptr);
			vkFreeMemory(_device, _tex_memory, nullptr);
#endif

			vkDestroyRenderPass(_device, _render_pass, nullptr);
			for (auto view : _views) {
				vkDestroyImageView(_device, view, nullptr);
			}
			vkDestroySwapchainKHR(_device, _swapchain, nullptr);
			// _queue is released when vkDestroyDevice runs
			vkDestroyDevice(_device, nullptr);
			_device = VK_NULL_HANDLE;
		}

		if (_instance != VK_NULL_HANDLE) {
			if (_surface != VK_NULL_HANDLE) {
				vkDestroySurfaceKHR(_instance, _surface, nullptr);
				_surface = VK_NULL_HANDLE;
			}

			vkDestroyInstance(_instance, nullptr);
			_instance = VK_NULL_HANDLE;
		}

		if (_window != nullptr) {
			glfwDestroyWindow(_window);
			_window = nullptr;
		}
	}

	void Window::ShutdownImGui() {
		if (_imgui_initialized) {
			ImGui_ImplVulkan_Shutdown();
			ImGui_ImplGlfw_Shutdown();
			ImGui::DestroyContext();
			_imgui_initialized = false;
		}

		if (_imgui_pool != VK_NULL_HANDLE) {
			vkDestroyDescriptorPool(_device, _imgui_pool, nullptr);
			_imgui_pool = VK_NULL_HANDLE;
		}
	}
} // namespace roulette
