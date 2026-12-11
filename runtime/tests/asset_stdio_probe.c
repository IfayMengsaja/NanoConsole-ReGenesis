/* SPDX-License-Identifier: GPL-2.0-or-later */
#define _POSIX_C_SOURCE 200809L
#include "regenesis_asset_stdio.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static void check(int ok,const char *msg){
    if(!ok){fprintf(stderr,"stdio probe FAIL: %s\n",msg);exit(1);}
}
int main(int argc,char **argv){
    check(argc==4||argc==7,"raw pack corrupt [game_dir pack_dir relative_file]");
    FILE *raw=fopen(argv[1],"rb"),*p=rg_asset_fopen(argv[2]);
    check(raw&&p,"open");
    unsigned char a[4096],b[4096];
    uint32_t rng=123456789;
    for(unsigned i=0;i<512;i++){
        rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
        long off=rng%(3*256*1024+37+8192);
        check(fseek(raw,off,SEEK_SET)==0&&fseek(p,off,SEEK_SET)==0,"seek");
        size_t n=fread(a,1,sizeof a,raw),m=fread(b,1,sizeof b,p);
        check(n==m&&!ferror(raw)&&!ferror(p)&&memcmp(a,b,n)==0,"read");
        check(ftell(raw)==ftell(p),"position");
    }
    check(fseek(p,-3,SEEK_END)==0&&fread(a,1,64,p)==3&&feof(p),"EOF");
    check(fseek(p,0,SEEK_SET)==0&&!feof(p),"clear EOF");
    check(fseek(p,-1,SEEK_SET)!=0,"negative seek");
    fclose(p);fclose(raw);
    p=rg_asset_fopen(argv[3]);check(p!=NULL,"corrupt open");
    check(fread(a,1,1,p)==0&&ferror(p),"corruption is an IO error");fclose(p);
    check(setenv("RG_NFS3_ASSET_RAW",argv[1],1)==0,"select raw");
    check(setenv("RG_NFS3_ASSET_PACK",argv[2],1)==0,"select pack");
    p=rg_nfs3_fopen(argv[1],"rb");check(p&&fread(a,1,1,p)==1&&a[0]=='A',"selected override");fclose(p);
    check(setenv("RG_NFS3_ASSET_PACK",argv[3],1)==0,"select bad pack");
    p=rg_nfs3_fopen(argv[1],"rb");check(p&&fread(a,1,1,p)==0&&ferror(p),"no silent fallback");fclose(p);
    p=rg_nfs3_fopen(argv[1],"r+b");check(p&&fread(a,1,1,p)==1&&a[0]=='A',"write-capable open remains raw");fclose(p);
    unsetenv("RG_NFS3_ASSET_PACK");
    p=rg_nfs3_fopen(argv[1],"rb");check(p&&fread(a,1,1,p)==1&&a[0]=='A',"default raw");fclose(p);
    if(argc==7){
        char full[4096],late[4096];
        snprintf(full,sizeof full,"%s/%s",argv[4],argv[6]);snprintf(late,sizeof late,"%s/LATE.TXT",argv[4]);
        check(setenv("RG_NFS3_GAME_DIR",argv[4],1)==0&&setenv("RG_NFS3_PACK_DIR",argv[5],1)==0,"select dirs");
        FILE *o=fopen(full,"rb"),*v=rg_nfs3_fopen(full,"rb");
        check(o&&v,"dir override open");
        for(unsigned i=0;i<64;i++){
            long off=(long)(i*9973u%(300*1024));
            check(fseek(o,off,SEEK_SET)==0&&fseek(v,off,SEEK_SET)==0,"dir seek");
            size_t n=fread(a,1,sizeof a,o),m=fread(b,1,sizeof b,v);
            check(n==m&&memcmp(a,b,n)==0,"dir read");
        }
        fclose(o);fclose(v);
        v=rg_nfs3_fopen(late,"rb");check(v&&fread(a,1,1,v)==1&&a[0]=='z',"unpacked file falls back to raw");fclose(v);
        v=rg_nfs3_fopen(full,"r+b");check(v&&fread(a,1,1,v)==1,"write-capable open stays raw");fclose(v);
        check(setenv("RG_NFS3_PACK_DIR","/nonexistent-pack-dir",1)==0,"select bad dir");
        check(rg_nfs3_fopen(full,"rb")==NULL,"unusable pack dir fails loudly");
        unsetenv("RG_NFS3_PACK_DIR");unsetenv("RG_NFS3_GAME_DIR");
    }
    puts("RGPK stdio PASS: seek/read/tell/EOF/corruption and opt-in override");
    return 0;
}
