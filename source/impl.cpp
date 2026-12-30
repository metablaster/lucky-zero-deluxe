/*
 * Lucky Zero Deluxe - a roulette game
 * This file is part of Lucky Zero Deluxe, see https://github.com/metablaster/lucky-zero-deluxe
 * Released under the GPLv2, see https://github.com/metablaster/lucky-zero-deluxe/blob/master/LICENSE.md
 *
 * Copyright (C) 2026 metablaster zebal@protonmail.ch
 */

/**
 * @file impl.cpp
 *
 * Compilation unit for implementation headers.
 * Does NOT include the precompiled header, because the implementation macros would invalidate it.
 * Copy the includes in precompiled header for these libraries here.
 */

#define VMA_IMPLEMENTATION           // Include and compile implementation for vk_mem_alloc.h
#include <vk_mem_alloc.h>            // VmaAllocator

#define MINIAUDIO_IMPLEMENTATION     // Include and compile implementation for miniaudio.h
#include <miniaudio.h>               // ChipLayout.cpp, game.cpp

#define STB_IMAGE_IMPLEMENTATION     // Include and compile implementation for stb_image.h
#include <stb/stb_image.h>           // window.cpp

#define STB_RECT_PACK_IMPLEMENTATION // Include and compile implementation for stb_rect_pack.h
#include <stb/stb_rect_pack.h>       // FontRenderer.cpp

#define STB_TRUETYPE_IMPLEMENTATION  // Include and compile implementation for stb_truetype.h
#include <stb/stb_truetype.h>        // FontRenderer.cpp
