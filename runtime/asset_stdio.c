/* SPDX-License-Identifier: GPL-2.0-or-later */
#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64
#include "regenesis_asset_stdio.h"
#include "regenesis_asset.h"
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sys/types.h>

typedef struct {
    RgAssetReader *reader;
    uint64_t length, position;
} Cookie;

static int64_t read_bytes(Cookie *c, char *buf, size_t n) {
    if(n > INT_MAX) n=INT_MAX;
    int64_t got=rg_asset_read_at(c->reader,c->position,(uint8_t*)buf,n);
    if(got<0){errno=EIO;return -1;}
    c->position+=(uint64_t)got;
    return got;
}
static int seek_bytes(Cookie *c, int64_t delta, int whence, uint64_t *out) {
    uint64_t base;
    if(whence==SEEK_SET)base=0;
    else if(whence==SEEK_CUR)base=c->position;
    else if(whence==SEEK_END)base=c->length;
    else {errno=EINVAL;return -1;}
    uint64_t pos;
    if(delta<0){
        uint64_t mag=(uint64_t)(-(delta+1))+1;
        if(mag>base){errno=EINVAL;return -1;}
        pos=base-mag;
    } else {
        if((uint64_t)delta>(uint64_t)INT64_MAX-base){errno=EOVERFLOW;return -1;}
        pos=base+(uint64_t)delta;
    }
    c->position=pos;*out=pos;return 0;
}
static int release_cookie(void *ptr) {
    Cookie *c=ptr;
    rg_asset_close(c->reader);free(c);return 0;
}
#ifdef __ANDROID__
static int callback_read(void *p,char *buf,int n) {
    if(n<0){errno=EINVAL;return -1;}
    return (int)read_bytes(p,buf,(size_t)n);
}
static fpos64_t callback_seek(void *p,fpos64_t delta,int whence) {
    uint64_t pos;
    if(seek_bytes(p,delta,whence,&pos)!=0)return -1;
    return (fpos64_t)pos;
}
#else
static ssize_t callback_read(void *p,char *buf,size_t n) {
    return (ssize_t)read_bytes(p,buf,n);
}
static int callback_seek(void *p,off64_t *delta,int whence) {
    uint64_t pos;
    if(seek_bytes(p,*delta,whence,&pos)!=0)return -1;
    *delta=(off64_t)pos;return 0;
}
#endif
/* Takes ownership of reader. */
static FILE *cookie_file(RgAssetReader *reader) {
    Cookie *c=calloc(1,sizeof *c);
    if(!c){rg_asset_close(reader);return NULL;}
    c->reader=reader;
    if(rg_asset_size(reader,&c->length)!=0||c->length>(uint64_t)INT64_MAX){
        release_cookie(c);errno=EOVERFLOW;return NULL;
    }
#ifdef __ANDROID__
    FILE *f=funopen64(c,callback_read,NULL,callback_seek,release_cookie);
#else
    cookie_io_functions_t ops={.read=callback_read,.write=NULL,.seek=callback_seek,.close=release_cookie};
    FILE *f=fopencookie(c,"rb",ops);
#endif
    if(!f)release_cookie(c);
    return f;
}
FILE *rg_asset_fopen(const char *path) {
    RgAssetReader *reader=rg_asset_open(path,RG_ASSET_RGPK);
    if(!reader){errno=EIO;return NULL;}
    return cookie_file(reader);
}
/* Directory override state: configured once from the environment, then read-only. */
static pthread_mutex_t vfs_lock=PTHREAD_MUTEX_INITIALIZER;
static RgVfs *vfs_cache;
static char vfs_cache_dir[PATH_MAX];
static RgVfs *vfs_get(const char *dir) {
    pthread_mutex_lock(&vfs_lock);
    if(!vfs_cache||strcmp(vfs_cache_dir,dir)){
        if(vfs_cache){rg_vfs_close(vfs_cache);vfs_cache=NULL;}
        if(strlen(dir)<sizeof vfs_cache_dir){
            vfs_cache=rg_vfs_open(dir);
            if(vfs_cache)strcpy(vfs_cache_dir,dir);
        }
    }
    RgVfs *v=vfs_cache;
    pthread_mutex_unlock(&vfs_lock);
    return v;
}
/* Returns 1 and sets *out when the open was handled (NULL = failure, errno set), 0 to fall through. */
static int vfs_fopen(const char *path,const char *mode,FILE **out) {
    const char *game=getenv("RG_NFS3_GAME_DIR"),*dir=getenv("RG_NFS3_PACK_DIR");
    if(!game||!*game||!dir||!*dir||strcmp(mode,"rb"))return 0;
    size_t n=strlen(game);
    while(n>1&&game[n-1]=='/')n--;
    if(strncmp(path,game,n)||path[n]!='/'||!path[n+1])return 0;
    const char *logical=path+n+1;
    RgVfs *v=vfs_get(dir);
    if(!v){errno=EIO;*out=NULL;return 1;}              /* configured but unusable: fail loudly */
    uint64_t packed_len;
    if(rg_vfs_file_size(v,logical,&packed_len)!=0)return 0;  /* not packed (saves, configs): plain file */
    FILE *original=fopen(path,"rb");                     /* original stays the authority for existence and length */
    if(!original){*out=NULL;return 1;}
    int ok=fseeko(original,0,SEEK_END)==0;
    off_t len=ok?ftello(original):-1;
    fclose(original);
    RgAssetReader *r=(ok&&len>=0&&(uint64_t)len==packed_len)?rg_vfs_open_file(v,logical):NULL;
    if(!r){errno=EIO;*out=NULL;return 1;}
    *out=cookie_file(r);
    return 1;
}
FILE *rg_nfs3_fopen(const char *path,const char *mode) {
    FILE *vf;
    if(vfs_fopen(path,mode,&vf))return vf;
    const char *raw=getenv("RG_NFS3_ASSET_RAW"),*pack=getenv("RG_NFS3_ASSET_PACK");
    if(!raw||!*raw||!pack||!*pack||strcmp(mode,"rb")||strcmp(path,raw))
        return fopen(path,mode);
    /* Preserve the original and ensure the override exposes the same length.
     * Content identity must be verified offline with rg-pack verify first. */
    FILE *original=fopen(path,"rb");
    if(!original)return NULL;
    FILE *packed=rg_asset_fopen(pack);
    if(!packed){fclose(original);return NULL;}
    int ok=fseeko(original,0,SEEK_END)==0&&fseeko(packed,0,SEEK_END)==0;
    if(ok){
        off_t len=ftello(original),other=ftello(packed);
        ok=len>=0&&len==other&&fseeko(packed,0,SEEK_SET)==0;
    }
    fclose(original);
    if(!ok){fclose(packed);errno=EIO;return NULL;}
    return packed;
}
