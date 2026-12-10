// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct RgInputPad {
    int32_t connected;
    int16_t lx,ly,rx,ry;
    uint8_t l2,r2;
    uint32_t buttons;
} RgInputPad;
int32_t rg_input_set_key(uint32_t dik,int32_t down);
int32_t rg_input_set_pad(uint32_t slot,int32_t connected,int32_t lx,int32_t ly,int32_t rx,int32_t ry,int32_t l2,int32_t r2,uint32_t buttons);
int32_t rg_input_set_touch_pad(uint32_t slot,int32_t connected,int32_t lx,int32_t ly,int32_t rx,int32_t ry,int32_t l2,int32_t r2,uint32_t buttons);
int32_t rg_input_poll(uint8_t keys[256],RgInputPad *pad);
int32_t rg_input_poll_pad2(RgInputPad *pad);
int32_t rg_input_key_event(uint8_t *dik,int32_t *down);
int32_t rg_input_key_msg(uint8_t *dik,int32_t *down);
int32_t rg_input_pads(void);
void rg_input_split(int32_t on);
int32_t rg_input_is_split(void);
void rg_input_clear(void);
#ifdef __cplusplus
}
#endif
