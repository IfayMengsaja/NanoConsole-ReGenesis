// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <GLES3/gl3.h>
/* All calls require the current GLES3 context on its owner thread.
 * Budget covers nominal color/depth storage, including both targets during resize.
 * No automatic quality changes; caller selects dimensions at frame boundaries. */
typedef struct {
    GLuint fbo,color,depth;
    unsigned width,height;
    size_t budget,bytes,peak;
    unsigned char row[2048*4];
} RgTarget;
void rg_target_init(RgTarget *t,size_t budget);
void rg_target_close(RgTarget *t);
int rg_target_resize(RgTarget *t,unsigned w,unsigned h);
int rg_target_bind(RgTarget *t);
int rg_target_read(RgTarget *t,uint32_t *argb,size_t count);
int rg_target_write_rows(RgTarget *t,const uint32_t *argb,size_t count,unsigned y0,unsigned y1);
/* Blit to framebuffer 0 with black bars, preserving aspect ratio.
 * Caller supplies actual surface dimensions. Does not swap the EGL surface. */
int rg_target_present(RgTarget *t,unsigned w,unsigned h,int linear);
