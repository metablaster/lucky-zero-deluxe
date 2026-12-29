/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file color.hpp
 * @brief Color class declaration
 */

#ifndef COLOR_HPP
#define COLOR_HPP

#ifndef ROULETTE_DEBUG
	#error "This file should only be included in debug builds"
#endif

#include <vulkan/vulkan.h> // Vulkan API

#include <array>           // std::array
#include <cstdint>         // std::uint8_t, std::uint32_t
#include <string>          // std::string

namespace roulette {
	/**
	 * @class Color
	 * @brief Static helpers for converting between hue, hex, and RGBA color representations, with Vulkan helpers
	 *
	 * All RGBA colors are represented as std::array<float, 4> with components in [0, 1].
	 * Hue is expressed in degrees in the range [0, 360].
	 * The class has no state.
	 * All methods are static and can be called from any thread.
	 */
	class Color {
	public:
		/**
		 * @brief RGBA color with components in the range [0, 1]
		 *
		 * Index 0 is red, 1 is green, 2 is blue, and 3 is alpha
		 */
		using RGBA = std::array<float, 4>;

		/**
		 * @brief Converts a hue, saturation, and value (HSV) color to RGBA
		 *
		 * @param hue        Hue in degrees. Values outside [0, 360] wrap around.
		 * @param saturation Saturation in [0, 1]. Values outside the range are clamped.
		 * @param value      Value (brightness) in [0, 1]. Values outside the range are clamped.
		 * @param alpha      Alpha in [0, 1]. Values outside the range are clamped.
		 * @return The RGBA color
		 */
		[[nodiscard]] static RGBA HsvToRgb(float hue, float saturation = 1.0F, float value = 1.0F, float alpha = 1.0F);

		/**
		 * @brief Converts a hue, saturation, and value (HSV) color to a hex string
		 *
		 * @param hue        Hue in degrees. Values outside [0, 360] wrap around.
		 * @param saturation Saturation in [0, 1]. Values outside the range are clamped.
		 * @param value      Value (brightness) in [0, 1]. Values outside the range are clamped.
		 * @param alpha      Alpha in [0, 1]. The alpha channel is included only when it is below 1.
		 * @return A hex string in the form "#RRGGBB" or "#RRGGBBAA"
		 */
		[[nodiscard]] static std::string HsvToHex(float hue, float saturation = 1.0F, float value = 1.0F, float alpha = 1.0F);

		/**
		 * @brief Extracts the HSV from an RGBA color
		 *
		 * Alpha is ignored. Achromatic colors (grey, black, white) return 0.
		 *
		 * @param rgba The color. Components outside [0, 1] are clamped.
		 * @return HSV in degrees in the range [0, 360].
		 */
		[[nodiscard]] static float RgbToHsv(const RGBA& rgba);

		/**
		 * @brief Extracts the HSV from a hex color string
		 *
		 * @param hex A hex string accepted by HexToRgb()
		 * @return HSV in degrees in the range [0, 360]
		 * @throws std::invalid_argument if the string is not a valid hex color
		 */
		[[nodiscard]] static float HexToHsv(const std::string& hex);

		/**
		 * @brief Converts an RGBA color to a hex string
		 *
		 * Each component is clamped to [0, 1] and quantized to 8 bits
		 *
		 * @param rgba The color
		 * @return A hex string in the form "#RRGGBB", or "#RRGGBBAA" when alpha is below 1
		 */
		[[nodiscard]] static std::string RgbToHex(const RGBA& rgba);

		/**
		 * @brief Parses a hex color string into RGBA
		 *
		 * Accepted forms are "RGB", "RGBA", "RRGGBB", and "RRGGBBAA".
		 * The leading '#' is optional.
		 * Digits are case-insensitive.
		 * Alpha defaults to 1 when it is not specified.
		 *
		 * @param hex The hex string to parse
		 * @return The RGBA color
		 * @throws std::invalid_argument if the length is wrong or the string is not valid hex
		 */
		[[nodiscard]] static RGBA HexToRgb(const std::string& hex);

