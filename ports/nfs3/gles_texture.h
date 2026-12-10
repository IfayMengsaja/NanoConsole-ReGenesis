// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <GLES3/gl3.h>
#include "gfx.h"
enum { RG_TEXTURE_SLOTS=8192, RG_TEXTURE_MAX_SIDE=2048 };
typedef struct {
    GLuint name;
    uint32_t w,h,levels,uploaded;
    size_t bytes;
    int automatic;
    int sampler_key;
} RgTexture;
typedef struct {
    RgTexture *slots;
    size_t budget, used, peak;
    GLint max_side;
    unsigned next_id;
    unsigned char row[RG_TEXTURE_MAX_SIDE*4];
} RgTextures;
/* All operations run on the GL context owner. Initializer expects an unused struct. */
int rg_tex_init(RgTextures *t,size_t budget);
void rg_tex_close(RgTextures *t);
int rg_tex_new(RgTextures *t,uint32_t w,uint32_t h,uint32_t flags);
int rg_tex_upload(RgTextures *t,int id,uint32_t level,uint32_t w,uint32_t h,const uint32_t *argb,size_t count);
GLuint rg_tex_bind(RgTextures *t,int id,const GfxState *state);
int rg_tex_free(RgTextures *t,int id);
