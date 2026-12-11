/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "regenesis_asset.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(int ok,const char *why) {
    if(!ok){fprintf(stderr,"asset reader FAIL: %s\n",why);exit(1);}
}
int main(int argc,char **argv) {
    check(argc==4,"raw, RGPK and corrupt RGPK fixture paths required");
    RgAssetReader *raw=rg_asset_open(argv[1],RG_ASSET_RAW);
    RgAssetReader *packed=rg_asset_open(argv[2],RG_ASSET_RGPK);
    check(raw&&packed,"open");
    uint64_t len=0,packed_len=0;
    check(rg_asset_size(raw,&len)==0&&rg_asset_size(packed,&packed_len)==0&&len==packed_len,"sizes");
    check(len==3*256*1024+37,"fixture length");
    unsigned char a[4096],b[4096];
    uint32_t rng=123456789u;
    for(unsigned i=0;i<2048;i++){
        rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
        uint64_t offset=rng%(len+4096);
        int64_t n=rg_asset_read_at(raw,offset,a,sizeof a);
        int64_t m=rg_asset_read_at(packed,offset,b,sizeof b);
        check(n>=0&&n==m&&memcmp(a,b,(size_t)n)==0,"random read mismatch");
    }
    check(rg_asset_read_at(packed,256*1024-17,a,64)==64,"cross-block read");
    check(rg_asset_read_at(raw,256*1024-17,b,64)==64&&memcmp(a,b,64)==0,"cross-block bytes");
    check(rg_asset_read_at(packed,len-3,a,64)==3,"short EOF");
    check(rg_asset_read_at(packed,UINT64_MAX,a,64)==0,"offset beyond EOF");
    check(rg_asset_read_at(packed,0,NULL,1)==-1,"null output");
    check(rg_asset_open(argv[2],99)==NULL,"bad mode");
    RgAssetReader *bad=rg_asset_open(argv[3],RG_ASSET_RGPK);
    check(bad!=NULL,"corrupt checksum fixture opens structurally");
    check(rg_asset_read_at(bad,0,a,1)==-1,"checksum corruption fails closed");
    rg_asset_close(bad);
    RgAssetReader *extra[6];
    for(unsigned i=0;i<6;i++){extra[i]=rg_asset_open(argv[2],RG_ASSET_RGPK);check(extra[i]!=NULL,"handle slot");}
    check(rg_asset_open(argv[2],RG_ASSET_RGPK)==NULL,"ninth handle rejected");
    rg_asset_close(extra[0]);extra[0]=rg_asset_open(argv[2],RG_ASSET_RGPK);
    check(extra[0]!=NULL,"slot reclaimed");
    for(unsigned i=0;i<6;i++)rg_asset_close(extra[i]);
    rg_asset_close(packed);rg_asset_close(raw);
    puts("RGPK C ABI PASS: 2048 random reads, boundary/EOF, corrupt checksum, 8-handle cap");
    return 0;
}
