/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file color.hpp
 * @brief Color class definition
 */

#include "pch.hpp"   // Precompiled header

#include "color.hpp" // Main header

#include <algorithm> // std::clamp, std::max, std::min
#include <cmath>     // std::fabs, std::fmod, std::pow
#include <cstdio>    // std::snprintf
#include <iostream>  // std::cout, std::endl
#include <stdexcept> // std::invalid_argument

namespace roulette {
	namespace {
		float _clamp(float v) {
			return std::clamp(v, 0.0F, 1.0F);
		}

		std::uint8_t ToByte(float v) {
			return static_cast<std::uint8_t>(std::lround(_clamp(v) * 255.0F));
		}
	} // namespace

	Color::RGBA Color::HsvToRgb(float hue, float saturation, float value, float alpha) {
		float h = std::fmod(hue, 360.0F);
		if (h < 0.0F)
			h += 360.0F;
		h /= 60.0F; // Sector in [0, 6]

		saturation = _clamp(saturation);
		value = _clamp(value);

		const float c = value * saturation;
		const float x = c * (1.0F - std::fabs(std::fmod(h, 2.0F) - 1.0F));
		const float m = value - c;

		float r = 0.0F, g = 0.0F, b = 0.0F;
		switch (static_cast<int>(h)) {
			case 0:
				r = c;
				g = x;
				b = 0;
				break;
			case 1:
				r = x;
				g = c;
				b = 0;
				break;
			case 2:
				r = 0;
				g = c;
				b = x;
				break;
			case 3:
				r = 0;
				g = x;
				b = c;
				break;
			case 4:
				r = x;
				g = 0;
				b = c;
				break;
			default:
				r = c;
				g = 0;
				b = x;
				break;
		}

		return { r + m, g + m, b + m, _clamp(alpha) };
	}

	std::string Color::HsvToHex(float hue, float saturation, float value, float alpha) {
		return RgbToHex(HsvToRgb(hue, saturation, value, alpha));
	}

	float Color::RgbToHsv(const RGBA& rgba) {
		const float r = _clamp(rgba[0]);
		const float g = _clamp(rgba[1]);
		const float b = _clamp(rgba[2]);

		const float maxC = std::max({ r, g, b });
		const float minC = std::min({ r, g, b });
		const float delta = maxC - minC;

		if (delta == 0.0F)
			return 0.0F; // Achromatic

		float h;
		if (maxC == r)
			h = 60.0F * std::fmod((g - b) / delta, 6.0F);
		else if (maxC == g)
			h = 60.0F * ((b - r) / delta + 2.0F);
		else
			h = 60.0F * ((r - g) / delta + 4.0F);

		if (h < 0.0F)
			h += 360.0F;
		return h;
	}

	float Color::HexToHsv(const std::string& hex) {
		return RgbToHsv(HexToRgb(hex));
	}

	std::string Color::RgbToHex(const RGBA& rgba) {
		char buf[10];
		const std::uint8_t r = ToByte(rgba[0]);
		const std::uint8_t g = ToByte(rgba[1]);
		const std::uint8_t b = ToByte(rgba[2]);

		if (_clamp(rgba[3]) < 1.0F) {
			std::snprintf(buf, sizeof(buf), "#%02X%02X%02X%02X", r, g, b, ToByte(rgba[3]));
		} else {
			std::snprintf(buf, sizeof(buf), "#%02X%02X%02X", r, g, b);
		}

		return buf;
	}

	Color::RGBA Color::HexToRgb(const std::string& input) {
		std::string hex = (!input.empty() && input[0] == '#') ? input.substr(1) : input;

		// Expand short forms: "RGB" -> "RRGGBB", "RGBA" -> "RRGGBBAA"
		if (hex.size() == 3 || hex.size() == 4) {
			std::string expanded;
			for (char ch : hex) {
				expanded += ch;
				expanded += ch;
			}

			hex = expanded;
		}

		if (hex.size() != 6 && hex.size() != 8)
			throw std::invalid_argument("Invalid hex color: " + input);

		auto channel = [&](size_t offset) -> float {
			return static_cast<float>(std::stoul(hex.substr(offset, 2), nullptr, 16)) / 255.0F;
		};

		RGBA out{ channel(0), channel(2), channel(4), 1.0F };
		if (hex.size() == 8)
			out[3] = channel(6);

		return out;
	}

	std::uint32_t Color::PackRgba8(const RGBA& rgba) {
		return static_cast<std::uint32_t>(ToByte(rgba[0])) |
			   (static_cast<std::uint32_t>(ToByte(rgba[1])) << 8) |
			   (static_cast<std::uint32_t>(ToByte(rgba[2])) << 16) |
			   (static_cast<std::uint32_t>(ToByte(rgba[3])) << 24);
	}

