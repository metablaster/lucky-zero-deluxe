/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file GuiRenderer.cpp
 * @brief GuiRenderer class definition
 */

#include "pch.hpp"            // Precompiled header

#include "GuiRenderer.hpp"    // Main header

#include "TableCell.hpp"      // winning_blink_duration, winning_blink_phase
#include "VulkanRenderer.hpp" // VulkanRenderer
#include "exception.hpp"      // vkException
#include "game.hpp"           // Game
#include "version.hpp"        // Version information
#include "version.hpp"        // Project version
#include "window.hpp"         // Window

#ifndef GLFW_INCLUDE_VULKAN
	#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>                       // TODO: Why?
#include <imgui/backends/imgui_impl_glfw.h>   // ImGui_ImplGlfw_InitForVulkan
#include <imgui/backends/imgui_impl_vulkan.h> // ImGui_ImplVulkan_Init
#include <imgui/imgui.h>                      // ImGui API
#include <vulkan/vk_enum_string_helper.h>     // string_VkResult

#include <iterator>                           // std::size
#include <source_location>                    // std::source_location
#include <stdexcept>                          // std::invalid_argument, std::runtime_error

namespace roulette {
	GuiRenderer::GuiRenderer(Window& window, VulkanRenderer& renderer, Game& game) :
		_window(window),
		_renderer(renderer),
		_game(game) {
		VulkanContext& context = renderer.GetContext();
		const VkDevice device = context.GetDevice();

		const VkDescriptorPoolSize pool_sizes[] = {
			{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 16 }
		};

		VkDescriptorPoolCreateInfo pool_info{ };
		pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
		pool_info.maxSets = 16;
		pool_info.poolSizeCount = static_cast<std::uint32_t>(std::size(pool_sizes));
		pool_info.pPoolSizes = pool_sizes;

		const VkResult result = vkCreateDescriptorPool(device, &pool_info, nullptr, &_imgui_pool);
		if (result != VK_SUCCESS) {
			throw vkException("Failed to create ImGui descriptor pool", result);
		}

		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		_imgui_context_created = true;
		ImGui::StyleColorsDark();

		if (!ImGui_ImplGlfw_InitForVulkan(window.GetHandle(), true)) {
			Destroy();
			throw std::runtime_error("Failed to initialize ImGui GLFW backend");
		}
		_glfw_backend_initialized = true;

		Swapchain& swapchain = renderer.GetSwapchain();
		ImGui_ImplVulkan_InitInfo init_info{ };
		init_info.Instance = context.GetInstance();
		init_info.PhysicalDevice = context.GetPhysicalDevice();
		init_info.Device = device;
		init_info.QueueFamily = context.GetGraphicsFamily();
		init_info.Queue = context.GetGraphicsQueue();
		init_info.DescriptorPool = _imgui_pool;
		init_info.MinImageCount = swapchain.GetImageCount();
		init_info.ImageCount = swapchain.GetImageCount();
		init_info.Subpass = 0;
		init_info.MSAASamples = VK_SAMPLE_COUNT_1_BIT;

		// Render pass survives swapchain recreation
		_imgui_initialized = ImGui_ImplVulkan_Init(&init_info, swapchain.GetRenderPass());
		if (!_imgui_initialized) {
			throw std::runtime_error("Failed to initialize ImGui vulkan backend");
		}

		ImGuiIO& io = ImGui::GetIO();
		// io.FontGlobalScale = 1.25F; // 125% size
		// The built-in ProggyClean font is about 13 pixels
		io.Fonts->AddFontFromFileTTF("assets/fonts/Encode_Sans_Condensed/EncodeSansCondensed-Regular.ttf", 15.0F);
	}

	GuiRenderer::~GuiRenderer() {
		Destroy();
	}

