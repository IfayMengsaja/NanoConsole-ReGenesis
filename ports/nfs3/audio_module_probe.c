// SPDX-License-Identifier: GPL-2.0-or-later
// Exercises the pinned upstream NFS III eacsnd.dll replacement without shipping game data.
#define _POSIX_C_SOURCE 200809L
#include "rt.h"
#include "plat.h"
#include "audio_android.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define GUEST_BYTES (1024u * 1024u)
#define STACK_AT 0x100u
#define ACQUIRE_FN 0x200u
#define TICK_FN 0x100u
static uint8_t guest_memory[GUEST_BYTES];
uint8_t *x86_mem = guest_memory;
X86Fn *x86_imports;
int x86_det;
uint64_t rt_det_us;
int g_log_api;

static struct { const char *name; X86Fn fn; } exports[32];
static unsigned export_count;
static uint32_t next_guest_alloc = 0x10000u;
static uint64_t sample_cursor;
static uint32_t acquired_frames, tick_calls, captured_frames;

void eacsnd_register(void);

void rt_native_export(int thrash, const char *name, X86Fn fn) {
    if (thrash || export_count >= 32) abort();
    exports[export_count].name = name;
    exports[export_count++].fn = fn;
}
uint32_t galloc(uint32_t size) {
    uint32_t at = next_guest_alloc;
    if (!size || at > GUEST_BYTES || size > GUEST_BYTES - at) return 0;
    next_guest_alloc += size;
    memset(guest_memory + at, 0, size);
    return at;
}
void rt_log(const char *fmt, ...) { (void)fmt; }
void rt_par_begin(Cpu *c) { (void)c; }
void rt_par_end(Cpu *c) { (void)c; }
void rt_det_audio(const int16_t *stereo, uint32_t frames) {
    (void)stereo; captured_frames += frames;
}
uint32_t plat_ticks_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)((uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u);
}
void rt_call(Cpu *c, uint32_t target, int nargs, ...) {
    (void)c;
    va_list ap;
    va_start(ap, nargs);
    if (target == TICK_FN && nargs == 0) {
        tick_calls++;
    } else if (target == ACQUIRE_FN && nargs == 2) {
        uint32_t address = va_arg(ap, uint32_t);
        uint32_t frames = va_arg(ap, uint32_t);
        for (uint32_t i = 0; i < frames; ++i) {
            double phase = 6.283185307179586 * 440.0 * (double)sample_cursor / 44100.0;
            int16_t sample = (int16_t)(8000.0 * sin(phase));
            uint32_t p = address + i * 4u;
            uint16_t bits = (uint16_t)sample;
            guest_memory[p] = (uint8_t)bits;
            guest_memory[p + 1] = (uint8_t)(bits >> 8);
            guest_memory[p + 2] = (uint8_t)bits;
            guest_memory[p + 3] = (uint8_t)(bits >> 8);
            sample_cursor++;
        }
        acquired_frames += frames;
    } else {
        fprintf(stderr, "Unexpected guest callback %08x with %d arguments\n", target, nargs);
        abort();
    }
    va_end(ap);
}
static X86Fn find_export(const char *name) {
    for (unsigned i = 0; i < export_count; ++i)
        if (!strcmp(exports[i].name, name)) return exports[i].fn;
    fprintf(stderr, "Missing upstream sound export: %s\n", name);
    exit(1);
}
static uint32_t invoke(const char *name, const uint32_t *args, unsigned count) {
    Cpu cpu = {0};
    cpu.r[4] = STACK_AT;
    ST32(STACK_AT, 0xfeedfaceu);
    for (unsigned i = 0; i < count; ++i) ST32(STACK_AT + 4u + i * 4u, args[i]);
    find_export(name)(&cpu);
    if (cpu.r[4] != STACK_AT + 4u + count * 4u) {
        fprintf(stderr, "%s returned with an unexpected guest stack pointer\n", name);
        exit(1);
    }
    return cpu.r[0];
}
static void require(int condition, const char *message) {
    if (!condition) { fprintf(stderr, "NFS3 sound module FAIL: %s\n", message); exit(1); }
}
#ifndef AUDIO_MODULE_HOST_MOCK
static void sleep_ms(long ms) {
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}
#endif
extern uint32_t rg_audio_ring_read(int16_t *out, uint32_t frames);
extern uint32_t rg_audio_ring_queued(void);

int main(void) {
    eacsnd_register();
    const uint32_t callbacks[8] = { ACQUIRE_FN, 0x300u, 0x400u, 0u, TICK_FN, 0u, 0u, 0u };
    require(invoke("_iSNDdirectsetfunctions@32", callbacks, 8) == 0, "register game mixer callbacks");
    /* The upstream export is stdcall @8: it consumes two stack words even though
     * directstart currently reads only ARG(0). Keep the full decorated ABI in the probe. */
    const uint32_t start_args[2] = { 0x2008u, 0u }; /* CAP_44100 | CAP_16BIT_STEREO, reserved */
    require(invoke("_iSNDdirectstart@8", start_args, 2) == 0, "start 44.1 kHz stereo game mixer");
    require(rg_audio_ok(), "Android/host audio stream opened");
    require(invoke("_iSNDdirectserve@0", NULL, 0) == 0, "serve original game audio");
    require(acquired_frames == 3520 && captured_frames == acquired_frames, "80 ms upstream mixer quantum");
    require(tick_calls > 0, "100 Hz game sound tick callback");
#ifdef AUDIO_MODULE_HOST_MOCK
    uint32_t queued = audio_queued();
    require(queued == acquired_frames, "PCM frames reached Rust ring");
    int16_t *samples = (int16_t *)calloc((size_t)queued * 2u, sizeof(int16_t));
    require(samples != NULL, "allocate host test readback");
    require(rg_audio_ring_read(samples, queued) == queued, "consume host test samples");
    int nonzero = 0;
    for (uint32_t i = 0; i < queued * 2u; ++i) if (samples[i]) { nonzero = 1; break; }
    require(nonzero && samples[1] == samples[0], "stereo game-mixer PCM reached output ring");
    free(samples);
#else
    for (unsigned i = 0; i < 200 && audio_queued(); ++i) sleep_ms(10);
    require(audio_queued() == 0, "AAudio callback drained the original game-mixer PCM");
#endif
    uint64_t dropped = 0, underruns = 0;
    audio_stats(&dropped, &underruns);
    require(dropped == 0, "no producer overflow during short sound-module probe");
    require(invoke("_iSNDdirectstop@0", NULL, 0) == 0, "stop original game sound module");
    printf("NFS3 upstream eacsnd integration PASS: ticks=%u mixed_frames=%u dropped=%llu underruns=%llu\n",
           tick_calls, acquired_frames, (unsigned long long)dropped, (unsigned long long)underruns);
    return 0;
}