	Color::RGBA Color::UnpackRgba8(std::uint32_t packed) {
		return {
			static_cast<float>(packed & 0xFF) / 255.0F,
			static_cast<float>((packed >> 8) & 0xFF) / 255.0F,
			static_cast<float>((packed >> 16) & 0xFF) / 255.0F,
			static_cast<float>((packed >> 24) & 0xFF) / 255.0F
		};
	}

	VkClearColorValue Color::ToVkClearColor(const RGBA& rgba) {
		VkClearColorValue value{ };
		value.float32[0] = rgba[0];
		value.float32[1] = rgba[1];
		value.float32[2] = rgba[2];
		value.float32[3] = rgba[3];
		std::cout << "ToVkClearColor: r=" << value.float32[0] << ", g="
				  << value.float32[1] << ", b=" << value.float32[2] << ", alpha=" << value.float32[3] << std::endl;
		return value;
	}

	VkClearColorValue Color::ToVkClearColorRgb8(std::uint8_t r, std::uint8_t g, std::uint8_t b, float alpha) {
		// clang-format off
			return ToVkClearColor({
				static_cast<float>(r) / 255.0F,
				static_cast<float>(g) / 255.0F,
				static_cast<float>(b) / 255.0F,
				alpha
			});
		// clang-format on
	}

	VkClearColorValue Color::ToVkClearColorRgb8Linear(std::uint8_t r, std::uint8_t g, std::uint8_t b, float alpha) {
		VkClearColorValue value{ };
		value.float32[0] = SrgbToLinear(r / 255.0F);
		value.float32[1] = SrgbToLinear(g / 255.0F);
		value.float32[2] = SrgbToLinear(b / 255.0F);
		value.float32[3] = alpha; // Alpha is not gamma-encoded, so leave it unchanged
		std::cout << "ToVkClearColorRgb8Linear: r=" << value.float32[0] << ", g="
				  << value.float32[1] << ", b=" << value.float32[2] << ", alpha=" << alpha << std::endl;
		return value;
	}

	VkClearColorValue Color::ToVkClearColorHsv(float hue, float saturation, float value, float alpha) {
		return Color::ToVkClearColor(Color::HsvToRgb(hue, saturation, value, alpha));
	}

	VkClearColorValue Color::ToVkClearColorHsvLinear(float hue, float saturation, float value, float alpha) {
		return Color::ToVkClearColor(Color::SrgbToLinear(Color::HsvToRgb(hue, saturation, value, alpha)));
	}

	VkClearColorValue Color::ToVkClearColorHex(const std::string& hex) {
		return Color::ToVkClearColor(Color::HexToRgb(hex));
	}

	VkClearColorValue Color::ToVkClearColorHexLinear(const std::string& hex) {
		return Color::ToVkClearColor(Color::SrgbToLinear(Color::HexToRgb(hex)));
	}

	float Color::SrgbToLinear(float c) {
		c = _clamp(c);
		// IEC 61966-2-1 sRGB electro-optical transfer function
		return (c <= 0.04045F) ? c / 12.92F : std::pow((c + 0.055F) / 1.055F, 2.4F);
	}

	float Color::LinearToSrgb(float c) {
		c = _clamp(c);
		return (c <= 0.0031308F) ? c * 12.92F : 1.055F * std::pow(c, 1.0F / 2.4F) - 0.055F;
	}

	Color::RGBA Color::SrgbToLinear(const RGBA& rgba) {
		return { SrgbToLinear(rgba[0]), SrgbToLinear(rgba[1]), SrgbToLinear(rgba[2]), rgba[3] };
	}

	Color::RGBA Color::LinearToSrgb(const RGBA& rgba) {
		return { LinearToSrgb(rgba[0]), LinearToSrgb(rgba[1]), LinearToSrgb(rgba[2]), rgba[3] };
	}

	Color::RGBA Color::lerp(const RGBA& a, const RGBA& b, float t) {
		t = _clamp(t);
		return {
			a[0] + (b[0] - a[0]) * t,
			a[1] + (b[1] - a[1]) * t,
			a[2] + (b[2] - a[2]) * t,
			a[3] + (b[3] - a[3]) * t
		};
	}

	Color::RGBA Color::clamp(const RGBA& rgba) {
		return { _clamp(rgba[0]), _clamp(rgba[1]), _clamp(rgba[2]), _clamp(rgba[3]) };
	}
} // namespace roulette