	void GuiRenderer::Render(VkCommandBuffer cmd) {
		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();
		RenderUI();
		ImGui::Render();
		ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);
	}

	void GuiRenderer::SetMinImageCount(std::uint32_t count) {
		ImGui_ImplVulkan_SetMinImageCount(count);
	}

	void GuiRenderer::RenderUI() {
		ImGuiViewport* viewport = ImGui::GetMainViewport();

		DrawMainMenuBar();

		if (_show_status_window) {
			DrawStatusWindow(viewport);
		}
		if (_show_controlls_window) {
			DrawControlsWindow(viewport);
		}
		if (_show_chip_animations_window) {
			DrawChipAnimationsWindow(viewport);
		}
		if (_show_table_animations_window) {
			DrawTableAnimationsWindow(viewport);
		}
		if (_show_fps_window) {
			DrawFpsWindow(viewport);
		}
		if (_show_wheel_config_window) {
			DrawWheelConfigWindow(viewport);
		}
		if (_show_license_window) {
			DrawLicenseWindow(viewport);
		}
		if (_show_about_window) {
			DrawAboutWindow(viewport);
		}

		DrawTooltip();
	}

	void GuiRenderer::DrawMainMenuBar() {
		if (ImGui::BeginMainMenuBar()) {
			if (ImGui::BeginMenu("File")) {
				if (ImGui::MenuItem("Close")) {
					_window.RequestClose();
				}
				if (ImGui::MenuItem("Save", nullptr, false, false)) {
				}
				if (ImGui::MenuItem("Load", nullptr, false, false)) {
				}
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("View")) {
				if (ImGui::MenuItem("Status", nullptr, false)) {
					_show_status_window = true;
				}
				if (ImGui::MenuItem("Controls", nullptr, false)) {
					_show_controlls_window = true;
				}
				bool is_full_screen = _window.IsFullScreen();
				if (ImGui::MenuItem("Full screen", nullptr, &is_full_screen)) {
					if (_window.IsFullScreen()) {
						_window.ExitFullScreen(_window.GetHandle());
					} else {
						_window.EnterFullScreen();
					}
				}
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Game")) {
				if (ImGui::MenuItem("Spin", nullptr, false, _game.IsSpinEnabled())) {
					_game.SpinWheel();
				}
				if (ImGui::MenuItem("Undo", nullptr, false, _game.IsUndoEnabled())) {
					_game.UndoBet();
				}
				if (ImGui::MenuItem("Redo", nullptr, false, _game.IsRedoEnabled())) {
					_game.RedoBet();
				}
				if (ImGui::MenuItem("Rebet", nullptr, false, _game.IsRebetEnabled())) {
					_game.Rebet();
				}
				if (ImGui::MenuItem("Clear", nullptr, false, _game.IsClearEnabled())) {
					_game.ClearBets();
				}
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Settings")) {
				if (ImGui::BeginMenu("Layout")) {
					LayoutConfig config = _game.GetTableLayout().GetConfig();
					const bool american_layout = config.double_zero;
					if (ImGui::MenuItem("European", nullptr, !american_layout, american_layout)) {
						_show_wheel_config_window = false;
						_wheel_config_error.clear();
						config.double_zero = false;
						_game.SetTableLayout(config);
					}
					if (ImGui::MenuItem("American", nullptr, american_layout, !american_layout)) {
						_show_wheel_config_window = false;
						_wheel_config_error.clear();
						config.double_zero = true;
						_game.SetTableLayout(config);
					}
					ImGui::EndMenu();
				}

				const WheelController& wheel = _game.GetWheelController();
				const WheelSkin active_skin = wheel.GetSkin();
				if (_game.GetTableLayout().GetConfig().double_zero) {
					if (ImGui::BeginMenu("Wheel skin")) {
						if (ImGui::MenuItem("Wood 2 (default)", nullptr,
								active_skin == WheelSkin::AmericanWood2)) {
							_show_wheel_config_window = false;
							_wheel_config_error.clear();
							_game.SetWheelDefinition(WheelDefinition::AmericanWood2());
						}
						if (ImGui::MenuItem("Wood", nullptr,
								active_skin == WheelSkin::AmericanWood)) {
							_show_wheel_config_window = false;
							_wheel_config_error.clear();
							_game.SetWheelDefinition(WheelDefinition::AmericanWood());
						}
						ImGui::EndMenu();
					}
				} else if (ImGui::BeginMenu("Wheel skin")) {
					if (ImGui::MenuItem("Black (default)", nullptr,
							active_skin == WheelSkin::EuropeanBlack)) {
						_show_wheel_config_window = false;
						_wheel_config_error.clear();
						_game.SetWheelDefinition(WheelDefinition::EuropeanBlack());
					}
					if (ImGui::MenuItem("Silver", nullptr,
							active_skin == WheelSkin::EuropeanSilver)) {
						_show_wheel_config_window = false;
						_wheel_config_error.clear();
						_game.SetWheelDefinition(WheelDefinition::EuropeanSilver());
					}
					if (ImGui::MenuItem("Wood", nullptr,
							active_skin == WheelSkin::EuropeanWood)) {
						_show_wheel_config_window = false;
						_wheel_config_error.clear();
						_game.SetWheelDefinition(WheelDefinition::EuropeanWood());
					}
					ImGui::EndMenu();
				}
				if (ImGui::BeginMenu("Table skin", false)) {
					ImGui::EndMenu();
				}
				if (ImGui::BeginMenu("Audio")) {
					if (ImGui::BeginMenu("Narrator", true)) {
						if (ImGui::MenuItem("Male", nullptr, _game.audio_settings.use_male_narator)) {
							_game.audio_settings.use_male_narator = true;
						}
						if (ImGui::MenuItem("Female", nullptr, !_game.audio_settings.use_male_narator)) {
							_game.audio_settings.use_male_narator = false;
						}
						ImGui::EndMenu();
					}
					ImGui::EndMenu();
				}
				if (ImGui::BeginMenu("Animation")) {
					if (ImGui::MenuItem("Chips", nullptr, &_show_chip_animations_window)) { }
					if (ImGui::MenuItem("Table", nullptr, &_show_table_animations_window)) { }
					ImGui::EndMenu();
				}
				if (ImGui::BeginMenu("Debug")) {
					if (ImGui::MenuItem("Frame Rate", nullptr, _show_fps_window)) {
						_show_fps_window = !_show_fps_window;
					}
					if (ImGui::MenuItem("Wheel configuration", nullptr, _show_wheel_config_window)) {
						_show_wheel_config_window = !_show_wheel_config_window;
						if (_show_wheel_config_window) {
							_wheel_config_draft = _wheel_config_has_opened ?
													  wheel.GetConfig() :
													  wheel.GetDefaultConfig();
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
	}

	void GuiRenderer::DrawStatusWindow(ImGuiViewport* viewport) {
		auto& model = _game.GetModel();

		const ImGuiStyle& style = ImGui::GetStyle();

		const std::string bankroll = model.GetBankrollString();
		const std::string bet = model.GetTotalBetString();
		const std::string win = _game.GetLastSpinWinningsString();
		const std::string lose = _game.GetLastSpinLosesString();

		// CalcTextSize uses whichever font is active when it runs, so if you change the font size or swap fonts later
		// (for example, on a DPI change or a settings change), the cached widths will be wrong. Remove static if that happens.
		static const float label_width = std::max(ImGui::CalcTextSize("Bankroll").x, ImGui::CalcTextSize("Bet").x);
		static const float label2_width = std::max(ImGui::CalcTextSize("Win").x, ImGui::CalcTextSize("Lose").x);
		const float value_width = std::max(ImGui::CalcTextSize(bankroll.c_str()).x, ImGui::CalcTextSize(bet.c_str()).x);
		const float value2_width = std::max(ImGui::CalcTextSize(win.c_str()).x, ImGui::CalcTextSize(lose.c_str()).x);

		// Grow-only, never narrower than the widest layout shown so far
		const float required_w = label_width + value_width + 24.0F + label2_width + value2_width
			+ style.CellPadding.x * 10.0F + style.WindowPadding.x * 2.0F;
		_status_min_width = std::max(_status_min_width, required_w);

		ImGui::SetNextWindowSizeConstraints(
			ImVec2(_status_min_width, 0.0F),
			ImVec2(FLT_MAX, FLT_MAX));

		ImGui::SetNextWindowPos(
			ImVec2(viewport->WorkPos.x + viewport->WorkSize.x, viewport->WorkPos.y),
			ImGuiCond_FirstUseEver, ImVec2(1.0F, 0.0F)
		);

		ImGui::Begin("Status", &_show_status_window, ImGuiWindowFlags_AlwaysAutoResize);

		const ImGuiTableFlags flags = ImGuiTableFlags_SizingFixedFit;
		if (ImGui::BeginTable("StatusTable", 5, flags)) {
			ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, label_width);
			ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthFixed, value_width);
			ImGui::TableSetupColumn("Spacer", ImGuiTableColumnFlags_WidthFixed, 24.0F);
			ImGui::TableSetupColumn("Label2", ImGuiTableColumnFlags_WidthFixed, label2_width);
			ImGui::TableSetupColumn("Value2", ImGuiTableColumnFlags_WidthFixed, value2_width);

			const auto label_cell = [](const char* text) {
				ImGui::TableNextColumn();
				ImGui::TextUnformatted(text);
			};

			const auto value_cell = [](const std::string& value, float column_width) {
				ImGui::TableNextColumn();
				const float text_width = ImGui::CalcTextSize(value.c_str()).x;
				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0F, column_width - text_width));
				ImGui::TextUnformatted(value.c_str());
			};

			const auto spacer_cell = []() {
				ImGui::TableNextColumn();
			};

			ImGui::TableNextRow();
			label_cell("Bankroll");
			value_cell(bankroll, value_width);
			spacer_cell();
			label_cell("Win");
			value_cell(win, value2_width);

			ImGui::TableNextRow();
			label_cell("Bet");
			value_cell(bet, value_width);
			spacer_cell();
			label_cell("Lose");
			value_cell(lose, value2_width);

			ImGui::EndTable();
		}

		ClampWindowToViewport(viewport);
		ImGui::End();
	}

	bool GuiRenderer::ColoredButton(const char* label, const ImVec2& size,
		ImVec4 normal, ImVec4 hovered, ImVec4 active, bool enabled) {
		ImGui::PushStyleColor(ImGuiCol_Button, normal);
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hovered);
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, active);
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0F, 1.0F, 1.0F, 1.0F));

		// Disabled buttons are greyed out and ignore clicks
		ImGui::BeginDisabled(!enabled);
		const bool clicked = ImGui::Button(label, size);
		ImGui::EndDisabled();

		ImGui::PopStyleColor(4);
		return clicked;
	}

	void GuiRenderer::DrawControlsWindow(ImGuiViewport* viewport) {
		const float pos_x = viewport->WorkPos.x + viewport->WorkSize.x - 20.0F;
		const float pos_y = viewport->WorkPos.y + viewport->WorkSize.y - 20.0F;
		const ImVec2 anchor(1.0F, 1.0F); // Anchor the window's bottom-right corner
		ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_FirstUseEver, anchor);

		const ImVec2 window_wize(340.0F, 70.0F);
		ImGui::SetNextWindowSize(window_wize, ImGuiCond_FirstUseEver);

		const ImVec2 min_size(210.0F, 55.0F);
		const ImVec2 max_size(viewport->WorkSize.x, viewport->WorkSize.y);
		ImGui::SetNextWindowSizeConstraints(min_size, max_size);

		const bool visible = ImGui::Begin("Controls", &_show_controlls_window);
		if (visible) {
			// ImGui::SetWindowFontScale(1.25F);

			const ImGuiStyle& style = ImGui::GetStyle();
			const ImVec2 avail = ImGui::GetContentRegionAvail();

			constexpr int button_count = 5;
			const float button_width = (avail.x - (button_count - 1) * style.ItemSpacing.x) / button_count;
			const ImVec2 button_size(button_width, avail.y);

			if (ColoredButton("Spin", button_size,
					ImVec4(0.15F, 0.60F, 0.20F, 1.0F),
					ImVec4(0.25F, 0.75F, 0.30F, 1.0F),
					ImVec4(0.10F, 0.45F, 0.14F, 1.0F),
					_game.IsSpinEnabled())) {
				_game.SpinWheel();
			}
			ImGui::SameLine();
			if (ColoredButton("Undo", button_size,
					ImVec4(0.15F, 0.35F, 0.80F, 1.0F),
					ImVec4(0.25F, 0.45F, 0.95F, 1.0F),
					ImVec4(0.10F, 0.25F, 0.60F, 1.0F),
					_game.IsUndoEnabled())) {
				_game.UndoBet();
			}
			ImGui::SameLine();
			if (ColoredButton("Redo", button_size,
					ImVec4(0.15F, 0.35F, 0.80F, 1.0F),
					ImVec4(0.25F, 0.45F, 0.95F, 1.0F),
					ImVec4(0.10F, 0.25F, 0.60F, 1.0F),
					_game.IsRedoEnabled())) {
				_game.RedoBet();
			}
			ImGui::SameLine();
			if (ColoredButton("Rebet", button_size,
					ImVec4(0.85F, 0.65F, 0.10F, 1.0F),
					ImVec4(0.95F, 0.75F, 0.20F, 1.0F),
					ImVec4(0.70F, 0.50F, 0.08F, 1.0F),
					_game.IsRebetEnabled())) {
				_game.Rebet();
			}
			ImGui::SameLine();
			if (ColoredButton("Clear", button_size,
					ImVec4(0.80F, 0.15F, 0.15F, 1.0F),
					ImVec4(0.95F, 0.25F, 0.25F, 1.0F),
					ImVec4(0.60F, 0.10F, 0.10F, 1.0F),
					_game.IsClearEnabled())) {
				_game.ClearBets();
			}
			// Restore before End() if other content follows
			// ImGui::SetWindowFontScale(1.0F);
		}

		ClampWindowToViewport(viewport);
		ImGui::End();
	}

	void GuiRenderer::DrawChipAnimationsWindow(ImGuiViewport* viewport) {
		const ImVec2 window_center(
			viewport->WorkPos.x + viewport->WorkSize.x * 0.5F,
			viewport->WorkPos.y + viewport->WorkSize.y * 0.5F);

		ImGui::SetNextWindowPos(window_center, ImGuiCond_FirstUseEver, ImVec2(0.5F, 0.5F));
		ImGui::SetNextWindowSize(ImVec2(450.0F, 125.0F), ImGuiCond_FirstUseEver);
		if (ImGui::Begin("Chip animations (pixels per second)", &_show_chip_animations_window)) {
			auto& chip_layout = _game.GetChipLayout();

			if (ImGui::BeginTable("SettingsTable", 2, ImGuiTableFlags_SizingStretchProp)) {
				ImGui::TableSetupColumn("Setting", ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableHeadersRow();

				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::TextUnformatted("Drop speed");
				ImGui::TableNextColumn();
				ImGui::SetNextItemWidth(-1.0F);

				float drop_speed = chip_layout.GetDropSpeed();
				if (ImGui::SliderFloat("##DropSpeed", &drop_speed, ChipLayout::min_drop_speed, ChipLayout::max_drop_speed, "%.0f")) {
					chip_layout.SetDropSpeed(drop_speed);
				}

				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::TextUnformatted("Return speed");
				ImGui::TableNextColumn();
				ImGui::SetNextItemWidth(-1.0F);

				float return_speed = chip_layout.GetReturnSpeed();
				if (ImGui::SliderFloat("##ReturnSpeed", &return_speed, ChipLayout::min_return_speed, ChipLayout::max_return_speed, "%.0f")) {
					chip_layout.SetReturnSpeed(return_speed);
				}

				ImGui::EndTable();
			}
			if (ImGui::Button("OK")) {
				_show_chip_animations_window = false;
			}
			ImGui::SameLine();
			if (ImGui::Button("Default")) {
				chip_layout.SetDropSpeed(ChipLayout::default_drop_speed);
				chip_layout.SetReturnSpeed(ChipLayout::default_return_speed);
			}
		}

		ClampWindowToViewport(viewport);
		ImGui::End();
	}

	void GuiRenderer::DrawTableAnimationsWindow(ImGuiViewport* viewport) {
		const ImVec2 window_center(
			viewport->WorkPos.x + viewport->WorkSize.x * 0.5F,
			viewport->WorkPos.y + viewport->WorkSize.y * 0.5F);

		ImGui::SetNextWindowPos(window_center, ImGuiCond_FirstUseEver, ImVec2(0.5F, 0.5F));
		ImGui::SetNextWindowSize(ImVec2(450.0F, 125.0F), ImGuiCond_FirstUseEver);

		if (ImGui::Begin("Table cell winning blink animation", &_show_table_animations_window)) {
			if (ImGui::BeginTable("SettingsTable", 2, ImGuiTableFlags_SizingStretchProp)) {
				ImGui::TableSetupColumn("Setting", ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableHeadersRow();

				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::TextUnformatted("Blink duration");
				ImGui::TableNextColumn();
				ImGui::SetNextItemWidth(-1.0F);

				auto blink_duration = TableCell::GetWinningBlinkDuration();
				int total_seconds = static_cast<int>(blink_duration.count());
				if (ImGui::SliderInt("Blink duration", &total_seconds,
						static_cast<int>(TableCell::min_winning_blink_duration.count()),
						static_cast<int>(TableCell::max_winning_blink_duration.count()), "%d s")) {
					TableCell::SetWinningBlinkDuration(TableCell::seconds{ total_seconds });
				}

				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::TextUnformatted("Blink phase");
				ImGui::TableNextColumn();
				ImGui::SetNextItemWidth(-1.0F);

				auto phase_duration = TableCell::GetWinningBlinkPhase();
				int phase_milliseconds = static_cast<int>(phase_duration.count());
				if (ImGui::SliderInt("Blink phase", &phase_milliseconds,
						static_cast<int>(TableCell::min_winning_blink_phase.count()),
						static_cast<int>(TableCell::max_winning_blink_phase.count()), "%d ms")) {
					TableCell::SetWinningBlinkPhase(TableCell::milliseconds{ phase_milliseconds });
				}

				ImGui::EndTable();
			}
			if (ImGui::Button("OK")) {
				_show_table_animations_window = false;
			}
			ImGui::SameLine();
			if (ImGui::Button("Default")) {
				TableCell::SetWinningBlinkDuration(TableCell::default_winning_blink_duration);
				TableCell::SetWinningBlinkPhase(TableCell::default_winning_blink_phase);
			}
		}

		ClampWindowToViewport(viewport);
		ImGui::End();
	}

	void GuiRenderer::DrawFpsWindow(ImGuiViewport* viewport) {
		const ImVec2 window_center(
			viewport->WorkPos.x + viewport->WorkSize.x * 0.5F,
			viewport->WorkPos.y + viewport->WorkSize.y * 0.5F);

		ImGui::SetNextWindowPos(window_center, ImGuiCond_FirstUseEver, ImVec2(0.5F, 0.5F));
		if (ImGui::Begin("Debug", &_show_fps_window)) {
			ImGui::Text("Framerate: %.1f FPS", ImGui::GetIO().Framerate);
		}

		ClampWindowToViewport(viewport);
		ImGui::End();
	}

	void GuiRenderer::DrawWheelConfigWindow(ImGuiViewport* viewport) {
		const ImVec2 window_center(
			viewport->WorkPos.x + viewport->WorkSize.x * 0.5F,
			viewport->WorkPos.y + viewport->WorkSize.y * 0.5F);
		WheelController& wheel = _game.GetWheelController();

		ImGui::SetNextWindowPos(window_center, ImGuiCond_FirstUseEver, ImVec2(0.5F, 0.5F));
		ImGui::SetNextWindowSize(ImVec2(770.0F, 530.0F), ImGuiCond_FirstUseEver);

		if (ImGui::Begin("Wheel Configuration", &_show_wheel_config_window)) {
			const auto float_slider_row =
				[this](const char* label, const char* id, float& value,
					float min_value, float max_value, const char* format) {
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::TextUnformatted(label);
				ImGui::TableNextColumn();
				ImGui::SetNextItemWidth(-112.0F);
				bool changed = ImGui::SliderFloat(id, &value, min_value, max_value, format);
				ImGui::SameLine();
				ImGui::PushID(id);
				ImGui::SetNextItemWidth(104.0F);
				changed |= ImGui::InputFloat("##ManualValue", &value, 0.0F, 0.0F, format);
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
					ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp,
					ImVec2(0.0F, 460.0F))) {
				ImGui::TableSetupColumn("Configuration",
					ImGuiTableColumnFlags_WidthFixed, 250.0F);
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
				if (ImGui::Checkbox("##ResetToStartPosition", &_wheel_config_draft.reset_to_start_position)) {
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
				direction_slider_row("Rotor direction", "##RotorDirection", _wheel_config_draft.rotor_direction);
				direction_slider_row("Ball direction", "##BallDirection", _wheel_config_draft.ball_direction);

				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::TextUnformatted("Forced spin number (-1 = random)");
				ImGui::TableNextColumn();
				const int max_spin_number = wheel.GetLayout() == WheelLayout::American ? 37 : 36;
				ImGui::SetNextItemWidth(-112.0F);
				bool spin_number_changed = ImGui::SliderInt("##DebugSpinNumber",
					&_wheel_config_draft.debug_spin_number, -1, max_spin_number, "%d");
				ImGui::SameLine();
				ImGui::PushID("##DebugSpinNumber");
				ImGui::SetNextItemWidth(104.0F);
				spin_number_changed |= ImGui::InputInt("##ManualValue",
					&_wheel_config_draft.debug_spin_number, 0, 0);
				ImGui::PopID();
				if (spin_number_changed) {
					_wheel_config_error.clear();
				}
				ImGui::EndTable();
			}

			if (!_wheel_config_error.empty()) {
				ImGui::TextColored(ImVec4(1.0F, 0.35F, 0.35F, 1.0F),
					"%s", _wheel_config_error.c_str());
			}
			if (ImGui::Button("OK")) {
				try {
					wheel.SetConfig(_wheel_config_draft);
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
					wheel.SetConfig(_wheel_config_draft);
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
				_wheel_config_draft = wheel.GetDefaultConfig();
				_wheel_config_error.clear();
			}
			ImGui::SameLine();
			if (ImGui::Button("Cancel")) {
				_wheel_config_error.clear();
				_show_wheel_config_window = false;
			}
		}

		ClampWindowToViewport(viewport);
		ImGui::End();
	}

	void GuiRenderer::DrawLicenseWindow(ImGuiViewport* viewport) {
		const ImVec2 window_center(
			viewport->WorkPos.x + viewport->WorkSize.x * 0.5F,
			viewport->WorkPos.y + viewport->WorkSize.y * 0.5F);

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

		ClampWindowToViewport(viewport);
		ImGui::End();
	}

	void GuiRenderer::DrawAboutWindow(ImGuiViewport* viewport) {
		const ImVec2 window_center(
			viewport->WorkPos.x + viewport->WorkSize.x * 0.5F,
			viewport->WorkPos.y + viewport->WorkSize.y * 0.5F);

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

		ClampWindowToViewport(viewport);
		ImGui::End();
	}

	void GuiRenderer::DrawTooltip() {
		auto& tooltip_info = _game.GetLimitTooltip();
		if (tooltip_info.has_value()) {
			if (Game::TooltipClock::now() >= _game.GetLimitTooltipTimeout()) {
				tooltip_info.reset();
			} else {
				ImGui::SetNextWindowPos(tooltip_info->first, ImGuiCond_Always);
				ImGui::SetNextWindowBgAlpha(0.9F);

				ImGui::Begin("Limit hit",
					nullptr,
					ImGuiWindowFlags_Tooltip |
						ImGuiWindowFlags_NoTitleBar |
						ImGuiWindowFlags_NoMove |
						ImGuiWindowFlags_NoResize |
						ImGuiWindowFlags_AlwaysAutoResize);

				ImGui::TextUnformatted(tooltip_info->second.c_str());
				ImGui::End();
			}
		}
	}

	void GuiRenderer::ClampWindowToViewport(const ImGuiViewport* viewport) {
		const ImVec2 window_pos = ImGui::GetWindowPos();
		const ImVec2 window_size = ImGui::GetWindowSize();

		const float min_x = viewport->WorkPos.x;
		const float min_y = viewport->WorkPos.y;
		// If the window is larger than the viewport, pin it to the top-left corner
		const float max_x = std::max(min_x, viewport->WorkPos.x + viewport->WorkSize.x - window_size.x);
		const float max_y = std::max(min_y, viewport->WorkPos.y + viewport->WorkSize.y - window_size.y);

		const ImVec2 clamped(
			std::clamp(window_pos.x, min_x, max_x),
			std::clamp(window_pos.y, min_y, max_y));

		if (clamped.x != window_pos.x || clamped.y != window_pos.y) {
			ImGui::SetWindowPos(clamped);
		}
	}

	void GuiRenderer::Destroy() {
		// Must call vkDeviceWaitIdle to flush any pending operations before destroying resources
		// ImGui is destroyed first thereore it must handle it
		VkDevice device = _renderer.GetContext().GetDevice();
		const VkResult result = vkDeviceWaitIdle(device);
		if (result != VK_SUCCESS) {
			std::cerr << "Failed to wait for device idle " << string_VkResult(result)
					  << " " << std::source_location::current().function_name() << std::endl;
		}

		if (_imgui_initialized) {
			ImGui_ImplVulkan_Shutdown();
			_imgui_initialized = false;
		}
		if (_glfw_backend_initialized) {
			ImGui_ImplGlfw_Shutdown();
			_glfw_backend_initialized = false;
		}
		if (_imgui_context_created) {
			ImGui::DestroyContext();
			_imgui_context_created = false;
		}
		if (_imgui_pool != VK_NULL_HANDLE) {
			vkDestroyDescriptorPool(device, _imgui_pool, nullptr);
			_imgui_pool = VK_NULL_HANDLE;
		}
	}
} // namespace roulette
