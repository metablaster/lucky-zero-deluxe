/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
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
#include "version.hpp"   // Version information

#ifndef GLFW_INCLUDE_VULKAN
	#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>                       // GLFW API
#include <imgui/backends/imgui_impl_glfw.h>   // ImGui_ImplGlfw_InitForVulkan
#include <imgui/backends/imgui_impl_vulkan.h> // ImGui_ImplVulkan_Init
#include <imgui/imgui.h>                      // ImGui API
#include <stb/stb_image.h>                    // stbi_load, stbi_image_free
#include <vulkan/vk_enum_string_helper.h>     // string_VkResult

#include <algorithm>                          // std::find_if, std::min
#include <cmath>                              // std::isfinite
#include <cstddef>                            // offsetof
#include <iostream>                           // std::cerr, std::endl
#include <iterator>                           // std::size
#include <optional>                           // std::nullopt
#include <random>                             // std::random_device, std::mt19937, std::uniform_int_distribution
#include <source_location>                    // std::source_location
#include <stdexcept>                          // std::invalid_argument, std::runtime_error
#include <utility>                            // std::move
#include <variant>                            // std::get_if
#include <vector>                             // std::vector

namespace roulette {
#if TEST_DECOUPLE
	namespace {
		constexpr float selected_chip_scale = 1.08F; ///< Size multiplier for the selected palette chip
		constexpr float selected_chip_lift = 0.08F;  ///< Upward shift as a fraction of the chip height

		/**
		 * @brief Restricts chip bounds to the central area used for wager hit testing
		 * @param bounds Full chip bounds in framebuffer pixels
		 * @return Central hit-test bounds
		 */
		Rect GetChipHitBounds(const Rect& bounds) {
			constexpr float chip_hit_ratio = 0.6F;                   ///< Fraction of the chip bounds used for hit testing
			const float hit_width = bounds.width * chip_hit_ratio;   ///< Hit-test width in framebuffer pixels
			const float hit_height = bounds.height * chip_hit_ratio; ///< Hit-test height in framebuffer pixels
			return Rect{
				bounds.x + (bounds.width - hit_width) * 0.5F,
				bounds.y + (bounds.height - hit_height) * 0.5F,
				hit_width,
				hit_height
			};
		}
	} // namespace
#endif

