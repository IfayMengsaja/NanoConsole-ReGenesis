// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "gfx.h"
/* Configure before gfx_open; calls serialized internally. On error, sticky status becomes false. */
#ifdef __ANDROID__
#include <android/native_window.h>
/* Takes its own reference; released by gfx_close, including failed opens. */
int rg_gfx_set_window(ANativeWindow *window);
#endif
int rg_gfx_configure(unsigned w,unsigned h);
int rg_gfx_ok(void);
