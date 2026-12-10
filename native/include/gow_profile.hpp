// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <string>
#include <string_view>
namespace rg {
enum class GowPreset { Low, Balanced, Enhanced };
struct GowSettings { unsigned resolution, fps; bool hd_textures; };
GowSettings gow_settings(GowPreset preset) noexcept;
// Changes only four upstream-supported graphics keys; preserves all other lines.
// Throws on excessively large or binary input. No filesystem access.
std::string gow_profile(std::string_view input, GowPreset preset);
}
