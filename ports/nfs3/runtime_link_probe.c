// SPDX-License-Identifier: GPL-2.0-or-later
// Real upstream HLE + allocator + platform link probe; no lifted game code.
#define _POSIX_C_SOURCE 200809L
#include "rt.h"
#include "plat.h"
#include "net.h"
#include "online.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define ARENA (8u*1024u*1024u)
#define STACK 0x100u
#define PATH_AT 0x200u
#define BUFFER 0x1000u
#define GOT 0x300u
#define INVALID 0xffffffffu
const char nfs3_build_id[]="ReGenesis public runtime link probe (no lifted module)";
void thrash_register(void);
void eacsnd_register(void);
static void require(int ok,const char *msg){if(!ok){fprintf(stderr,"runtime-link FAIL: %s\n",msg);exit(1);}}
static uint32_t call(const char *name,const uint32_t *args,unsigned n){
    const HleEntry *e=hle_kernel32;
    while(e->name && strcmp(e->name,name))++e;
    require(e->fn!=NULL,"missing kernel export");
    Cpu c={0};c.r[4]=STACK;
    ST32(STACK,0xfeedfaceu);
    for(unsigned i=0;i<n;++i)ST32(STACK+4+4*i,args[i]);
    e->fn(&c);
    require(c.r[4]==STACK+4+4*n,"stdcall stack imbalance");
    return c.r[0];
}
static uint32_t open_file(void){
    const uint32_t args[]={PATH_AT,0x80000000u,1,0,3,0,0};
    uint32_t h=call("CreateFileA",args,7);
    require(h!=INVALID&&h!=0,"CreateFileA");
    return h;
}
static void close_file(uint32_t h){require(call("CloseHandle",&h,1)==1,"CloseHandle");}
static void check_read(uint32_t h,uint32_t offset,uint32_t len,const unsigned char *expected){
    const uint32_t seek[]={h,offset,0,0};
    require(call("SetFilePointer",seek,4)==offset,"SetFilePointer");
    const uint32_t read_args[]={h,BUFFER,len,GOT,0};
    require(call("ReadFile",read_args,5)==1&&LD32(GOT)==len,"ReadFile");
    require(memcmp(X86_PTR(BUFFER),expected,len)==0,"read bytes differ");
}
int main(int argc,char **argv){
    require(argc==2&&argv[1][0]=='/',"usage: runtime-link-probe /absolute/fixture-directory");
    require(strlen(argv[1])+32<sizeof g_host_root,"fixture path too long");
    snprintf(g_host_root,sizeof g_host_root,"%s",argv[1]);
    char raw[1200],pack[1200],bad[1200];
    snprintf(raw,sizeof raw,"%s/raw.bin",argv[1]);
    snprintf(pack,sizeof pack,"%s/fixture.rgpack",argv[1]);
    snprintf(bad,sizeof bad,"%s/bad.rgpack",argv[1]);
    FILE *f=fopen(raw,"rb");require(f!=NULL,"open raw fixture");
    unsigned char expected[128];
    require(fseek(f,262144-64,SEEK_SET)==0&&fread(expected,1,sizeof expected,f)==sizeof expected,"fixture cross-block bytes");
    fclose(f);
    g_arena_size=ARENA;
    x86_mem=plat_alloc_arena(ARENA);require(x86_mem!=NULL,"allocate synthetic arena");
    galloc_init(0x10000,ARENA);
    memcpy(X86_PTR(PATH_AT),"C:\\NFS3\\raw.bin",16);
    // Register the actual native renderer and mixer; no device is opened.
    thrash_register();eacsnd_register();
    unsetenv("RG_NFS3_ASSET_RAW");unsetenv("RG_NFS3_ASSET_PACK");
    uint32_t h=open_file();
    check_read(h,262144-64,sizeof expected,expected);
    close_file(h);
    require(setenv("RG_NFS3_ASSET_RAW",raw,1)==0&&setenv("RG_NFS3_ASSET_PACK",pack,1)==0,"select packed fixture");
    h=open_file();
    check_read(h,262144-64,sizeof expected,expected);
    const uint32_t size_args[]={h,0};
    uint32_t size=call("GetFileSize",size_args,2);
    require(size==786469,"packed logical size");
    const uint32_t map_args[]={h,0,2,0,0,0};
    uint32_t mapping=call("CreateFileMappingA",map_args,6);
    require(mapping!=0&&mapping!=INVALID,"CreateFileMappingA");
    const uint32_t view_args[]={mapping,4,0,262144-64,sizeof expected};
    uint32_t view=call("MapViewOfFile",view_args,5);
    require(view&&memcmp(X86_PTR(view),expected,sizeof expected)==0,"MapViewOfFile bytes");
    require(call("UnmapViewOfFile",&view,1)==1,"UnmapViewOfFile");
    const uint32_t invalid_view[]={mapping,4,0,size+1,16};
    require(call("MapViewOfFile",invalid_view,5)==0,"reject view outside file");
    // Existing upstream mappings use process-lifetime ownership; short probe exits.
    close_file(mapping);close_file(h);
    require(setenv("RG_NFS3_ASSET_PACK",bad,1)==0,"select corrupt fixture");
    h=open_file();
    const uint32_t read_args[]={h,BUFFER,128,GOT,0};
    require(call("ReadFile",read_args,5)==0&&LD32(GOT)==0,"corrupt pack must not silently fall back");
    close_file(h);
    require(!pn_init()&&pn_socket(1)==PN_ERR&&!online_up()&&!online_start(NULL),"offline network policy");
    puts("NFS3_RUNTIME_LINK_PASS raw/RGPK guest read, mapping, corrupt rejection, offline");
    return 0;
}
