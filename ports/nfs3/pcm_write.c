// SPDX-License-Identifier: GPL-2.0-or-later
#include "pcm_write.h"
int rg_pcm_write(RgPcmSink sink,void *ctx,const int16_t *pcm,uint32_t frames,uint32_t *written){
    if(!written)return 0;
    *written=0;
    if(!sink||(!pcm&&frames)||frames>16384)return 0;
    unsigned idle=0;
    for(unsigned attempts=0;*written<frames&&attempts<64;attempts++){
        uint32_t left=frames-*written;
        int32_t n=sink(ctx,pcm+2u*(*written),left);
        if(n<0||(uint32_t)n>left)return 0;
        if(!n){if(++idle>=3)return 0;continue;}
        idle=0;*written+=(uint32_t)n;
    }
    return *written==frames;
}