		/**
		 * @brief Packs an RGBA color into 32 bits in R8G8B8A8 order
		 *
		 * The result matches the memory layout of VK_FORMAT_R8G8B8A8_UNORM on little-endian hosts.
		 * Byte 0 holds red, and byte 3 holds alpha.
		 *
		 * @param rgba The color. Components are clamped and quantized to 8 bits.
		 * @return The packed value
		 */
		[[nodiscard]] static std::uint32_t PackRgba8(const RGBA& rgba);

		/**
		 * @brief Unpacks a 32-bit R8G8B8A8 value into an RGBA color
		 *
		 * @param packed The packed value, with red in the lowest byte
		 * @return The RGBA color with components in [0, 1]
		 */
		[[nodiscard]] static RGBA UnpackRgba8(std::uint32_t packed);

		/**
		 * @brief Creates a Vulkan clear color value from an RGBA color
		 *
		 * Use the result for the color member of a VkClearValue passed to VkRenderPassBeginInfo
		 *
		 * @param rgba The color, with components in [0, 1]
		 * @return A VkClearColorValue holding the color as float32 values
		 */
		[[nodiscard]] static VkClearColorValue ToVkClearColor(const RGBA& rgba);

		/**
		 * @brief Creates a Vulkan clear color from 8-bit RGB channels
		 *
		 * @param r     Red channel in [0, 255]
		 * @param g     Green channel in [0, 255]
		 * @param b     Blue channel in [0, 255]
		 * @param alpha Alpha in [0, 1]. Defaults to fully opaque.
		 * @return A VkClearColorValue holding the color as float32 values
		 */
		[[nodiscard]] static VkClearColorValue ToVkClearColorRgb8(std::uint8_t r, std::uint8_t g, std::uint8_t b, float alpha = 1.0F);

		/**
		 * @brief Converts 8-bit sRGB components to a linear-light Vulkan clear color
		 *
		 * The input values are gamma-encoded sRGB, as produced by typical color pickers.
		 * Each color channel is decoded with the sRGB transfer function so the result
		 * is linear, which is what an *_SRGB swapchain expects.
		 * Alpha is not gamma-encoded and is passed through unchanged.
		 *
		 * @param r Red channel in sRGB encoding, range [0, 255]
		 * @param g Green channel in sRGB encoding, range [0, 255]
		 * @param b Blue channel in sRGB encoding, range [0, 255]
		 * @param alpha Alpha channel, range [0, 1]. Not gamma-encoded. Defaults to 1.0.
		 * @return A VkClearColorValue with linear RGB and the given alpha,
		 *		   ready for vkCmdClearColorImage or a render pass clear value.
		 *
		 * @note Use this with *_SRGB swapchain formats. For UNORM targets, use the non-linear variant instead.
		 */
		[[nodiscard]] static VkClearColorValue ToVkClearColorRgb8Linear(std::uint8_t r, std::uint8_t g, std::uint8_t b, float alpha = 1.0F);

		/**
		 * @brief Creates a Vulkan clear color from a hue, saturation, and value
		 *
		 * @param hue        Hue in degrees. Values outside [0, 360] wrap around.
		 * @param saturation Saturation in [0, 1]. Defaults to fully saturated.
		 * @param value      Value (brightness) in [0, 1]. Defaults to full brightness.
		 * @param alpha      Alpha in [0, 1]. Defaults to fully opaque.
		 * @return A VkClearColorValue holding the color as float32 values.
		 */
		[[nodiscard]] static VkClearColorValue ToVkClearColorHsv(float hue, float saturation = 1.0F, float value = 1.0F, float alpha = 1.0F);

