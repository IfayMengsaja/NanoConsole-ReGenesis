// SPDX-License-Identifier: GPL-2.0-or-later
#include "render_queue.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
enum { SLOTS=64 };
typedef struct { unsigned op; void *payload; size_t bytes; uint64_t ticket; } Entry;
struct RgQueue {
    pthread_mutex_t m;
    pthread_cond_t cv;
    pthread_t thread;
    RgQueueOps ops;
    void *ctx;
    Entry entries[SLOTS];
    unsigned read,write,count;
    size_t budget,used,peak;
    uint64_t issued,completed;
    int ready,stopping,failed,done;
};
static void discard(RgQueue *q){
    while(q->count){
        Entry *e=&q->entries[q->read];
        q->used-=e->bytes;free(e->payload);memset(e,0,sizeof *e);
        q->read=(q->read+1)%SLOTS;q->count--;
    }
}
static void *worker(void *arg){
    RgQueue *q=arg;
    int ok=q->ops.init(q->ctx);
    pthread_mutex_lock(&q->m);
    q->ready=1;
    if(!ok)q->failed=q->stopping=1;
    pthread_cond_broadcast(&q->cv);
    while(!q->failed){
        while(!q->count&&!q->stopping)pthread_cond_wait(&q->cv,&q->m);
        if(!q->count&&q->stopping)break;
        Entry e=q->entries[q->read];memset(&q->entries[q->read],0,sizeof e);
        q->read=(q->read+1)%SLOTS;q->count--;
        pthread_cond_broadcast(&q->cv);
        pthread_mutex_unlock(&q->m);
        ok=q->ops.execute(q->ctx,e.op,e.payload,e.bytes);
        free(e.payload);
        pthread_mutex_lock(&q->m);
        q->used-=e.bytes;
        if(ok)q->completed=e.ticket;
        else {q->failed=q->stopping=1;discard(q);}
        pthread_cond_broadcast(&q->cv);
    }
    pthread_mutex_unlock(&q->m);
    q->ops.cleanup(q->ctx);
    pthread_mutex_lock(&q->m);q->done=1;pthread_cond_broadcast(&q->cv);pthread_mutex_unlock(&q->m);
    return NULL;
}
RgQueue *rg_queue_open(size_t budget,RgQueueOps ops,void *ctx){
    if(!budget||!ops.init||!ops.execute||!ops.cleanup)return NULL;
    RgQueue *q=calloc(1,sizeof *q);if(!q)return NULL;
    q->budget=budget;q->ops=ops;q->ctx=ctx;
    if(pthread_mutex_init(&q->m,NULL)){free(q);return NULL;}
    if(pthread_cond_init(&q->cv,NULL)){pthread_mutex_destroy(&q->m);free(q);return NULL;}
    if(pthread_create(&q->thread,NULL,worker,q)){
        pthread_cond_destroy(&q->cv);pthread_mutex_destroy(&q->m);free(q);return NULL;
    }
    pthread_mutex_lock(&q->m);
    while(!q->ready)pthread_cond_wait(&q->cv,&q->m);
    int failed=q->failed;pthread_mutex_unlock(&q->m);
    if(failed){rg_queue_close(q);return NULL;}
    return q;
}
int rg_queue_submit(RgQueue *q,unsigned op,const void *payload,size_t bytes,uint64_t *ticket){
    if(!q||!ticket||!payload||!bytes||bytes>q->budget)return 0;
    pthread_mutex_lock(&q->m);
    while(!q->stopping&&(q->count==SLOTS||bytes>q->budget-q->used))pthread_cond_wait(&q->cv,&q->m);
    if(q->stopping||q->issued==UINT64_MAX){pthread_mutex_unlock(&q->m);return 0;}
    void *copy=malloc(bytes);
    if(!copy){pthread_mutex_unlock(&q->m);return 0;}
    memcpy(copy,payload,bytes);
    *ticket=++q->issued;
    q->entries[q->write]=(Entry){op,copy,bytes,*ticket};
    q->write=(q->write+1)%SLOTS;q->count++;
    q->used+=bytes;if(q->used>q->peak)q->peak=q->used;
    pthread_cond_broadcast(&q->cv);pthread_mutex_unlock(&q->m);return 1;
}
int rg_queue_wait(RgQueue *q,uint64_t ticket){
    if(!q||!ticket)return 0;
    pthread_mutex_lock(&q->m);
    if(ticket>q->issued){pthread_mutex_unlock(&q->m);return 0;}
    while(q->completed<ticket&&!q->failed&&!q->done)pthread_cond_wait(&q->cv,&q->m);
    int ok=q->completed>=ticket;
    pthread_mutex_unlock(&q->m);return ok;
}
size_t rg_queue_peak(RgQueue *q){
    if(!q)return 0;
    pthread_mutex_lock(&q->m);size_t peak=q->peak;pthread_mutex_unlock(&q->m);return peak;
}
void rg_queue_stop(RgQueue *q){
    if(!q)return;
    pthread_mutex_lock(&q->m);q->stopping=1;pthread_cond_broadcast(&q->cv);pthread_mutex_unlock(&q->m);
}
int rg_queue_close(RgQueue *q){
    if(!q)return 0;
    rg_queue_stop(q);
    pthread_join(q->thread,NULL);
    int ok=!q->failed;
    pthread_cond_destroy(&q->cv);pthread_mutex_destroy(&q->m);free(q);return ok;
}
