// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
typedef struct RgQueue RgQueue;
typedef struct {
    int (*init)(void *ctx);
    int (*execute)(void *ctx,unsigned op,const void *payload,size_t bytes);
    void (*cleanup)(void *ctx);
} RgQueueOps;
/* Dedicated worker calls all callbacks. Cleanup runs even after failed init.
 * Payloads are copied; byte limit includes active payload. Never call queue API
 * from its worker. The owner must stop/join all producers before destruction. */
RgQueue *rg_queue_open(size_t budget,RgQueueOps ops,void *ctx);
int rg_queue_submit(RgQueue *q,unsigned op,const void *payload,size_t bytes,uint64_t *ticket);
int rg_queue_wait(RgQueue *q,uint64_t ticket);
size_t rg_queue_peak(RgQueue *q);
/* Reject new submissions, wake blocked producers, drain accepted work. */
void rg_queue_stop(RgQueue *q);
/* Returns false on worker failure. Only call after all producers/waiters exit. */
int rg_queue_close(RgQueue *q);