		/**
		 * @brief Converts an HSV color to a linear-light Vulkan clear color.
		 *
		 * The hue, saturation, and value are converted to gamma-encoded sRGB, then each
		 * color channel is decoded with the sRGB transfer function so the result is linear,
		 * which is what an *_SRGB swapchain expects. Alpha is not gamma-encoded and is
		 * passed through unchanged.
		 *
		 * @param hue			Hue in degrees, range [0, 360).
		 * @param saturation	Saturation, range [0, 1]. Defaults to 1.0.
		 * @param value			Value (brightness), range [0, 1]. Defaults to 1.0.
		 * @param alpha			Alpha channel, range [0, 1]. Not gamma-encoded. Defaults to 1.0.
		 * @return A VkClearColorValue with linear RGB and the given alpha,
		 *		   ready for vkCmdClearColorImage or a render pass clear value.
		 *
		 * @note Use this with *_SRGB swapchain formats. For UNORM targets, use the non-linear variant instead.
		 */
		[[nodiscard]] static VkClearColorValue ToVkClearColorHsvLinear(float hue, float saturation = 1.0F, float value = 1.0F, float alpha = 1.0F);

		/**
		 * @brief Creates a Vulkan clear color from a hex string
		 *
		 * @param hex A hex string accepted by Color::HexToRgb(), such as "#FF8040" or "FF8040FF".
		 * @return A VkClearColorValue holding the color as float32 values.
		 * @throws std::invalid_argument if the string is not a valid hex color.
		 */
		[[nodiscard]] static VkClearColorValue ToVkClearColorHex(const std::string& hex);

		/**
		 * @brief Converts a hex color string to a linear-light Vulkan clear color
		 *
		 * The hex string is parsed as gamma-encoded sRGB, then each color channel is
		 * decoded with the sRGB transfer function so the result is linear,
		 * which is what an *_SRGB swapchain expects.
		 * Alpha is not gamma-encoded and is not modified by the conversion.
		 *
		 * @param hex Hex color string in sRGB encoding, for example "#RRGGBB".
		 *			  The leading '#' is expected to match the format the implementation parses.
		 * @return A VkClearColorValue with linear RGB and alpha,
		 *		   ready for vkCmdClearColorImage or a render pass clear value.
		 *
		 * @note Use this with *_SRGB swapchain formats. For UNORM targets, use the non-linear variant instead.
		 * @note Invalid hex input behavior depends on the implementation. Document any thrown exceptions here if applicable.
		 */
		[[nodiscard]] static VkClearColorValue ToVkClearColorHexLinear(const std::string& hex);

		/**
		 * @brief Converts a single sRGB-encoded component to linear light
		 *
		 * @param c The sRGB value in [0, 1]. Values outside the range are clamped.
		 * @return The linear value in [0, 1]
		 */
		[[nodiscard]] static float SrgbToLinear(float c);

		/**
		 * @brief Converts a single linear-light component to sRGB encoding
		 *
		 * @param c The linear value in [0, 1]. Values outside the range are clamped.
		 * @return The sRGB-encoded value in [0, 1]
		 */
		[[nodiscard]] static float LinearToSrgb(float c);

		/**
		 * @brief Converts the red, green, and blue components of a color from sRGB to linear light
		 *
		 * Alpha is not changed
		 *
		 * @param rgba The sRGB-encoded color
		 * @return The color in linear light
		 */
		[[nodiscard]] static RGBA SrgbToLinear(const RGBA& rgba);

		/**
		 * @brief Converts the red, green, and blue components of a color from linear light to sRGB
		 *
		 * Alpha is not changed
		 *
		 * @param rgba The linear-light color
		 * @return The sRGB-encoded color
		 */
		[[nodiscard]] static RGBA LinearToSrgb(const RGBA& rgba);

		/**
		 * @brief Linearly interpolates between two colors
		 *
		 * @param a The color at t = 0
		 * @param b The color at t = 1
		 * @param t The interpolation factor. Values outside [0, 1] are clamped.
		 * @return The interpolated color
		 */
		[[nodiscard]] static RGBA lerp(const RGBA& a, const RGBA& b, float t);

		/**
		 * @brief Clamps every component of a color to [0, 1]
		 *
		 * @param rgba The color to clamp
		 * @return The clamped color
		 */
		[[nodiscard]] static RGBA clamp(const RGBA& rgba);
	};
} // namespace roulette

#endif // COLOR_HPP