	Window::Window(int width, int height, const std::string& title) {
		if (!std::isfinite(ChipLayout::default_drop_speed) ||
			ChipLayout::default_drop_speed <= 0.0F ||
			!std::isfinite(ChipLayout::default_return_speed) ||
			ChipLayout::default_return_speed <= 0.0F) {
			throw std::invalid_argument("Chip drift speeds must be positive and finite");
		}

		glfwSetErrorCallback(Window::glfwErrorCallback);

		if (glfwVulkanSupported() != GLFW_TRUE) {
			Destroy();
			throw std::runtime_error("Vulkan loader or ICD not found");
		}

		// Tell GLFW not to create an OpenGL context
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

		_window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
		if (_window == nullptr) {
			Destroy();
			throw std::runtime_error("Failed to create GLFW window");
		}

		glfwSetWindowUserPointer(_window, this);
		glfwSetFramebufferSizeCallback(_window, FramebufferResizeCallback);
		// glfwSetFramebufferSizeCallback(_window, [](GLFWwindow* window, int, int) {
		// 	static_cast<Window*>(glfwGetWindowUserPointer(window))->OnResize();
		// });

		SetWindowIcon("assets/icons/roulette_32x32.png");

		glfwSetWindowSizeLimits(_window,
			min_width, min_height, // minimum width, height
			GLFW_DONT_CARE,        // maximum width (no limit)
			GLFW_DONT_CARE);       // maximum height (no limit)

#if TEST_DECOUPLE
		auto table_config = _table_layout.GetConfig();
		// table_config.double_zero = true;
		_table_layout.SetConfig(table_config);

		try {
			_context.emplace(_window, title);
			_swapchain.emplace(*_context, _window);

			if (!_swapchain.value().WaitForFramebuffer()) {
				Destroy();
				throw std::runtime_error("Window closed before it was shown");
			}

			_frame_renderer.emplace(*_context, *_swapchain);
			_image_pipeline.emplace(_context->GetDevice(), _swapchain->GetRenderPass(),
				_context->GetPipelineCache());
			_wheel_controller.emplace(_context->GetPhysicalDevice(), _context->GetDevice(),
				_context->GetCommandPool(), _context->GetGraphicsQueue(), *_image_pipeline,
				WheelDefinition::DefaultFor(_table_layout.GetConfig().double_zero ? WheelLayout::American : WheelLayout::European));
			_chip_layout.emplace(_context->GetPhysicalDevice(), _context->GetDevice(), _context->GetCommandPool(),
				_context->GetGraphicsQueue(), *_image_pipeline,
				ChipLayout::default_spacing, ChipLayout::default_drop_speed, ChipLayout::default_return_speed);

			_cell_mesh.emplace(_context->GetAllocator());

			VkPushConstantRange projection_range{ };
			projection_range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
			projection_range.offset = 0;
			projection_range.size = sizeof(float) * 16;

			VkPipelineLayoutCreateInfo layout_info{ };
			layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
			layout_info.pushConstantRangeCount = 1;
			layout_info.pPushConstantRanges = &projection_range;

			VkResult result = vkCreatePipelineLayout(_context->GetDevice(),
				&layout_info, nullptr, &_table_pipeline_layout);
			if (result != VK_SUCCESS) {
				throw vkException("Failed to create table pipeline layout", result);
			}

			PipelineConfig table_config;
			table_config.vertex_shader = "shaders/table.vert.spv";
			table_config.fragment_shader = "shaders/table.frag.spv";
			table_config.layout = _table_pipeline_layout;
			table_config.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;
			table_config.alpha_blending = false;
			table_config.bindings = {
				{ 0, static_cast<uint32_t>(sizeof(QuadVertex)), VK_VERTEX_INPUT_RATE_VERTEX },
				{ 1, static_cast<uint32_t>(sizeof(CellInstance)), VK_VERTEX_INPUT_RATE_INSTANCE }
			};
			table_config.attributes = {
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

			_table_pipeline.emplace(_context->GetDevice(), _swapchain->GetRenderPass(),
				_context->GetPipelineCache(), table_config);
			_table_renderer.emplace(_context->GetAllocator(), _table_pipeline_layout,
				*_table_pipeline, *_cell_mesh, 50);
			_font_renderer.emplace(*_context, _swapchain->GetRenderPass(),
				_context->GetPipelineCache(), "assets/fonts/Encode_Sans_Condensed/EncodeSansCondensed-Regular.ttf");

			InitImGui();
		} catch (const vkException&) {
			Destroy();
			throw;
		} catch (const std::invalid_argument&) {
			Destroy();
			throw;
		} catch (const std::runtime_error&) {
			Destroy();
			throw;
		}
#endif
	}

	Window::~Window() {
		Destroy();
	}

#if TEST_DECOUPLE
	void Window::Run() {
		try {
			while (!glfwWindowShouldClose(_window)) {
				glfwPollEvents();

				const VkResult result = _frame_renderer->DrawFrame(
					[this](VkCommandBuffer cmd, VkExtent2D extent) {
					RecordFrame(cmd, extent);
				});

				// const bool resized = ConsumeFramebufferResized();
				const bool needs_recreate =
					result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || _framebuffer_resized;

				// Window was closed while minimized
				// return !needs_recreate || RecreateSwapchain();
				if (needs_recreate) {
					_framebuffer_resized = false;
					if (!RecreateSwapchain()) {
						return; // Window was closed while minimized
					}
				}
			}
		} catch (const vkException&) {
			Destroy();
			throw;
		} catch (const std::invalid_argument&) {
			Destroy();
			throw;
		} catch (const std::runtime_error&) {
			Destroy();
			throw;
		}
	}
#endif
	bool Window::SetWindowIcon(const std::string& path) {
		int img_width, img_height, channels;
		unsigned char* pixels = stbi_load(path.c_str(), &img_width, &img_height, &channels, 4); // Force RGBA

		if (pixels == nullptr) {
			std::cerr << "Failed to load window icon: " << stbi_failure_reason() << std::endl;
			return false;
		} else {
			GLFWimage icon;
			icon.width = img_width;
			icon.height = img_height;
			icon.pixels = pixels;
			glfwSetWindowIcon(_window, 1, &icon);
			stbi_image_free(pixels);
			return true;
		}
	}
#if TEST_DECOUPLE
	void Window::SpinWheel() {
		if (!_wheel_controller) {
			throw std::logic_error("Wheel controller is not initialized");
		}

		int result = _wheel_controller->GetConfig().debug_spin_number;
		if (result == -1) {
			const int end = _table_layout.GetConfig().double_zero ? 37 : 36; // 37 represents American double zero
			static std::random_device rd;
			static std::mt19937 gen(rd());
			std::uniform_int_distribution<int> dist(0, end);
			result = dist(gen);
		}

	#ifdef ROULETTE_DEBUG
		std::cout << "Spinning wheel to land on pocket " << result << std::endl;
	#endif
		_wheel_controller->Spin(result);
		_table_layout.SetWinningPocket(std::nullopt);
		_spin_result = static_cast<Pocket>(result);
		_winning_highlight_active = false;
		_wager_interaction_locked = true;
		_dragged_chip_index.reset();
		_dragged_placed_chip_index.reset();
		_dragged_chip_bounds = { };
		_image_controller.Reset(
			glfwGetMouseButton(_window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
		_table_layout.SetHoveredBet(std::nullopt);
	}

	void Window::SetWheelDefinition(WheelDefinition definition) {
		if (!_wheel_controller) {
			throw std::logic_error("Wheel controller is not initialized");
		}

		_show_wheel_config_window = false;
		_wheel_config_error.clear();
		_pending_wheel_definition = std::move(definition);
	}
#endif
	int Window::ShouldClose() {
		return glfwWindowShouldClose(_window);
	}

	void Window::PollEvents() {
		glfwPollEvents();
	}

	bool Window::ConsumeFramebufferResized() noexcept {
		const bool resized = _framebuffer_resized;
		_framebuffer_resized = false;
		return resized;
	}

	void Window::RequestClose() noexcept {
		glfwSetWindowShouldClose(_window, GLFW_TRUE);
	}

#if TEST_DECOUPLE
	void Window::ApplyPendingWheelDefinition() {
		if (!_pending_wheel_definition) {
			return;
		}

		WheelDefinition definition = std::move(*_pending_wheel_definition);
		_pending_wheel_definition.reset();
		const bool american_layout = definition.layout == WheelLayout::American;
		_wheel_controller->SetWheel(std::move(definition));
		_spin_result.reset();
		_winning_highlight_active = false;
		_wager_interaction_locked = false;
		_dragged_chip_index.reset();
		_dragged_placed_chip_index.reset();
		_dragged_chip_bounds = { };
		_image_controller.Reset(glfwGetMouseButton(_window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
		_table_layout.SetWinningPocket(std::nullopt);

		auto table_config = _table_layout.GetConfig();
		if (table_config.double_zero != american_layout) {
			table_config.double_zero = american_layout;
			_table_layout.SetConfig(table_config);
			ClearChipBets();
		}
	}

	void Window::RecordFrame(VkCommandBuffer cmd, VkExtent2D extent) {
		// Runs after the image is acquired, so UI and drag state only advance for frames that are drawn
		ApplyPendingWheelDefinition();
		_table_layout.Rebuild(static_cast<float>(extent.width), static_cast<float>(extent.height));

		const auto& bet_spots = _table_layout.GetBetSpots();
		std::vector<Rect> wager_bounds;
		wager_bounds.reserve(bet_spots.size());
		for (const BetSpot& bet_spot : bet_spots) {
			wager_bounds.push_back(bet_spot.hit_bounds);
		}

		const auto one_pocket = std::find_if(_table_layout.GetCells().begin(), _table_layout.GetCells().end(),
			[](const TableCell& cell) {
			const auto* pocket = std::get_if<Pocket>(&cell.GetId());
			return pocket != nullptr && *pocket == Pocket::One;
		});

		if (one_pocket == _table_layout.GetCells().end()) {
			throw std::runtime_error("Roulette layout does not contain pocket 1");
		}

		const Rect& pocket_bounds = one_pocket->GetBounds();
		const float chip_display_height =
			ChipLayout::chip_scale * std::min(pocket_bounds.width, pocket_bounds.height);
		_chip_layout->Layout(static_cast<float>(extent.width), static_cast<float>(extent.height),
			_table_layout.GetConfig().margin_bottom, chip_display_height, extent);
		_wheel_controller->Layout(extent, _table_layout.GetConfig().margin_right);
		_wheel_controller->Update(WheelController::Clock::now());

		if (_spin_result && !_winning_highlight_active && _wheel_controller->HasBallLanded()) {
			_table_layout.SetWinningPocket(_spin_result);
			_winning_highlight_active = true;
		}

		if (_wager_interaction_locked) {
			_table_layout.SetHoveredBet(std::nullopt);
		} else {
			UpdateChipDrag(extent, chip_display_height, wager_bounds);
		}

		const auto drift_time = ChipLayout::DriftClock::now();
		_chip_layout->AdvanceDrifts(drift_time, extent, wager_bounds);

		if (_spin_result && _winning_highlight_active && _table_layout.IsWinningHighlightComplete()) {
			_chip_layout->ResolveWinningBets(*_spin_result, bet_spots, chip_display_height,
				extent, drift_time, _dragged_placed_chip_index, _dragged_chip_bounds);
			_dragged_chip_index.reset();
			_dragged_placed_chip_index.reset();
			_dragged_chip_bounds = { };
			_image_controller.Reset(
				glfwGetMouseButton(_window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
			_table_layout.SetHoveredBet(std::nullopt);
			_table_layout.SetWinningPocket(std::nullopt);
			_spin_result.reset();
			_winning_highlight_active = false;
		}

		if (_wager_interaction_locked && !_spin_result && !_chip_layout->HasDriftingChips()) {
			_wager_interaction_locked = false;
			_image_controller.Reset(
				glfwGetMouseButton(_window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
		}

		if (_selected_chip_index) {
			ImageSprite& selected_chip = _chip_layout->GetSprite(*_selected_chip_index);
			const Rect bounds = selected_chip.GetDisplayBounds(extent);
			selected_chip.SetDisplayHeight(chip_display_height * selected_chip_scale);
			selected_chip.SetCenter(
				bounds.x + bounds.width * 0.5F,
				bounds.y + bounds.height * 0.5F - chip_display_height * selected_chip_lift,
				extent);
		}

		// DrawFrame waits for its single in-flight fence before this callback, so prior GPU reads are complete.
		_table_renderer->UpdateInstances(_table_layout);
		_table_renderer->Record(cmd, extent);
		_font_renderer->BeginFrame();

		for (const TableCell& cell : _table_layout.GetCells()) {
			_font_renderer->AddText(cell.GetLabel(), cell.GetBounds(), 20.0F);
		}

		_font_renderer->Record(cmd, extent);
		_wheel_controller->Record(cmd, extent);
		_chip_layout->Record(cmd, extent);
		_chip_layout->RecordCopies(cmd, extent, chip_display_height, wager_bounds, _dragged_placed_chip_index);
		if (_dragged_placed_chip_index) {
			_chip_layout->GetSprite(_chip_layout->GetPlacedChipDenomination(*_dragged_placed_chip_index)).RecordAt(cmd, extent, _dragged_chip_bounds);
		} else if (_dragged_chip_index) {
			_chip_layout->GetSprite(*_dragged_chip_index)
				.RecordAt(cmd, extent, _dragged_chip_bounds);
		}

		RenderUI();
		ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);
	}

	bool Window::RecreateSwapchain() {
		// Swapchain::recreate() blocks while minimized but cannot notice a close request, so check first
		if (!_swapchain.value().WaitForFramebuffer()) {
			return false;
		}

		_swapchain->Recreate();
		ImGui_ImplVulkan_SetMinImageCount(_swapchain->GetImageCount());
		_frame_renderer->Recreate();
		return true;
	}
#endif
	void Window::OnResize() {
		_framebuffer_resized = true;
	}

	void Window::FramebufferResizeCallback(GLFWwindow* window, int, int) {
		auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
		self->_framebuffer_resized = true;
	}
#if TEST_DECOUPLE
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
		const ImVec2 window_center(
			vp->WorkPos.x + vp->WorkSize.x * 0.5F,
			vp->WorkPos.y + vp->WorkSize.y * 0.5F);

		if (ImGui::BeginMainMenuBar()) {
			if (ImGui::BeginMenu("File")) {
				if (ImGui::MenuItem("Close")) {
					glfwSetWindowShouldClose(_window, GLFW_TRUE);
				}
				if (ImGui::MenuItem("Spin", nullptr, false, !_wheel_controller->IsSpinning())) {
					SpinWheel();
				}
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Settings")) {
				if (ImGui::BeginMenu("Layout")) {
					const bool american_layout = _table_layout.GetConfig().double_zero;
					if (ImGui::MenuItem("European", nullptr, !american_layout)) {
						if (american_layout) {
							SetWheelDefinition(
								WheelDefinition::DefaultFor(WheelLayout::European));
						}
					}
					if (ImGui::MenuItem("American", nullptr, american_layout)) {
						if (!american_layout) {
							SetWheelDefinition(
								WheelDefinition::DefaultFor(WheelLayout::American));
						}
					}
					ImGui::EndMenu();
				}
				if (ImGui::BeginMenu("Wheel skin")) {
					const bool is_american = _table_layout.GetConfig().double_zero;
					const WheelSkin active_skin = _wheel_controller->GetSkin();
					if (ImGui::BeginMenu("European", !is_american)) {
						if (ImGui::MenuItem("Black (default)", nullptr, active_skin == WheelSkin::EuropeanBlack)) {
							SetWheelDefinition(WheelDefinition::EuropeanBlack());
						}
						if (ImGui::MenuItem("Silver", nullptr, active_skin == WheelSkin::EuropeanSilver)) {
							SetWheelDefinition(WheelDefinition::EuropeanSilver());
						}
						if (ImGui::MenuItem("Wood", nullptr, active_skin == WheelSkin::EuropeanWood)) {
							SetWheelDefinition(WheelDefinition::EuropeanWood());
						}
						ImGui::EndMenu(); // European
					}
					if (ImGui::BeginMenu("American", is_american)) {
						if (ImGui::MenuItem("Wood 2 (default)", nullptr, active_skin == WheelSkin::AmericanWood2)) {
							SetWheelDefinition(WheelDefinition::AmericanWood());
						}
						if (ImGui::MenuItem("Wood", nullptr, active_skin == WheelSkin::AmericanWood)) {
							SetWheelDefinition(WheelDefinition::AmericanWood());
						}
						ImGui::EndMenu(); // American
					}
					ImGui::EndMenu();     // Wheel
				}
				if (ImGui::BeginMenu("Table skin", false)) {
					ImGui::EndMenu(); // Table
				}
				if (ImGui::BeginMenu("Debug")) {
					if (ImGui::MenuItem("Frame Rate", nullptr, _show_debug_window)) {
						_show_debug_window = !_show_debug_window;
					}
					if (ImGui::MenuItem("Wheel configuration", nullptr, _show_wheel_config_window)) {
						_show_wheel_config_window = !_show_wheel_config_window;
						if (_show_wheel_config_window && _wheel_controller) {
							_wheel_config_draft =
								_wheel_config_has_opened ?
									_wheel_controller->GetConfig() :
									_wheel_controller->GetDefaultConfig();
							_wheel_config_has_opened = true;
							_wheel_config_error.clear();
						}
					}
					ImGui::EndMenu();
				}
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Help")) {
				if (ImGui::MenuItem("License")) {
					_show_license_window = true;
				}
				if (ImGui::MenuItem("About")) {
					_show_about_window = true;
				}
				ImGui::EndMenu();
			}
			ImGui::EndMainMenuBar();
		}

		if (_show_debug_window) {
			ImGui::SetNextWindowPos(window_center, ImGuiCond_FirstUseEver, ImVec2(0.5F, 0.5F));
			if (ImGui::Begin("Debug", &_show_debug_window)) {
				ImGui::Text("Framerate: %.1f FPS", ImGui::GetIO().Framerate);
			}
			ImGui::End();
		}

		if (_show_wheel_config_window) {
			ImGui::SetNextWindowPos(window_center, ImGuiCond_FirstUseEver, ImVec2(0.5F, 0.5F));
			ImGui::SetNextWindowSize(ImVec2(770.0F, 530.0F), ImGuiCond_FirstUseEver);
			if (ImGui::Begin("Wheel Configuration", &_show_wheel_config_window)) {
				if (!_wheel_controller) {
					ImGui::TextUnformatted("Wheel controller is not initialized.");
				} else {
					const auto float_slider_row =
						[this](const char* label, const char* id,
							float& value, float min_value, float max_value, const char* format) {
						ImGui::TableNextRow();
						ImGui::TableNextColumn();
						ImGui::TextUnformatted(label);
						ImGui::TableNextColumn();
						ImGui::SetNextItemWidth(-112.0F);
						bool changed = ImGui::SliderFloat(
							id, &value, min_value, max_value, format);
						ImGui::SameLine();
						ImGui::PushID(id);
						ImGui::SetNextItemWidth(104.0F);
						changed |= ImGui::InputFloat(
							"##ManualValue", &value, 0.0F, 0.0F, format);
						ImGui::PopID();
						if (changed) {
							_wheel_config_error.clear();
						}
						return changed;
					};

					const auto direction_slider_row =
						[this](const char* label, const char* id, float& direction) {
						int direction_index = direction > 0.0F ? 1 : 0;
						ImGui::TableNextRow();
						ImGui::TableNextColumn();
						ImGui::TextUnformatted(label);
						ImGui::TableNextColumn();
						ImGui::SetNextItemWidth(-1.0F);
						if (ImGui::SliderInt(id, &direction_index, 0, 1,
								direction_index == 0 ? "Counterclockwise (-1)" : "Clockwise (+1)")) {
							direction = direction_index == 0 ? -1.0F : 1.0F;
							_wheel_config_error.clear();
						}
					};

					if (ImGui::BeginTable("WheelConfigTable", 2,
							ImGuiTableFlags_BordersInnerV |
								ImGuiTableFlags_RowBg |
								ImGuiTableFlags_ScrollY |
								ImGuiTableFlags_SizingStretchProp,
							ImVec2(0.0F, 460.0F))) {
						ImGui::TableSetupColumn("Configuration", ImGuiTableColumnFlags_WidthFixed, 250.0F);
						ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);

						(void) float_slider_row("Center X in right margin", "##WheelCenterX",
							_wheel_config_draft.center_x_in_right_margin_fraction, 0.0F, 1.0F, "%.3f");
						(void) float_slider_row("Center Y in window", "##WheelCenterY",
							_wheel_config_draft.center_y_in_window_fraction, 0.0F, 1.0F, "%.3f");
						(void) float_slider_row("Wheel diameter fraction", "##WheelDiameter",
							_wheel_config_draft.diameter_in_right_margin_fraction, 0.01F, 1.0F, "%.3f");
						(void) float_slider_row("Rotor diameter fraction (0 = auto)", "##RotorDiameter",
							_wheel_config_draft.rotor_diameter_fraction, 0.0F, 1.0F, "%.3f");
						(void) float_slider_row("Rotor center X offset fraction", "##RotorOffsetX",
							_wheel_config_draft.rotor_offset_x_fraction, -0.5F, 0.5F, "%.3f");
						(void) float_slider_row("Rotor center Y offset fraction", "##RotorOffsetY",
							_wheel_config_draft.rotor_offset_y_fraction, -0.5F, 0.5F, "%.3f");
						ImGui::TableNextRow();
						ImGui::TableNextColumn();
						ImGui::TextUnformatted("Ball initially visible");
						ImGui::TableNextColumn();
						if (ImGui::Checkbox("##BallInitiallyVisible", &_wheel_config_draft.ball_initially_visible)) {
							_wheel_config_error.clear();
						}
						ImGui::TableNextRow();
						ImGui::TableNextColumn();
						ImGui::TextUnformatted("Reset to start position on apply");
						ImGui::TableNextColumn();
						if (ImGui::Checkbox("##ResetToStartPosition",
								&_wheel_config_draft.reset_to_start_position)) {
							_wheel_config_error.clear();
						}
						(void) float_slider_row("Ball start radius fraction", "##BallStartRadius",
							_wheel_config_draft.ball_start_radius_fraction, 0.001F, 0.5F, "%.3f");
						(void) float_slider_row("Ball end radius fraction", "##BallEndRadius",
							_wheel_config_draft.ball_end_radius_fraction, 0.0F, 0.5F, "%.3f");
						(void) float_slider_row("Ball size fraction", "##BallSize",
							_wheel_config_draft.ball_size_fraction, 0.001F, 1.0F, "%.3f");
						(void) float_slider_row("Zero pocket angle (degrees)", "##ZeroPocketAngle",
							_wheel_config_draft.zero_pocket_angle_degrees, -360.0F, 360.0F, "%.1f");
						(void) float_slider_row("Ball start angle (degrees)", "##BallStartAngle",
							_wheel_config_draft.ball_start_angle_degrees, -360.0F, 360.0F, "%.1f");
						(void) float_slider_row("Rotor initial speed", "##RotorInitialSpeed",
							_wheel_config_draft.rotor_initial_speed, 0.01F, 50.0F, "%.2f");
						(void) float_slider_row("Rotor deceleration", "##RotorDeceleration",
							_wheel_config_draft.rotor_deceleration, 0.01F, 20.0F, "%.2f");
						(void) float_slider_row("Ball initial speed", "##BallInitialSpeed",
							_wheel_config_draft.ball_initial_speed, 0.01F, 50.0F, "%.2f");
						(void) float_slider_row("Ball deceleration", "##BallDeceleration",
							_wheel_config_draft.ball_deceleration, 0.01F, 20.0F, "%.2f");
						direction_slider_row("Rotor direction", "##RotorDirection",
							_wheel_config_draft.rotor_direction);
						direction_slider_row("Ball direction", "##BallDirection",
							_wheel_config_draft.ball_direction);
						ImGui::TableNextRow();
						ImGui::TableNextColumn();
						ImGui::TextUnformatted("Forced spin number (-1 = random)");
						ImGui::TableNextColumn();
						const int max_spin_number =
							_wheel_controller->GetLayout() == WheelLayout::American ? 37 : 36;
						ImGui::SetNextItemWidth(-112.0F);
						bool debug_spin_number_changed = ImGui::SliderInt(
							"##DebugSpinNumber",
							&_wheel_config_draft.debug_spin_number,
							-1,
							max_spin_number,
							"%d");
						ImGui::SameLine();
						ImGui::PushID("##DebugSpinNumber");
						ImGui::SetNextItemWidth(104.0F);
						debug_spin_number_changed |= ImGui::InputInt(
							"##ManualValue", &_wheel_config_draft.debug_spin_number, 0, 0);
						ImGui::PopID();
						if (debug_spin_number_changed) {
							_wheel_config_error.clear();
						}
						ImGui::EndTable();
					}

					if (!_wheel_config_error.empty()) {
						ImGui::TextColored(
							ImVec4(1.0F, 0.35F, 0.35F, 1.0F), "%s", _wheel_config_error.c_str());
					}

					if (ImGui::Button("OK")) {
						try {
							_wheel_controller->SetConfig(_wheel_config_draft);
							_wheel_config_draft.reset_to_start_position = false;
							_wheel_config_error.clear();
							_show_wheel_config_window = false;
						} catch (const std::invalid_argument& error) {
							_wheel_config_error = error.what();
						} catch (const std::logic_error& error) {
							_wheel_config_error = error.what();
						}
					}
					ImGui::SameLine();
					if (ImGui::Button("Apply")) {
						try {
							_wheel_controller->SetConfig(_wheel_config_draft);
							_wheel_config_draft.reset_to_start_position = false;
							_wheel_config_error.clear();
						} catch (const std::invalid_argument& error) {
							_wheel_config_error = error.what();
						} catch (const std::logic_error& error) {
							_wheel_config_error = error.what();
						}
					}
					ImGui::SameLine();
					if (ImGui::Button("Default")) {
						_wheel_config_draft = _wheel_controller->GetDefaultConfig();
						_wheel_config_error.clear();
					}
					ImGui::SameLine();
					if (ImGui::Button("Cancel")) {
						_wheel_config_error.clear();
						_show_wheel_config_window = false;
					}
				}
			}
			ImGui::End();
		}

		if (_show_license_window) {
			ImGui::SetNextWindowPos(window_center, ImGuiCond_FirstUseEver, ImVec2(0.5F, 0.5F));
			ImGui::SetNextWindowSize(ImVec2(620.0F, 186.0F), ImGuiCond_FirstUseEver);
			if (ImGui::Begin("License", &_show_license_window)) {
				static char license_text[] =
					"Lucky Zero Deluxe is licensed under the GNU General Public License, version 2\n"
					"see: https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md\n\n"
					"Copyright (C) 2026 metablaster zebal@protonmail.ch\n\n"
					"Fonts, images and various other assets have their own license\n"
					"see: https://github.com/metablaster/lucky-zero-deluxe/blob/master/ASSETS_LICENSE.md\n";
				ImGui::InputTextMultiline("##LicenseText", license_text, sizeof(license_text),
					ImVec2(-1.0F, 150.0F), ImGuiInputTextFlags_ReadOnly);
			}
			ImGui::End();
		}

		if (_show_about_window) {
			ImGui::SetNextWindowPos(window_center, ImGuiCond_FirstUseEver, ImVec2(0.5F, 0.5F));
			ImGui::SetNextWindowSize(ImVec2(378.0F, 100.0F), ImGuiCond_FirstUseEver);
			if (ImGui::Begin("About", &_show_about_window)) {
				static std::string about_text =
					"Lucky Zero Deluxe " + GetVersionString() +
					"\nA roulette game with European and American layouts"
					"\nLanguages used: C++, GLSL"
					"\nLibraries used: GLFW, Vulkan, ImGui, stb";
				ImGui::InputTextMultiline("##AboutText", about_text.data(), about_text.size() + 1,
					ImVec2(-1.0F, 60.0F), ImGuiInputTextFlags_ReadOnly);
			}
			ImGui::End();
		}

		ImGui::Render();
	}

	void Window::ClearChipBets() {
		_chip_layout->ClearTableChips();
		_dragged_chip_index.reset();
		_dragged_placed_chip_index.reset();
		_dragged_chip_bounds = { };
		_image_controller.Reset();
		_table_layout.SetHoveredBet(std::nullopt);
	}

	void Window::UpdateChipDrag(VkExtent2D extent, float chip_display_height,
		const std::vector<Rect>& wager_bounds) {
		double cx = 0.0;
		double cy = 0.0;
		glfwGetCursorPos(_window, &cx, &cy);

		int width = 0;
		int height = 0;
		glfwGetWindowSize(_window, &width, &height);
		const bool pressed = glfwGetMouseButton(_window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;

		if (width == 0 || height == 0 || extent.width == 0 || extent.height == 0) {
			_dragged_chip_index.reset();
			_dragged_placed_chip_index.reset();
			_dragged_chip_bounds = { };
			_image_controller.Reset(pressed);
			_table_layout.SetHoveredBet(std::nullopt);
			return;
		}

		const float ndc_x = static_cast<float>(2.0 * cx / width - 1.0);
		const float ndc_y = static_cast<float>(2.0 * cy / height - 1.0);
		const float cursor_x = (ndc_x + 1.0F) * 0.5F * static_cast<float>(extent.width);
		const float cursor_y = (ndc_y + 1.0F) * 0.5F * static_cast<float>(extent.height);

		std::vector<ImageTarget> targets;
		targets.reserve(ChipLayout::chip_count + _chip_layout->GetPlacedChipCount());
		for (std::size_t index = 0; index < ChipLayout::chip_count; ++index) {
			ImageSprite& sprite = _chip_layout->GetSprite(index);
			targets.push_back({ index, &sprite, sprite.GetDisplayBounds(extent), true, true, true });
		}
		for (std::size_t index = 0; index < _chip_layout->GetPlacedChipCount(); ++index) {
			const std::size_t denomination = _chip_layout->GetPlacedChipDenomination(index);
			ImageSprite& sprite = _chip_layout->GetSprite(denomination);
			targets.push_back({ ChipLayout::chip_count + index,
				&sprite,
				_chip_layout->GetPlacedChipBounds(index, chip_display_height, wager_bounds),
				true,
				true,
				true });
		}

		const ImageControllerFrame interaction = _image_controller.Update(targets,
			cursor_x, cursor_y, pressed, ImGui::GetIO().WantCaptureMouse);
		const ImageInteractionEvent* event = interaction.event ? &*interaction.event : nullptr;

		if (event && event->type == ImageInteractionEvent::Type::Pressed) {
			if (event->target_id < ChipLayout::chip_count) {
				_selected_chip_index = event->target_id;
			}

			_drag_anchor_x = 2.0F * (event->bounds.x + event->bounds.width * 0.5F) / static_cast<float>(extent.width) - 1.0F - ndc_x;
			_drag_anchor_y = 2.0F * (event->bounds.y + event->bounds.height * 0.5F) / static_cast<float>(extent.height) - 1.0F - ndc_y;
		} else if (event && event->type == ImageInteractionEvent::Type::DragStarted) {
			if (event->target_id < ChipLayout::chip_count) {
				_dragged_chip_index = event->target_id;
			} else {
				_dragged_placed_chip_index = event->target_id - ChipLayout::chip_count;
			}
		}

		std::optional<std::size_t> hovered_bet;
		if (_dragged_chip_index || _dragged_placed_chip_index) {
			const std::size_t denomination = _dragged_placed_chip_index ? _chip_layout->GetPlacedChipDenomination(*_dragged_placed_chip_index) : *_dragged_chip_index;
			ImageSprite& sprite = _chip_layout->GetSprite(denomination);

			const float center_x = cursor_x + _drag_anchor_x * 0.5F * static_cast<float>(extent.width);
			const float center_y = cursor_y + _drag_anchor_y * 0.5F * static_cast<float>(extent.height);

			_dragged_chip_bounds = sprite.GetDisplayBoundsAt(center_x, center_y, chip_display_height);
			hovered_bet = _table_layout.BetSpotAt(GetChipHitBounds(_dragged_chip_bounds));

			if (event && event->type == ImageInteractionEvent::Type::DragReleased) {
				const Rect destination_bounds = hovered_bet ? _table_layout.GetBetSpots()[*hovered_bet].hit_bounds : sprite.GetDisplayBounds(extent);
				if (_dragged_placed_chip_index) {
					_chip_layout->StartPlacedChipDrift(*_dragged_placed_chip_index,
						_dragged_chip_bounds, destination_bounds, hovered_bet, extent,
						ChipLayout::DriftClock::now());
					_dragged_placed_chip_index.reset();
				} else {
					_chip_layout->StartDrift(*_dragged_chip_index, _dragged_chip_bounds,
						destination_bounds, hovered_bet, extent, ChipLayout::DriftClock::now());
					_dragged_chip_index.reset();
				}
				_dragged_chip_bounds = { };
			}
		}

		const bool drag_released = event &&
								   event->type == ImageInteractionEvent::Type::DragReleased;
		const bool clicked_placed_chip = event &&
										 event->type == ImageInteractionEvent::Type::Clicked &&
										 event->target_id >= ChipLayout::chip_count;
		if (!_dragged_chip_index && !_dragged_placed_chip_index && !drag_released && !interaction.target_active && _selected_chip_index && !ImGui::GetIO().WantCaptureMouse) {
			hovered_bet = _table_layout.BetSpotAt(cursor_x, cursor_y);

			if (((interaction.just_pressed && event == nullptr) || clicked_placed_chip) &&
				hovered_bet) {
				_chip_layout->PlaceChip(*_selected_chip_index, *hovered_bet);
			}
		} else if (!_dragged_chip_index && !_dragged_placed_chip_index && !drag_released) {
			hovered_bet.reset();
		}

		_table_layout.SetHoveredBet(hovered_bet);
	}
#endif
	void Window::glfwErrorCallback(int code, const char* description) {
		// Can't throw exception in C callback
		std::cerr << "GLFW error " << code << ": " << description << std::endl;
	}
#if TEST_DECOUPLE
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
#endif
	void Window::Destroy() {
#if TEST_DECOUPLE
		if (_context) {
			const VkResult result = vkDeviceWaitIdle(_context->GetDevice());
			if (result != VK_SUCCESS) {
				std::cerr << "Failed to wait for device idle " << string_VkResult(result) << std::endl;
			}

			ShutdownImGui();
		}

		// Reverse dependency order: users of the device go before the device
		_font_renderer.reset();
		_table_renderer.reset();
		_table_pipeline.reset();
		if (_table_pipeline_layout != VK_NULL_HANDLE && _context) {
			vkDestroyPipelineLayout(_context->GetDevice(), _table_pipeline_layout, nullptr);
			_table_pipeline_layout = VK_NULL_HANDLE;
		}

		_cell_mesh.reset();
		_wheel_controller.reset();
		_chip_layout.reset();
		_image_pipeline.reset();
		_frame_renderer.reset();
		_swapchain.reset();
		_context.reset();
#endif
		if (_window != nullptr) {
			glfwDestroyWindow(_window);
			_window = nullptr;
		}
	}
} // namespace roulette
