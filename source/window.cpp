/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/lucky-zero-deluxe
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
#include <GLFW/glfw3.h> // GLFW API
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_vulkan.h>
#include <imgui/imgui.h>
#include <stb/stb_image.h>                // stbi_load, stbi_image_free
#include <vulkan/vk_enum_string_helper.h> // string_VkResult

#include <algorithm>                      // std::find_if, std::min
#include <cmath>                          // std::isfinite
#include <cstddef>                        // offsetof
#include <iostream>                       // std::cerr, std::endl
#include <iterator>                       // std::size
#include <optional>                       // std::nullopt
#include <stdexcept>                      // std::invalid_argument, std::runtime_error
#include <variant>                        // std::get_if
#include <vector>                         // std::vector

namespace roulette {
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

	Window::Window(int width, int height, const std::string& title) {
		if (!std::isfinite(ChipLayout::default_drop_speed) || ChipLayout::default_drop_speed <= 0.0F || !std::isfinite(ChipLayout::default_return_speed) || ChipLayout::default_return_speed <= 0.0F) {
			throw std::invalid_argument("Chip drift speeds must be positive and finite");
		}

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

		SetWindowIcon("assets/icons/roulette_32x32.png");

		glfwSetWindowSizeLimits(_window,
			min_width, min_height, // minimum width, height
			GLFW_DONT_CARE,        // maximum width (no limit)
			GLFW_DONT_CARE);       // maximum height (no limit)

		auto table_config = _table_layout.GetConfig();
		// table_config.double_zero = true;
		_table_layout.SetConfig(table_config);

		try {
			_context.emplace(_window, title);
			_swapchain.emplace(*_context, _window);

			if (!_swapchain.value().WaitForFramebuffer()) {
				destroy();
				throw std::runtime_error("Window closed before it was shown");
			}

			_frame_renderer.emplace(*_context, *_swapchain);
			_chip_layout.emplace(_context->GetPhysicalDevice(), _context->GetDevice(), _context->GetCommandPool(),
				_context->GetGraphicsQueue(), _swapchain->GetRenderPass(), _context->GetPipelineCache(),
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

	void Window::RecordFrame(VkCommandBuffer cmd, VkExtent2D extent) {
		// Runs after the image is acquired, so UI and drag state only advance for frames that are drawn
		_table_layout.rebuild(static_cast<float>(extent.width), static_cast<float>(extent.height));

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

		UpdateChipDrag(extent, chip_display_height, wager_bounds);
		_chip_layout->AdvanceDrifts(ChipLayout::DriftClock::now(), extent, wager_bounds);

		if (_selected_chip_index) {
			ImageRenderer& selected_chip = _chip_layout->GetRenderer(*_selected_chip_index);
			const Rect bounds = selected_chip.GetDisplayBounds(extent);
			selected_chip.SetDisplayHeight(chip_display_height * selected_chip_scale);
			selected_chip.SetCenter(
				bounds.x + bounds.width * 0.5F,
				bounds.y + bounds.height * 0.5F - chip_display_height * selected_chip_lift,
				extent);
		}

		// DrawFrame waits for its single in-flight fence before this callback, so prior GPU reads are complete.
		_table_renderer->UpdateInstances(_table_layout);
		_table_renderer->record(cmd, extent);
		_font_renderer->BeginFrame();

		for (const TableCell& cell : _table_layout.GetCells()) {
			_font_renderer->AddText(cell.GetLabel(), cell.GetBounds(), 20.0F);
		}

		_font_renderer->Record(cmd, extent);
		_chip_layout->Record(cmd, extent);
		_chip_layout->RecordCopies(cmd, extent, chip_display_height, wager_bounds,
			_dragged_placed_chip_index);
		if (_dragged_placed_chip_index) {
			_chip_layout->GetRenderer(
							_chip_layout->GetPlacedChipDenomination(*_dragged_placed_chip_index))
				.RecordAt(cmd, extent, _dragged_chip_bounds);
		} else if (_dragged_chip_index) {
			_chip_layout->GetRenderer(*_dragged_chip_index)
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
		const ImVec2 window_center(
			vp->WorkPos.x + vp->WorkSize.x * 0.5F,
			vp->WorkPos.y + vp->WorkSize.y * 0.5F);

		if (ImGui::BeginMainMenuBar()) {
			if (ImGui::BeginMenu("File")) {
				if (ImGui::MenuItem("Close")) {
					glfwSetWindowShouldClose(_window, GLFW_TRUE);
				}
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Settings")) {
				if (ImGui::BeginMenu("Layout")) {
					const bool american_layout = _table_layout.GetConfig().double_zero;
					if (ImGui::MenuItem("European", nullptr, !american_layout)) {
						if (american_layout) {
							auto config = _table_layout.GetConfig();
							config.double_zero = false;
							_table_layout.SetConfig(config);
							ClearChipBets();
						}
					}
					if (ImGui::MenuItem("American", nullptr, american_layout)) {
						if (!american_layout) {
							auto config = _table_layout.GetConfig();
							config.double_zero = true;
							_table_layout.SetConfig(config);
							ClearChipBets();
						}
					}
					ImGui::EndMenu();
				}
				ImGui::MenuItem("Debug", nullptr, &_show_debug_window);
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

		if (_show_license_window) {
			ImGui::SetNextWindowPos(window_center, ImGuiCond_FirstUseEver, ImVec2(0.5F, 0.5F));
			ImGui::SetNextWindowSize(ImVec2(730.0F, 186.0F), ImGuiCond_FirstUseEver);
			if (ImGui::Begin("License", &_show_license_window)) {
				static char license_text[] =
					"Lucky Zero Deluxe is licensed under the GNU General Public License, version 2\n"
					"See: https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md\n"
					"Copyright (C) 2026 metablaster zebal@protonmail.ch\n"
					"Encode Sans Condensed font is licensed under the SIL Open Font License, version 1.1\n"
					"See: https://github.com/expo/google-fonts/blob/main/font-packages/encode-sans-condensed/LICENSE_FONT\n"
					"Copyright 2012 The Encode Project Authors (impallari@gmail.com)\n"
					"Undo arrow icon license: https://icon-icons.com/licenses/free-personal\n"
					"Remover icon by Double-J Design\n"
					"See: license: https://creativecommons.org/licenses/by/4.0/\n"
					"Source: https://icon-icons.com/icon/block/20022";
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
		_pressed_chip_index.reset();
		_dragged_placed_chip_index.reset();
		_pressed_placed_chip_index.reset();
		_dragged_chip_bounds = { };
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
			_pressed_chip_index.reset();
			_pressed_placed_chip_index.reset();
			_dragged_chip_bounds = { };
			_table_layout.SetHoveredBet(std::nullopt);
			_left_mouse_pressed_last_frame = pressed;
			return;
		}

		const bool was_dragging = _dragged_chip_index.has_value() ||
								  _dragged_placed_chip_index.has_value();
		const bool just_pressed = pressed && !_left_mouse_pressed_last_frame;
		const bool mouse_just_released = !pressed && _left_mouse_pressed_last_frame;
		const bool drag_just_released = was_dragging && !pressed;
		const bool placed_chip_click = mouse_just_released &&
									   _pressed_placed_chip_index.has_value() &&
									   !was_dragging;
		const float ndc_x = static_cast<float>(2.0 * cx / width - 1.0);
		const float ndc_y = static_cast<float>(2.0 * cy / height - 1.0);
		const float cursor_x = (ndc_x + 1.0F) * 0.5F * static_cast<float>(extent.width);
		const float cursor_y = (ndc_y + 1.0F) * 0.5F * static_cast<float>(extent.height);

		// The WantCaptureMouse check stops a drag from starting when the click lands on an ImGui control.
		// Once a drag has started, it continues even if the cursor moves over the controls
		if (just_pressed && !was_dragging && !ImGui::GetIO().WantCaptureMouse) {
			_pressed_placed_chip_index = _chip_layout->FindPlacedChipAt(
				cursor_x, cursor_y, chip_display_height, wager_bounds);
			if (_pressed_placed_chip_index) {
				const std::size_t denomination =
					_chip_layout->GetPlacedChipDenomination(*_pressed_placed_chip_index);
				const Rect& target = wager_bounds.at(
					_chip_layout->GetPlacedChipBetIndex(*_pressed_placed_chip_index));
				const Rect bounds = _chip_layout->GetRenderer(denomination).GetDisplayBoundsAt(target.x + target.width * 0.5F, target.y + target.height * 0.5F, chip_display_height);
				_drag_anchor_x = 2.0F * (bounds.x + bounds.width * 0.5F) / static_cast<float>(extent.width) - 1.0F - ndc_x;
				_drag_anchor_y = 2.0F * (bounds.y + bounds.height * 0.5F) / static_cast<float>(extent.height) - 1.0F - ndc_y;
				_press_cursor_x = cx;
				_press_cursor_y = cy;
			} else {
				for (std::size_t index = 0; index < ChipLayout::chip_count; ++index) {
					if (_chip_layout->GetRenderer(index).contains(ndc_x, ndc_y, extent)) {
						_pressed_chip_index = index;
						_selected_chip_index = index;
						const Rect bounds = _chip_layout->GetRenderer(index).GetDisplayBounds(extent);
						_drag_anchor_x = 2.0F * (bounds.x + bounds.width * 0.5F) / static_cast<float>(extent.width) - 1.0F - ndc_x;
						_drag_anchor_y = 2.0F * (bounds.y + bounds.height * 0.5F) / static_cast<float>(extent.height) - 1.0F - ndc_y;
						_press_cursor_x = cx;
						_press_cursor_y = cy;
						break;
					}
				}
			}
		}

		if (pressed && _pressed_placed_chip_index && !_dragged_placed_chip_index) {
			constexpr double drag_threshold_px = 5.0;
			const double dx = cx - _press_cursor_x;
			const double dy = cy - _press_cursor_y;

			if (dx * dx + dy * dy >= drag_threshold_px * drag_threshold_px) {
				_dragged_placed_chip_index = _pressed_placed_chip_index;
				_pressed_placed_chip_index.reset();
			}
		} else if (pressed && _pressed_chip_index && !_dragged_chip_index) {
			constexpr double drag_threshold_px = 5.0;
			const double dx = cx - _press_cursor_x;
			const double dy = cy - _press_cursor_y;

			if (dx * dx + dy * dy >= drag_threshold_px * drag_threshold_px) {
				_dragged_chip_index = _pressed_chip_index;
				_pressed_chip_index.reset();
			}
		}

		std::optional<std::size_t> hovered_bet;
		if (_dragged_chip_index || _dragged_placed_chip_index) {
			const std::size_t denomination = _dragged_placed_chip_index ? _chip_layout->GetPlacedChipDenomination(*_dragged_placed_chip_index) : *_dragged_chip_index;
			ImageRenderer& renderer = _chip_layout->GetRenderer(denomination);

			const float center_x = cursor_x + _drag_anchor_x * 0.5F * static_cast<float>(extent.width);
			const float center_y = cursor_y + _drag_anchor_y * 0.5F * static_cast<float>(extent.height);

			_dragged_chip_bounds = renderer.GetDisplayBoundsAt(center_x, center_y, chip_display_height);
			hovered_bet = _table_layout.BetSpotAt(GetChipHitBounds(_dragged_chip_bounds));

			if (drag_just_released) {
				const Rect destination_bounds = hovered_bet ? _table_layout.GetBetSpots()[*hovered_bet].hit_bounds : renderer.GetDisplayBounds(extent);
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

		if (!_dragged_chip_index && !_dragged_placed_chip_index && !drag_just_released && !_pressed_chip_index && _selected_chip_index && !ImGui::GetIO().WantCaptureMouse) {
			ImageRenderer& renderer = _chip_layout->GetRenderer(*_selected_chip_index);
			const Rect preview_bounds = renderer.GetDisplayBoundsAt(cursor_x, cursor_y, chip_display_height);
			hovered_bet = _table_layout.BetSpotAt(GetChipHitBounds(preview_bounds));

			if (just_pressed && !_pressed_placed_chip_index && hovered_bet) {
				_chip_layout->PlaceChip(*_selected_chip_index, *hovered_bet);
			} else if (placed_chip_click && hovered_bet) {
				_chip_layout->PlaceChip(*_selected_chip_index, *hovered_bet);
			}
		} else if (!_dragged_chip_index && !_dragged_placed_chip_index && !drag_just_released) {
			hovered_bet.reset();
		}

		if (!pressed) {
			_pressed_chip_index.reset();
			_pressed_placed_chip_index.reset();
		}

		_table_layout.SetHoveredBet(hovered_bet);
		_left_mouse_pressed_last_frame = pressed;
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
		_table_renderer.reset();
		_table_pipeline.reset();
		if (_table_pipeline_layout != VK_NULL_HANDLE && _context) {
			vkDestroyPipelineLayout(_context->GetDevice(), _table_pipeline_layout, nullptr);
			_table_pipeline_layout = VK_NULL_HANDLE;
		}

		_cell_mesh.reset();
		_chip_layout.reset();
		_frame_renderer.reset();
		_swapchain.reset();
		_context.reset();

		if (_window != nullptr) {
			glfwDestroyWindow(_window);
			_window = nullptr;
		}
	}
} // namespace roulette
