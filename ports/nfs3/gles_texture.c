// SPDX-License-Identifier: GPL-2.0-or-later
#include "gles_texture.h"
#include <stdlib.h>
#include <string.h>
static uint32_t dim(uint32_t n,unsigned level){n>>=level;return n?n:1;}
static int valid(const RgTextures *t,int id){return t&&t->slots&&id>0&&id<RG_TEXTURE_SLOTS&&t->slots[id].name;}
int rg_tex_init(RgTextures *t,size_t budget){
    if(!t||!budget)return 0;
    memset(t,0,sizeof *t);
    glGetIntegerv(GL_MAX_TEXTURE_SIZE,&t->max_side);
    if(glGetError()!=GL_NO_ERROR||t->max_side<=0)return 0;
    if(t->max_side>RG_TEXTURE_MAX_SIDE)t->max_side=RG_TEXTURE_MAX_SIDE;
    t->slots=calloc(RG_TEXTURE_SLOTS,sizeof *t->slots);
    if(!t->slots)return 0;
    t->budget=budget;t->next_id=1;return 1;
}
int rg_tex_free(RgTextures *t,int id){
    if(!valid(t,id))return 0;
    RgTexture *s=&t->slots[id];
    glDeleteTextures(1,&s->name);
    if(glGetError()!=GL_NO_ERROR)return 0;
    t->used-=s->bytes;memset(s,0,sizeof *s);return 1;
}
void rg_tex_close(RgTextures *t){
    if(!t)return;
    if(t->slots){for(int i=1;i<RG_TEXTURE_SLOTS;i++)if(t->slots[i].name)glDeleteTextures(1,&t->slots[i].name);free(t->slots);}
    memset(t,0,sizeof *t);
}
int rg_tex_new(RgTextures *t,uint32_t w,uint32_t h,uint32_t flags){
    if(!t||!t->slots||!w||!h||w>(uint32_t)t->max_side||h>(uint32_t)t->max_side||(flags&~(0xffu|GFX_TEX_AUTOMIP)))return 0;
    uint32_t levels=flags&0xffu,max=1;
    for(uint32_t n=w>h?w:h;n>1;n>>=1)max++;
    if(!levels||levels>max)return 0;
    size_t bytes=0;
    for(unsigned i=0;i<levels;i++)bytes+=(size_t)dim(w,i)*dim(h,i)*4u;
    if(t->used>t->budget||bytes>t->budget-t->used)return 0;
    unsigned id=t->next_id;
    for(unsigned i=0;i<RG_TEXTURE_SLOTS-1&&t->slots[id].name;i++)id=id==RG_TEXTURE_SLOTS-1?1:id+1;
    if(t->slots[id].name)return 0;
    GLuint name=0;glGenTextures(1,&name);if(!name)return 0;
    glBindTexture(GL_TEXTURE_2D,name);
    glTexStorage2D(GL_TEXTURE_2D,(GLsizei)levels,GL_RGBA8,(GLsizei)w,(GLsizei)h);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,(GLint)levels-1);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    if(glGetError()!=GL_NO_ERROR){glDeleteTextures(1,&name);return 0;}
    t->slots[id]=(RgTexture){.name=name,.w=w,.h=h,.levels=levels,.bytes=bytes,.automatic=(flags&GFX_TEX_AUTOMIP)!=0,.sampler_key=-1};
    t->used+=bytes;if(t->used>t->peak)t->peak=t->used;
    t->next_id=id==RG_TEXTURE_SLOTS-1?1:id+1;
    return (int)id;
}
int rg_tex_upload(RgTextures *t,int id,uint32_t level,uint32_t w,uint32_t h,const uint32_t *argb,size_t count){
    if(!valid(t,id)||!argb)return 0;
    RgTexture *s=&t->slots[id];
    if(level>=s->levels||w!=dim(s->w,level)||h!=dim(s->h,level)||count!=(size_t)w*h)return 0;
    s->uploaded&=~(1u<<level);
    glBindTexture(GL_TEXTURE_2D,s->name);glPixelStorei(GL_UNPACK_ALIGNMENT,4);
    /* 0xAARRGGBB -> RGBA bytes. No full-size temporary texture copy. */
    for(uint32_t y=0;y<h;y++){
        for(uint32_t x=0;x<w;x++){
            uint32_t a=argb[(size_t)y*w+x];
            t->row[4*x]=(unsigned char)(a>>16);t->row[4*x+1]=(unsigned char)(a>>8);
            t->row[4*x+2]=(unsigned char)a;t->row[4*x+3]=(unsigned char)(a>>24);
        }
        glTexSubImage2D(GL_TEXTURE_2D,(GLint)level,0,(GLint)y,(GLsizei)w,1,GL_RGBA,GL_UNSIGNED_BYTE,t->row);
        if(glGetError()!=GL_NO_ERROR)return 0;
    }
    s->uploaded|=1u<<level;return 1;
}
GLuint rg_tex_bind(RgTextures *t,int id,const GfxState *state){
    if(!valid(t,id)||!state||state->address>GFX_ADDR_MIRROR||state->linear>1||state->mip>3)return 0;
    RgTexture *s=&t->slots[id];
    unsigned mip=s->automatic?(state->linear?3u:0u):s->levels>1?state->mip:0;
    if(s->levels==1)mip=0;
    unsigned needed=mip?(1u<<s->levels)-1u:1u;
    if((s->uploaded&needed)!=needed)return 0;
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,s->name);
    int key=(int)(state->linear|(state->address<<1)|(mip<<3));
    if(key!=s->sampler_key){
        GLenum wrap=state->address==GFX_ADDR_WRAP?GL_REPEAT:state->address==GFX_ADDR_MIRROR?GL_MIRRORED_REPEAT:GL_CLAMP_TO_EDGE;
        GLenum filter=!mip?(state->linear?GL_LINEAR:GL_NEAREST):mip==3?(state->linear?GL_LINEAR_MIPMAP_LINEAR:GL_NEAREST_MIPMAP_LINEAR):(state->linear?GL_LINEAR_MIPMAP_NEAREST:GL_NEAREST_MIPMAP_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,(GLint)wrap);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,(GLint)wrap);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,state->linear?GL_LINEAR:GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,(GLint)filter);
        if(glGetError()!=GL_NO_ERROR)return 0;
        s->sampler_key=key;
    }
    return glGetError()==GL_NO_ERROR?s->name:0;
}
