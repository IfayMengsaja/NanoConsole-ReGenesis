// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stdint.h>
#include "audio.h"
int rg_audio_ok(void);
void audio_stats(uint64_t *dropped, uint64_t *underruns);
