// SPDX-License-Identifier: GPL-2.0-or-later
// Minimal declarations of the public libretro C ABI. See libretro.h upstream.
#pragma once
#include <cstddef>
#include <cstdint>
struct retro_game_info { const char* path; const void* data; size_t size; const char* meta; };
struct retro_system_info { const char* library_name; const char* library_version; const char* valid_extensions; bool need_fullpath; bool block_extract; };
struct retro_game_geometry { unsigned base_width, base_height, max_width, max_height; float aspect_ratio; };
struct retro_system_timing { double fps, sample_rate; };
struct retro_system_av_info { retro_game_geometry geometry; retro_system_timing timing; };
struct retro_variable { const char* key; const char* value; };
using retro_environment_t = bool(*)(unsigned,void*);
using retro_video_refresh_t = void(*)(const void*,unsigned,unsigned,size_t);
using retro_audio_sample_t = void(*)(int16_t,int16_t);
using retro_audio_sample_batch_t = size_t(*)(const int16_t*,size_t);
using retro_input_poll_t = void(*)();
using retro_input_state_t = int16_t(*)(unsigned,unsigned,unsigned,unsigned);
