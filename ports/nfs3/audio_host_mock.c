// SPDX-License-Identifier: GPL-2.0-or-later
// Host-only sink for exercising the upstream eacsnd module against the real Rust PCM ring.
#include "audio_android.h"
#include <stdint.h>
extern void rg_audio_ring_reset(void);
extern uint32_t rg_audio_ring_write(const int16_t *, uint32_t);
extern uint32_t rg_audio_ring_queued(void);
extern void rg_audio_ring_stats(uint64_t *, uint64_t *);
static int opened;
int audio_open(uint32_t rate) {
    if (rate != 11025 && rate != 22050 && rate != 44100) return 0;
    rg_audio_ring_reset(); opened = 1; return 1;
}
void audio_close(void) { opened = 0; }
uint32_t audio_queued(void) { return rg_audio_ring_queued(); }
void audio_push(const int16_t *pcm, uint32_t frames) {
    if (opened && pcm && frames) (void)rg_audio_ring_write(pcm, frames);
}
int rg_audio_ok(void) { return opened; }
void audio_stats(uint64_t *dropped, uint64_t *underruns) {
    rg_audio_ring_stats(dropped, underruns);
}
