// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "gfx.h"
/* Experimental pbuffer backend. Configure before gfx_open; calls serialized internally.
 * No Android window or game runtime hooks yet. On error, sticky status becomes false. */
int rg_gfx_configure(unsigned w,unsigned h);
int rg_gfx_ok(void);
