// SPDX-License-Identifier: GPL-2.0-or-later
#include "audio_android.h"
#include <math.h>
#include <stdio.h>
#include <time.h>
int main(void){
    const uint32_t rate=44100,chunk=441;int16_t pcm[882];
    if(!audio_open(rate)){fputs("AAudio open FAIL\n",stderr);return 1;}
    for(unsigned block=0;block<40;block++){
        for(unsigned i=0;i<chunk;i++){
            int16_t s=(int16_t)(1500*sin(6.283185307179586*440.0*(block*chunk+i)/rate));
            pcm[2*i]=pcm[2*i+1]=s;
        }
        audio_push(pcm,chunk);
        if(!rg_audio_ok()){audio_close();return 1;}
    }
    struct timespec delay={0,10000000};
    for(unsigned i=0;i<100&&audio_queued();i++)nanosleep(&delay,NULL);
    uint32_t remaining=audio_queued();audio_close();
    if(remaining){fprintf(stderr,"AAudio drain FAIL: %u frames remain\n",remaining);return 1;}
    puts("NFS3 AAudio probe PASS: 17640 stereo PCM frames submitted and endpoint queue drained.");
    return 0;
}
