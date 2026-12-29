/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file texture.hpp
 * @brief Texture class declaration
 */

#ifndef TEXTURE_HPP
#define TEXTURE_HPP

#include "VulkanContext.hpp" // VulkanContext

#include <vulkan/vulkan.h>   // Vulkan API

#include <cstdint>           // std::uint8_t
#include <string>            // std::string
#include <vector>            // std::vector

namespace roulette {
	/**
	 * @class Texture
	 * @brief GPU resources for a single image file
	 *
	 * @details Decodes an image file with stb_image, forcing four channels (RGBA8),
	 * and uploads it to a device local VkImage with its VkImageView and VkSampler,
	 * ready to be bound to a descriptor set
	 * Supported formats include PNG, JPEG, BMP, TGA, GIF, PSD, HDR, PIC, and PNM
	 * The class owns these Vulkan objects and releases them in its destructor,
	 * so it must be destroyed before the VkDevice it was created with
	 * The physical device is only used during construction and is not stored
	 */
	class Texture {
	public:
		/** @brief Default constructor is disabled */
		Texture() = delete;

		/**
		 * @brief Loads a PNG file and uploads it to the GPU as a sampled texture
		 * @param context
		 * @param path Path to the PNG file to decode and upload
		 * @throw vkException or std::runtime_error on failure
		 */
		Texture(VulkanContext& context, const std::string& path);

		/** @brief Texture destructor */
		~Texture();

		/** @brief Copy constructor is disabled */
		Texture(const Texture&) = delete;

		/** @brief Copy assignment is disabled */
		Texture& operator=(const Texture&) = delete;

		/** @brief Move constructor is disabled */
		Texture(Texture&&) = delete;

		/** @brief Move assignment is disabled */
		Texture& operator=(Texture&&) = delete;

		/**
		 * @brief Tests whether the texture has visible alpha at normalized coordinates
		 *
		 * Alpha is linearly interpolated to match the texture sampler's filtering.
		 * @param u Horizontal texture coordinate in the range [0, 1]
		 * @param v Vertical texture coordinate in the range [0, 1]
		 * @return true if the sampled alpha is greater than zero
		 */
		[[nodiscard]] bool IsVisibleAt(float u, float v) const noexcept;

		/**
		 * @brief Returns the image view handle
		 *
		 * @return The VkImageView used for sampling or attachment
		 */
		[[nodiscard]] VkImageView GetView() const noexcept {
			return _view;
		}

		/**
		 * @brief Returns the sampler handle
		 *
		 * @return The VkSampler associated with this texture
		 */
		[[nodiscard]] VkSampler GetSampler() const noexcept {
			return _sampler;
		}

		/**
		 * @brief Returns the image width
		 *
		 * @return The width in pixels
		 */
		[[nodiscard]] std::uint32_t GetWidth() const noexcept {
			return _width;
		}

		/**
		 * @brief Returns the image height
		 *
		 * @return The height in pixels
		 */
		[[nodiscard]] std::uint32_t GetHeight() const noexcept {
			return _height;
		}

		/**
		 * @brief Returns the logical device that owns this texture
		 *
		 * @return The VkDevice handle
		 */
		[[nodiscard]] VkDevice GetDevice() const noexcept {
			return _device;
		}

	private:
		/**
		 * @brief Creates a Vulkan buffer and allocates device memory for it
		 *
		 * Creates a VkBuffer of the given size and usage, queries its memory requirements,
		 * selects a memory type that satisfies @p props, allocates the memory,
		 * and binds it to the buffer
		 * Used for uploading pixel data to the GPU,
		 * typically as a staging buffer before copying into the image
		 *
		 * On success, @p buffer and @p memory are set to valid handles that the caller must destroy and free
		 * The function does not clean up partially created objects if a later step fails,
		 * so the caller should check the result of each Vulkan call
		 *
		 * @param phy_device Physical device used to find a suitable memory type
		 * @param size       Size of the buffer in bytes
		 * @param usage      Intended buffer usage flags, such as VK_BUFFER_USAGE_TRANSFER_SRC_BIT
		 * @param props      Required memory property flags, such as host-visible and host-coherent
		 * @param buffer     Receives the created buffer handle
		 * @param memory     Receives the allocated device memory handle
		 * @throw vkException on failure
		 */
		void CreateBuffer(VkPhysicalDevice phy_device, VkDeviceSize size, VkBufferUsageFlags usage,
			VkMemoryPropertyFlags props, VkBuffer& buffer, VkDeviceMemory& memory);

		/**
		 * @brief Finds a memory type index that matches a filter and required properties
		 *
		 * Queries the physical device's memory properties and returns the first
		 * memory type whose bit is set in @p type_filter and whose property flags
		 * include all bits in @p props
		 * The type filter usually comes from VkMemoryRequirements::memoryTypeBits for
		 * the resource being allocated
		 *
		 * @param phy_device  Physical device whose memory types are searched
		 * @param type_filter Bitmask of acceptable memory type indices, typically
		 *                    VkMemoryRequirements::memoryTypeBits
		 * @param props       Required memory property flags, such as host-visible or device-local
		 * @return The index of a suitable memory type
		 * 		   if no type matches, the function does not return a valid index,
		 * 		   so the caller should treat that case as an error
		 * @throw std::runtime_error on failure
		 */
		[[nodiscard]] std::uint32_t FindMemoryType(
			VkPhysicalDevice phy_device, std::uint32_t type_filter, VkMemoryPropertyFlags props);

		/** @brief Releases owned resources in reverse dependency order, safe to call more than once */
		void Destroy() noexcept;

		/*
		 * Declared in dependency order, Destroy() releases owned members in reverse
		 */

	private:
		VkDevice _device;                        ///< Logical device used to create and destroy the image, view, sampler, and memory
		VkImage _image = VK_NULL_HANDLE;         ///< GPU image holding the decoded PNG pixels
		VkDeviceMemory _memory = VK_NULL_HANDLE; ///< Device memory bound to _image
		VkImageView _view = VK_NULL_HANDLE;      ///< View of _image used by the descriptor set
		VkSampler _sampler = VK_NULL_HANDLE;     ///< Sampler used by the fragment shader to read _image
		std::uint32_t _width = 0, _height = 0;   ///< Image dimensions in pixels, used to compute the quad's aspect ratio
		std::vector<std::uint8_t> _alpha;        ///< CPU-side alpha channel used for alpha-aware hit testing
	};
} // namespace roulette

#endif // TEXTURE_HPP
