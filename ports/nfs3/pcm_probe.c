// SPDX-License-Identifier: GPL-2.0-or-later
#include "pcm_write.h"
#include <stdio.h>
#include <stdlib.h>
typedef struct{const int16_t *start;unsigned offset,calls;int mode;} Mock;
static int32_t sink(void *ctx,const int16_t *pcm,uint32_t frames){
    Mock *m=ctx;
    if(pcm!=m->start+2*m->offset||!frames)abort();
    m->calls++;
    if(m->mode==1)return 0;
    if(m->mode==2)return -1;
    if(m->mode==3)return (int32_t)frames+1;
    if(m->mode==4&&m->calls>1)return -1;
    unsigned n=m->mode==5?1:frames>3?3:frames;
    m->offset+=n;return (int32_t)n;
}
static void require(int ok){if(!ok){fputs("PCM write FAIL\n",stderr);exit(1);}}
int main(void){
    int16_t pcm[256]={0};uint32_t n=99;Mock m={.start=pcm};
    require(rg_pcm_write(sink,&m,pcm,8,&n)&&n==8&&m.calls==3);
    m=(Mock){.start=pcm,.mode=1};require(!rg_pcm_write(sink,&m,pcm,8,&n)&&n==0&&m.calls==3);
    m=(Mock){.start=pcm,.mode=2};require(!rg_pcm_write(sink,&m,pcm,8,&n)&&n==0);
    m=(Mock){.start=pcm,.mode=3};require(!rg_pcm_write(sink,&m,pcm,8,&n)&&n==0);
    m=(Mock){.start=pcm,.mode=4};require(!rg_pcm_write(sink,&m,pcm,8,&n)&&n==3);
    m=(Mock){.start=pcm,.mode=5};require(!rg_pcm_write(sink,&m,pcm,128,&n)&&n==64);
    require(!rg_pcm_write(sink,&m,pcm,16385,&n)&&n==0);
    require(rg_pcm_write(sink,&m,NULL,0,&n)&&n==0);
    puts("NFS3 PCM write PASS: partial writes, no progress, errors, invalid counts, bounded attempts.");
    return 0;
}
