// SPDX-License-Identifier: GPL-2.0-or-later
/* Exercises the upstream input.h ABI against the Rust input core; no game code/assets. */
#include "input.h"
#include "input_android.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    uint8_t keys[256] = {0}, dik = 0;
    int down = 0;
    InputPad p1 = {0}, p2 = {0};

    rg_input_clear();
    assert(input_pads() == 2); /* Android controllers can hot-plug after startup. */

    assert(rg_input_set_key(0x1e, 1));
    input_poll(keys, &p1);
    assert(keys[0x1e] == 1);
    assert(input_key_event(&dik, &down) == 1 && dik == 0x1e && down == 1);
    assert(input_key_msg(&dik, &down) == 1 && dik == 0x1e && down == 1);
    assert(rg_input_set_key(0x1e, 0));
    assert(input_key_event(&dik, &down) == 1 && down == 0);
    assert(input_key_msg(&dik, &down) == 1 && down == 0);

    assert(rg_input_set_pad(0, 1, 1200, 0, 0, 0, 10, 20, 1u));
    assert(rg_input_set_pad(1, 1, 2400, 0, 0, 0, 30, 40, 2u));
    input_split(0);
    input_poll(keys, &p1);
    assert(p1.connected && p1.lx == 1200 && p1.buttons == 3u);
    assert(p1.l2 == 30 && p1.r2 == 40);
    input_poll_pad2(&p2);
    assert(!p2.connected); /* player two is not routed separately before split. */

    input_split(1);
    input_poll(keys, &p1);
    input_poll_pad2(&p2);
    assert(p1.connected && p1.lx == 1200 && p1.buttons == 1u);
    assert(p2.connected && p2.lx == 2400 && p2.buttons == 2u);

    input_split(0);
    assert(rg_input_set_pad(0, 0, 0, 0, 0, 0, 0, 0, 0));
    input_poll(keys, &p1);
    assert(p1.connected && p1.lx == 2400 && p1.buttons == 2u);

    input_rumble(1.0f, 1.0f);
    input_rumble2(1.0f, 1.0f);
    assert(input_wheel() == 0);
    assert(input_osk_open("test", "", 16) == -1);
    input_osk_close();

    rg_input_clear();
    puts("upstream input.h ABI, key queues, two-pad merge/split, and Android stubs: PASS");
    return 0;
}
