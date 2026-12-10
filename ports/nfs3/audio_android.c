// SPDX-License-Identifier: GPL-2.0-or-later
#include "audio_android.h"
#include "pcm_write.h"
#include <aaudio/AAudio.h>
#include <pthread.h>
#include <stdio.h>
#include <time.h>
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static AAudioStream *stream;
static int healthy;
static void close_locked(void){
    if(stream){AAudioStream_requestStop(stream);AAudioStream_close(stream);stream=NULL;}
    healthy=0;
}
int audio_open(uint32_t rate){
    if(rate!=11025&&rate!=22050&&rate!=44100)return 0;
    pthread_mutex_lock(&lock);close_locked();
    AAudioStreamBuilder *b=NULL;
    aaudio_result_t rc=AAudio_createStreamBuilder(&b);
    if(rc!=AAUDIO_OK||!b){pthread_mutex_unlock(&lock);return 0;}
    AAudioStreamBuilder_setDirection(b,AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setSharingMode(b,AAUDIO_SHARING_MODE_SHARED);
    AAudioStreamBuilder_setPerformanceMode(b,AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setFormat(b,AAUDIO_FORMAT_PCM_I16);
    AAudioStreamBuilder_setChannelCount(b,2);
    AAudioStreamBuilder_setSampleRate(b,(int32_t)rate);
    rc=AAudioStreamBuilder_openStream(b,&stream);
    AAudioStreamBuilder_delete(b);
    if(rc==AAUDIO_OK&&stream&&AAudioStream_getSampleRate(stream)==(int32_t)rate&&AAudioStream_getChannelCount(stream)==2&&AAudioStream_getFormat(stream)==AAUDIO_FORMAT_PCM_I16)
        healthy=AAudioStream_requestStart(stream)==AAUDIO_OK;
    if(!healthy){fprintf(stderr,"NFS3 AAudio open failed or format mismatch: %d\n",(int)rc);close_locked();}
    int ok=healthy;pthread_mutex_unlock(&lock);return ok;
}
void audio_close(void){pthread_mutex_lock(&lock);close_locked();pthread_mutex_unlock(&lock);}
int rg_audio_ok(void){pthread_mutex_lock(&lock);int ok=healthy;pthread_mutex_unlock(&lock);return ok;}
uint32_t audio_queued(void){
    pthread_mutex_lock(&lock);
    uint32_t n=0;
    if(stream&&healthy){
        int64_t w=AAudioStream_getFramesWritten(stream),r=AAudioStream_getFramesRead(stream);
        if(w>=0&&r>=0&&w>r){uint64_t diff=(uint64_t)(w-r);n=diff>UINT32_MAX?UINT32_MAX:(uint32_t)diff;}
    }
    pthread_mutex_unlock(&lock);return n;
}
typedef struct{AAudioStream *s;int64_t deadline;} Writer;
static int64_t now_ns(void){
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t)!=0)return -1;
    return (int64_t)t.tv_sec*1000000000LL+t.tv_nsec;
}
static int32_t write_frames(void *arg,const int16_t *pcm,uint32_t frames){
    Writer *w=arg;int64_t now=now_ns();
    if(now<0||now>=w->deadline)return -1;
    return AAudioStream_write(w->s,pcm,(int32_t)frames,w->deadline-now);
}
void audio_push(const int16_t *lr,uint32_t frames){
    pthread_mutex_lock(&lock);
    if(stream&&healthy&&frames){
        int64_t start=now_ns();Writer w={stream,start+250000000LL};uint32_t written=0;
        if(start<0||!rg_pcm_write(write_frames,&w,lr,frames,&written)){
            fprintf(stderr,"NFS3 AAudio write failed: %u/%u frames\n",written,frames);healthy=0;
        }
    }
    pthread_mutex_unlock(&lock);
}
