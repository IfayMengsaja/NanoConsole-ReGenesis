// SPDX-License-Identifier: GPL-2.0-or-later
/* Android host-input adapter for the pinned NFS III src/runtime/input.h contract.
 * Game logic remains in the upstream DirectInput layer; Rust owns input state/queues. */
#include "input.h"
#include "input_android.h"
#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(int) == sizeof(int32_t), "NFS3 input ABI requires 32-bit int");
_Static_assert(sizeof(InputPad) == sizeof(RgInputPad), "Rust/C gamepad layout mismatch");
_Static_assert(offsetof(InputPad, buttons) == offsetof(RgInputPad, buttons),
               "Rust/C gamepad field offsets mismatch");

static void copy_pad(InputPad *out, const RgInputPad *in) {
    out->connected = in->connected;
    out->lx = in->lx; out->ly = in->ly;
    out->rx = in->rx; out->ry = in->ry;
    out->l2 = in->l2; out->r2 = in->r2;
    out->buttons = in->buttons;
}

void input_poll(uint8_t keys[256], InputPad *pad) {
    RgInputPad state = {0};
    if (!keys || !pad || !rg_input_poll(keys, &state)) {
        if (pad) memset(pad, 0, sizeof(*pad));
        return;
    }
    copy_pad(pad, &state);
}

int input_key_event(uint8_t *dik, int *down) {
    int32_t value = 0;
    if (!dik || !down) return 0;
    int ready = rg_input_key_event(dik, &value);
    if (ready) *down = (int)value;
    return ready;
}

int input_key_msg(uint8_t *dik, int *down) {
    int32_t value = 0;
    if (!dik || !down) return 0;
    int ready = rg_input_key_msg(dik, &value);
    if (ready) *down = (int)value;
    return ready;
}

int input_pads(void) { return rg_input_pads(); }

void input_poll_pad2(InputPad *pad) {
    RgInputPad state = {0};
    if (!pad || !rg_input_poll_pad2(&state)) {
        if (pad) memset(pad, 0, sizeof(*pad));
        return;
    }
    copy_pad(pad, &state);
}

void input_split(int on) { rg_input_split(on); }

/* Android vibration/game-controller haptics are not wired yet. */
void input_rumble(float large, float small) { (void)large; (void)small; }
void input_rumble2(float large, float small) { (void)large; (void)small; }

/* Steering-wheel force feedback is not available in this Android milestone. */
int input_wheel(void) { return 0; }
void input_wheel_fx(const WheelFx *fx) { (void)fx; }
#ifndef RG_NFS3_FULL_RUNTIME
float wheelfx_force(const WheelFx *fx, float pos, uint32_t now_ms) {
    (void)fx; (void)pos; (void)now_ms; return 0.0f;
}
#endif

/* No Android IME bridge yet; report unavailable using the upstream contract. */
int input_osk_open(const char *title, const char *text, int maxlen) {
    (void)title; (void)text; (void)maxlen; return -1;
}
int input_osk_poll(char *out, int size) { (void)out; (void)size; return -1; }
void input_osk_close(void) {}
