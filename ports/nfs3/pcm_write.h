// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stdint.h>
typedef int32_t (*RgPcmSink)(void *,const int16_t *,uint32_t);
int rg_pcm_write(RgPcmSink sink,void *ctx,const int16_t *pcm,uint32_t frames,uint32_t *written);
