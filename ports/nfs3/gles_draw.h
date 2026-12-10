// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stddef.h>
#include <GLES3/gl3.h>
#include "gfx.h"
/* Called only by the thread owning a current GLES3 context. No context ownership here. */
typedef struct { GLuint program, vbo, vao; GLint scale, textured, texop, fog, fogcol, spec, atest, afunc, aref; size_t capacity; } RgGles;
int rg_gles_init(RgGles *g);
void rg_gles_close(RgGles *g);
/* Caller owns texture lifetime, target, scissor and sampler settings.
 * Returns failure on invalid input or GL errors; does not silently drop features. */
int rg_gles_draw(RgGles *g, const GfxState *s, int prim, const GfxVertex *v, uint32_t n, GLuint texture, unsigned width, unsigned height);
