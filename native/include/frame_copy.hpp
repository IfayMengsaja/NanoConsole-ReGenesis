// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>
namespace rg {
// Convert canonical 0xAARRGGBB pixels to RGBA8888 bytes, honoring destination stride.
bool copy_rgba(const uint32_t* source,size_t count,unsigned width,unsigned height,void* target,size_t stride) noexcept;
}
