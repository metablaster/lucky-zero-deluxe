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

#include <cstddef>       // offsetof

namespace roulette {
	Window::Window(int width, int height, const std::string& title) {
		glfwSetErrorCallback(Window::glfwErrorCallback);

		if (glfwVulkanSupported() != GLFW_TRUE) {
			destroy();
			throw std::runtime_error("Vulkan loader or ICD not found");
		}

		// Tell GLFW not to create an OpenGL context
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

		_window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
		if (_window == nullptr) {
			destroy();
			throw std::runtime_error("Failed to create GLFW window");
		}

		glfwSetWindowUserPointer(_window, this);
		glfwSetFramebufferSizeCallback(_window, [](GLFWwindow* window, int, int) {
			static_cast<Window*>(glfwGetWindowUserPointer(window))->OnResize();
		});

		int img_width, img_height, channels;
		unsigned char* pixels = stbi_load("assets/icons/roulette_32x32.png", &img_width, &img_height, &channels, 4); // Force RGBA
		if (pixels == nullptr) {
			std::cerr << "Failed to load window icon: " << stbi_failure_reason() << std::endl;
		} else {
			GLFWimage icon;
			icon.width = img_width;
			icon.height = img_height;
			icon.pixels = pixels;
			glfwSetWindowIcon(_window, 1, &icon);
			stbi_image_free(pixels);
		}

		try {
			_context.emplace(_window, title);
			_swapchain.emplace(*_context, _window);

			if (!_swapchain.value().WaitForFramebuffer()) {
				destroy();
				throw std::runtime_error("Window closed before it was shown");
			}

			_frame_renderer.emplace(*_context, *_swapchain);
			_texture.emplace(_context->GetPhysicalDevice(), _context->GetDevice(), _context->GetCommandPool(),
				_context->GetGraphicsQueue(), "assets/icons/Chip_50_64x64.png");
			_image_renderer.emplace(_swapchain->GetRenderPass(), _context->GetPipelineCache(), *_texture);

			_grid_mesh.emplace(_context->GetAllocator());

			VkPushConstantRange projection_range{ };
			projection_range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
			projection_range.offset = 0;
			projection_range.size = sizeof(float) * 16;

			VkPipelineLayoutCreateInfo layout_info{ };
			layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
			layout_info.pushConstantRangeCount = 1;
			layout_info.pPushConstantRanges = &projection_range;

			VkResult result = vkCreatePipelineLayout(_context->GetDevice(),
				&layout_info, nullptr, &_grid_pipeline_layout);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to create grid pipeline layout", result);
			}

			PipelineConfig grid_config;
			grid_config.vertex_shader = "shaders/grid.vert.spv";
			grid_config.fragment_shader = "shaders/grid.frag.spv";
			grid_config.layout = _grid_pipeline_layout;
			grid_config.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;
			grid_config.alpha_blending = false;
			grid_config.bindings = {
				{ 0, static_cast<uint32_t>(sizeof(QuadVertex)), VK_VERTEX_INPUT_RATE_VERTEX },
				{ 1, static_cast<uint32_t>(sizeof(CellInstance)), VK_VERTEX_INPUT_RATE_INSTANCE }
			};
			grid_config.attributes = {
				{ 0, 0, VK_FORMAT_R32G32_SFLOAT,
					static_cast<uint32_t>(offsetof(QuadVertex, position)) },
				{ 1, 1, VK_FORMAT_R32G32_SFLOAT,
					static_cast<uint32_t>(offsetof(CellInstance, position)) },
				{ 2, 1, VK_FORMAT_R32G32_SFLOAT,
					static_cast<uint32_t>(offsetof(CellInstance, size)) },
				{ 3, 1, VK_FORMAT_R32G32B32A32_SFLOAT,
					static_cast<uint32_t>(offsetof(CellInstance, color)) },
				{ 4, 1, VK_FORMAT_R32_UINT,
					static_cast<uint32_t>(offsetof(CellInstance, flags)) }
			};

			_grid_pipeline.emplace(_context->GetDevice(), _swapchain->GetRenderPass(),
				_context->GetPipelineCache(), grid_config);
			_grid_renderer.emplace(_context->GetAllocator(), _grid_pipeline_layout,
				*_grid_pipeline, *_grid_mesh, 38);
			_font_renderer.emplace(*_context, _swapchain->GetRenderPass(),
				_context->GetPipelineCache(), "assets/fonts/Encode_Sans_Condensed/EncodeSansCondensed-Regular.ttf");

			InitImGui();
		} catch (const vkException&) {
			destroy();
			throw;
		} catch (const std::runtime_error&) {
			destroy();
			throw;
		}
	}

	Window::~Window() {
		destroy();
	}

	void Window::Run() {
		try {
			while (!glfwWindowShouldClose(_window)) {
				glfwPollEvents();

				const VkResult result = _frame_renderer->DrawFrame(
					[this](VkCommandBuffer cmd, VkExtent2D extent) {
					RecordFrame(cmd, extent);
				});

				const bool needs_recreate = result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || _framebuffer_resized;

				if (needs_recreate) {
					_framebuffer_resized = false;
					if (!RecreateSwapchain()) {
						return; // Window was closed while minimized
					}
				}
			}
		} catch (const vkException&) {
			destroy();
			throw;
		} catch (const std::runtime_error&) {
			destroy();
			throw;
		}
	}

	void Window::RecordFrame(VkCommandBuffer cmd, VkExtent2D extent) {
		// Runs after the image is acquired, so UI and drag state only advance for frames that are drawn
		_grid_layout.rebuild(static_cast<float>(extent.width), static_cast<float>(extent.height));
		UpdateImageDrag();

		_grid_renderer->UpdateInstances(_grid_layout);
		_grid_renderer->record(cmd, extent);
		_font_renderer->BeginFrame();
		for (const NumberCell& cell : _grid_layout.GetCells()) {
			const std::string label = cell.GetNumber() == double_zero_pocket ? "00" : std::to_string(cell.GetNumber());
			_font_renderer->AddText(label, cell.GetBounds(), 20.0F);
		}
		_font_renderer->Record(cmd, extent);
		_image_renderer->Record(cmd, extent);
		RenderUI();
		ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);
	}

	bool Window::RecreateSwapchain() {
		// Swapchain::recreate() blocks while minimized but cannot notice a close request, so check first
		if (!_swapchain.value().WaitForFramebuffer()) {
			return false;
		}

		_swapchain->recreate();
		ImGui_ImplVulkan_SetMinImageCount(_swapchain->GetImageCount());
		_frame_renderer->recreate();
		return true;
	}

	void Window::OnResize() {
		_framebuffer_resized = true;
	}

	void Window::InitImGui() {
		VkDevice device = _context->GetDevice();

		VkDescriptorPoolSize poolSizes[] = {
			{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 16 }
		};

		VkDescriptorPoolCreateInfo pool_info{ };
		pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
		pool_info.maxSets = 16;
		pool_info.poolSizeCount = static_cast<uint32_t>(std::size(poolSizes));
		pool_info.pPoolSizes = poolSizes;

		VkResult result = vkCreateDescriptorPool(device, &pool_info, nullptr, &_imgui_pool);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create ImGui descriptor pool", result);
		}

		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImGui::StyleColorsDark();

		if (!ImGui_ImplGlfw_InitForVulkan(_window, true)) {
			throw std::runtime_error("Failed to initialize ImGui GLFW backend");
		}

		ImGui_ImplVulkan_InitInfo init_info{ };
		init_info.Instance = _context->GetInstance();
		init_info.PhysicalDevice = _context->GetPhysicalDevice();
		init_info.Device = device;
		init_info.QueueFamily = _context->GetGraphicsFamily();
		init_info.Queue = _context->GetGraphicsQueue();
		init_info.DescriptorPool = _imgui_pool;
		init_info.MinImageCount = _swapchain->GetImageCount();
		init_info.ImageCount = _swapchain->GetImageCount();
		init_info.Subpass = 0;
		init_info.MSAASamples = VK_SAMPLE_COUNT_1_BIT;

		// Render pass survives swapchain recreation
		_imgui_initialized = ImGui_ImplVulkan_Init(&init_info, _swapchain->GetRenderPass());
		if (!_imgui_initialized) {
			throw std::runtime_error("Failed to initialize ImGui");
		}
	}

	void Window::RenderUI() {
		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		ImGuiViewport* vp = ImGui::GetMainViewport();
		ImGui::SetNextWindowPos(
			ImVec2(vp->WorkPos.x + vp->WorkSize.x * 0.5F, vp->WorkPos.y + vp->WorkSize.y * 0.5F),
			ImGuiCond_FirstUseEver,
			ImVec2(0.5F, 0.5F));

		ImGui::Begin("Controls");
		ImGui::Text("Framerate: %.1f FPS", ImGui::GetIO().Framerate);
		ImGui::End();

		ImGui::Render();
	}

	void Window::UpdateImageDrag() {
		double cx = 0.0;
		double cy = 0.0;
		glfwGetCursorPos(_window, &cx, &cy);

		int width = 0;
		int height = 0;
		glfwGetWindowSize(_window, &width, &height);
		if (width == 0 || height == 0) {
			_last_cursor_x = cx;
			_last_cursor_y = cy;
			return;
		}

		const bool pressed = glfwGetMouseButton(_window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
		const float ndc_x = static_cast<float>(2.0 * cx / width - 1.0);
		const float ndc_y = static_cast<float>(2.0 * cy / height - 1.0);

		// The WantCaptureMouse check stops a drag from starting when the click lands on an ImGui control.
		// Once a drag has started, it continues even if the cursor moves over the controls
		if (!pressed) {
			_dragging = false;
		} else if (!_dragging && !ImGui::GetIO().WantCaptureMouse && _image_renderer->contains(ndc_x, ndc_y)) {
			_dragging = true;
		}

		if (_dragging) {
			const double dx = cx - _last_cursor_x;
			const double dy = cy - _last_cursor_y;
			_image_renderer->AddOffset(static_cast<float>(2.0 * dx / width),
				static_cast<float>(2.0 * dy / height));
		}

		// Updating _last_cursor_x and _last_cursor_y every frame, not just during a drag,
		// prevents the image from jumping when a drag starts
		_last_cursor_x = cx;
		_last_cursor_y = cy;
	}

	void Window::glfwErrorCallback(int code, const char* description) {
		// Can't throw exception in C callback
		std::cerr << "GLFW error " << code << ": " << description << std::endl;
	}

	void Window::ShutdownImGui() {
		if (_imgui_initialized) {
			ImGui_ImplVulkan_Shutdown();
			ImGui_ImplGlfw_Shutdown();
			ImGui::DestroyContext();
			_imgui_initialized = false;
		}

		if (_imgui_pool != VK_NULL_HANDLE && _context) {
			vkDestroyDescriptorPool(_context->GetDevice(), _imgui_pool, nullptr);
			_imgui_pool = VK_NULL_HANDLE;
		}
	}

	void Window::destroy() {
		if (_context) {
			const VkResult result = vkDeviceWaitIdle(_context->GetDevice());
			if (result != VK_SUCCESS) {
				std::cerr << "Failed to wait for device idle " << string_VkResult(result) << std::endl;
			}

			ShutdownImGui();
		}

		// Reverse dependency order: users of the device go before the device
		_font_renderer.reset();
		_grid_renderer.reset();
		_grid_pipeline.reset();
		if (_grid_pipeline_layout != VK_NULL_HANDLE && _context) {
			vkDestroyPipelineLayout(_context->GetDevice(), _grid_pipeline_layout, nullptr);
			_grid_pipeline_layout = VK_NULL_HANDLE;
		}

		_grid_mesh.reset();
		_image_renderer.reset();
		_texture.reset();
		_frame_renderer.reset();
		_swapchain.reset();
		_context.reset();

		if (_window != nullptr) {
			glfwDestroyWindow(_window);
			_window = nullptr;
		}
	}
} // namespace roulette
