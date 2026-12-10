// SPDX-License-Identifier: GPL-2.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "plat.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
int x86_det;
uint64_t rt_det_us;
static void require(int ok,const char *why){if(!ok){fprintf(stderr,"FAIL: %s\n",why);exit(1);}}
static void signal_worker(void *p){plat_sem_post((PlatSem*)p);}
int main(int argc,char **argv){
    require(argc==2,"supply a private writable directory");
    unsigned char *mem=plat_alloc_arena(1024*1024);
    require(mem!=NULL,"arena allocation");
    for(size_t i=0;i<1024*1024;i++)require(mem[i]==0,"arena not zero");
    free(mem);
    x86_det=1;rt_det_us=123456;
    require(plat_ticks_us()==123456&&plat_ticks_ms()==123,"virtual clock");
    plat_sleep_ms(7);require(plat_ticks_us()==130456,"virtual sleep");
    x86_det=0;uint64_t now=plat_ticks_us();plat_sleep_ms(2);require(plat_ticks_us()>=now+1000,"monotonic clock");
    char dir[1024],file[1200];
    require(snprintf(dir,sizeof dir,"%s/rg-nfs3-XXXXXX",argv[1])<(int)sizeof dir,"directory path");
    require(mkdtemp(dir)!=NULL,"test directory");
    require(plat_is_dir(dir)==1,"directory detection");
    require(snprintf(file,sizeof file,"%s/fixture.bin",dir)<(int)sizeof file,"file path");
    FILE *f=fopen(file,"wb");require(f!=NULL,"create fixture");require(fwrite("abc",1,3,f)==3&&fclose(f)==0,"write fixture");
    require(plat_is_dir(file)==0,"file detection");
    PlatDir *d=plat_opendir(dir);require(d!=NULL,"open dir");
    char name[256];uint32_t size;int isdir,found=0;
    while(plat_readdir(d,name,sizeof name,&size,&isdir)){
        if(!strcmp(name,"fixture.bin")){require(size==3&&!isdir,"file metadata");found=1;}
    }
    plat_closedir(d);require(found,"directory listing");
    require(unlink(file)==0&&plat_rmdir(dir)==0,"cleanup");
    PlatSem *s=plat_sem_new();require(s!=NULL,"semaphore");
    require(plat_thread_start(signal_worker,s,65536)==0,"thread start");plat_sem_wait(s);
    require(plat_worker_start(signal_worker,s,65536)==0,"worker start");plat_sem_wait(s);
    require(plat_helper_start(signal_worker,s,65536)==-1,"helper policy");
    puts("NFS3 platform probe PASS: zero arena, deterministic clock, filesystem, threads and semaphore.");
    return 0;
}
