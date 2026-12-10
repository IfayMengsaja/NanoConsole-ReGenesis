// SPDX-License-Identifier: GPL-2.0-or-later
// AAudio callback is the sole consumer; game audio thread is the sole producer.
// The callback performs no allocation, blocking lock, logging, or JNI calls.
#include "audio_android.h"
#include "audio.h"
#include <aaudio/AAudio.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

static pthread_mutex_t lifecycle_lock = PTHREAD_MUTEX_INITIALIZER;
static AAudioStream *stream;
static _Atomic int healthy;
static _Atomic unsigned active_callbacks;
static _Atomic unsigned active_writers;

extern void rg_audio_ring_reset(void);
extern uint32_t rg_audio_ring_write(const int16_t *pcm, uint32_t frames);
extern uint32_t rg_audio_ring_read(int16_t *out, uint32_t frames);
extern uint32_t rg_audio_ring_queued(void);
extern void rg_audio_ring_stats(uint64_t *dropped, uint64_t *underruns);

static aaudio_data_callback_result_t audio_data_callback(
    AAudioStream *s, void *user, void *data, int32_t frames) {
    (void)s; (void)user;
    atomic_fetch_add_explicit(&active_callbacks, 1, memory_order_acq_rel);
    if (frames > 0 && data) {
        if (atomic_load_explicit(&healthy, memory_order_acquire))
            rg_audio_ring_read((int16_t *)data, (uint32_t)frames);
        else
            memset(data, 0, (size_t)frames * 2u * sizeof(int16_t));
    }
    atomic_fetch_sub_explicit(&active_callbacks, 1, memory_order_release);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

static void audio_error_callback(AAudioStream *s, void *user, aaudio_result_t error) {
    (void)s; (void)user;
    atomic_store_explicit(&healthy, 0, memory_order_release);
    (void)error; /* callback must not log or block */
}

static void close_locked(void) {
    atomic_store_explicit(&healthy, 0, memory_order_release);
    /* Prevent a reset racing a producer which passed the healthy check just before close. */
    while (atomic_load_explicit(&active_writers, memory_order_acquire) != 0) sched_yield();
    if (stream) {
        AAudioStream_requestStop(stream);
        AAudioStream_close(stream);
        stream = NULL;
    }
    /* AAudio close stops future callbacks; wait for any callback already in flight. */
    while (atomic_load_explicit(&active_callbacks, memory_order_acquire) != 0) sched_yield();
    rg_audio_ring_reset();
}

int audio_open(uint32_t rate) {
    if (rate != 11025 && rate != 22050 && rate != 44100) return 0;
    pthread_mutex_lock(&lifecycle_lock);
    close_locked();
    AAudioStreamBuilder *builder = NULL;
    aaudio_result_t rc = AAudio_createStreamBuilder(&builder);
    if (rc != AAUDIO_OK || !builder) {
        pthread_mutex_unlock(&lifecycle_lock);
        return 0;
    }
    AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setSharingMode(builder, AAUDIO_SHARING_MODE_SHARED);
    AAudioStreamBuilder_setPerformanceMode(builder, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_I16);
    AAudioStreamBuilder_setChannelCount(builder, 2);
    AAudioStreamBuilder_setSampleRate(builder, (int32_t)rate);
    AAudioStreamBuilder_setDataCallback(builder, audio_data_callback, NULL);
    AAudioStreamBuilder_setErrorCallback(builder, audio_error_callback, NULL);
    rc = AAudioStreamBuilder_openStream(builder, &stream);
    AAudioStreamBuilder_delete(builder);
    if (rc == AAUDIO_OK && stream &&
        AAudioStream_getSampleRate(stream) == (int32_t)rate &&
        AAudioStream_getChannelCount(stream) == 2 &&
        AAudioStream_getFormat(stream) == AAUDIO_FORMAT_PCM_I16) {
        rg_audio_ring_reset();
        atomic_store_explicit(&healthy, 1, memory_order_release);
        rc = AAudioStream_requestStart(stream);
        if (rc != AAUDIO_OK) atomic_store_explicit(&healthy, 0, memory_order_release);
    }
    if (rc != AAUDIO_OK || !stream ||
        !atomic_load_explicit(&healthy, memory_order_acquire)) {
        fprintf(stderr, "NFS3 AAudio callback stream open/start failed: %d\n", (int)rc);
        close_locked();
    }
    int ok = atomic_load_explicit(&healthy, memory_order_acquire);
    pthread_mutex_unlock(&lifecycle_lock);
    return ok;
}

void audio_close(void) {
    pthread_mutex_lock(&lifecycle_lock);
    close_locked();
    pthread_mutex_unlock(&lifecycle_lock);
}

int rg_audio_ok(void) {
    return atomic_load_explicit(&healthy, memory_order_acquire);
}

uint32_t audio_queued(void) {
    return rg_audio_ring_queued();
}

void audio_push(const int16_t *lr, uint32_t frames) {
    if (!lr || !frames) return;
    atomic_fetch_add_explicit(&active_writers, 1, memory_order_acq_rel);
    if (atomic_load_explicit(&healthy, memory_order_acquire))
        (void)rg_audio_ring_write(lr, frames);
    atomic_fetch_sub_explicit(&active_writers, 1, memory_order_release);
}

void audio_stats(uint64_t *dropped, uint64_t *underruns) {
    rg_audio_ring_stats(dropped, underruns);
}
