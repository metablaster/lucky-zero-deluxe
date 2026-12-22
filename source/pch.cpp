/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of roulette, see https://github.com/metablaster/roulette
 * Released under the GPLv2, see https://github.com/metablaster/roulette/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file pch.cpp
 *
 * Source file corresponding to the pre-compiled header
 * When you are using pre-compiled headers, this source file is necessary for compilation to succeed.
 */

#define VMA_IMPLEMENTATION           // Include implementation for libvulkan-memory-allocator-dev (vk_mem_alloc.h)
#define STB_IMAGE_IMPLEMENTATION     // Include implementation for libstb-dev (stb_image.h)
#define STB_RECT_PACK_IMPLEMENTATION // Include implementation for libstb-dev (stb_rect_pack.h)
#define STB_TRUETYPE_IMPLEMENTATION  // Include implementation for libstb-dev (stb_truetype.h)

#include "pch.hpp"                   // Main header
