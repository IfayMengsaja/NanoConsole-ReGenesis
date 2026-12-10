// SPDX-License-Identifier: GPL-2.0-or-later
#include "gles_target.h"
#include <string.h>
#include <limits.h>
static void release(GLuint fbo,GLuint color,GLuint depth){
    if(fbo)glDeleteFramebuffers(1,&fbo);
    if(color)glDeleteTextures(1,&color);
    if(depth)glDeleteRenderbuffers(1,&depth);
}
void rg_target_init(RgTarget *t,size_t budget){memset(t,0,sizeof *t);t->budget=budget;}
void rg_target_close(RgTarget *t){if(t){release(t->fbo,t->color,t->depth);memset(t,0,sizeof *t);}}
int rg_target_bind(RgTarget *t){
    if(!t||!t->fbo)return 0;
    glBindFramebuffer(GL_FRAMEBUFFER,t->fbo);
    glViewport(0,0,(GLsizei)t->width,(GLsizei)t->height);
    return glGetError()==GL_NO_ERROR;
}
int rg_target_resize(RgTarget *t,unsigned w,unsigned h){
    if(!t||!w||!h||w>2048||h>2048)return 0;
    if(t->fbo&&w==t->width&&h==t->height)return rg_target_bind(t);
    GLint maxtex=0,maxrb=0;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxtex);glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE,&maxrb);
    if(glGetError()!=GL_NO_ERROR||maxtex<=0||maxrb<=0||w>(unsigned)maxtex||h>(unsigned)maxtex||w>(unsigned)maxrb||h>(unsigned)maxrb)return 0;
    /* RGBA8 + conservative 4 bytes per D24 depth pixel. */
    size_t bytes=(size_t)w*h*8;
    if(t->bytes>t->budget||bytes>t->budget-t->bytes)return 0;
    GLuint f=0,c=0,z=0;
    glGenTextures(1,&c);glBindTexture(GL_TEXTURE_2D,c);
    glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,(GLsizei)w,(GLsizei)h);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glGenRenderbuffers(1,&z);glBindRenderbuffer(GL_RENDERBUFFER,z);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,(GLsizei)w,(GLsizei)h);
    glGenFramebuffers(1,&f);glBindFramebuffer(GL_FRAMEBUFFER,f);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,c,0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,z);
    GLenum status=glCheckFramebufferStatus(GL_FRAMEBUFFER),err=glGetError();
    glBindTexture(GL_TEXTURE_2D,0);glBindRenderbuffer(GL_RENDERBUFFER,0);
    if(!f||!c||!z||status!=GL_FRAMEBUFFER_COMPLETE||err!=GL_NO_ERROR){
        release(f,c,z);glBindFramebuffer(GL_FRAMEBUFFER,t->fbo);return 0;
    }
    /* Initialize all new storage; no reliance on undefined GPU contents. */
    GLboolean sc=glIsEnabled(GL_SCISSOR_TEST),dm=GL_TRUE,cm[4];
    GLfloat oldc[4],oldd=1;
    glGetBooleanv(GL_DEPTH_WRITEMASK,&dm);glGetBooleanv(GL_COLOR_WRITEMASK,cm);
    glGetFloatv(GL_COLOR_CLEAR_VALUE,oldc);glGetFloatv(GL_DEPTH_CLEAR_VALUE,&oldd);
    glDisable(GL_SCISSOR_TEST);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_TRUE);
    glClearColor(0,0,0,1);glClearDepthf(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glClearColor(oldc[0],oldc[1],oldc[2],oldc[3]);glClearDepthf(oldd);glColorMask(cm[0],cm[1],cm[2],cm[3]);glDepthMask(dm);
    if(sc)glEnable(GL_SCISSOR_TEST);
    if(glGetError()!=GL_NO_ERROR){release(f,c,z);glBindFramebuffer(GL_FRAMEBUFFER,t->fbo);return 0;}
    if(t->bytes+bytes>t->peak)t->peak=t->bytes+bytes;
    release(t->fbo,t->color,t->depth);
    t->fbo=f;t->color=c;t->depth=z;t->width=w;t->height=h;t->bytes=bytes;
    return rg_target_bind(t);
}
int rg_target_read(RgTarget *t,uint32_t *argb,size_t count){
    if(!t||!t->fbo||!argb||count!=(size_t)t->width*t->height||!rg_target_bind(t))return 0;
    glPixelStorei(GL_PACK_ALIGNMENT,4);
    for(unsigned y=0;y<t->height;y++){
        glReadPixels(0,(GLint)(t->height-1-y),(GLsizei)t->width,1,GL_RGBA,GL_UNSIGNED_BYTE,t->row);
        if(glGetError()!=GL_NO_ERROR)return 0;
        for(unsigned x=0;x<t->width;x++){
            const unsigned char *p=t->row+4*x;
            argb[(size_t)y*t->width+x]=(uint32_t)p[3]<<24|(uint32_t)p[0]<<16|(uint32_t)p[1]<<8|p[2];
        }
    }
    return 1;
}
int rg_target_write_rows(RgTarget *t,const uint32_t *argb,size_t count,unsigned y0,unsigned y1){
    if(!t||!t->fbo||!argb||y0>=y1||y1>t->height||count!=(size_t)t->width*(y1-y0))return 0;
    /* Detach the current draw binding while updating its attached texture. */
    glBindFramebuffer(GL_FRAMEBUFFER,0);glBindTexture(GL_TEXTURE_2D,t->color);glPixelStorei(GL_UNPACK_ALIGNMENT,4);
    int ok=1;
    for(unsigned y=y0;y<y1;y++){
        for(unsigned x=0;x<t->width;x++){
            uint32_t a=argb[(size_t)(y-y0)*t->width+x];
            unsigned char *p=t->row+4*x;p[0]=(unsigned char)(a>>16);p[1]=(unsigned char)(a>>8);p[2]=(unsigned char)a;p[3]=(unsigned char)(a>>24);
        }
        glTexSubImage2D(GL_TEXTURE_2D,0,0,(GLint)(t->height-1-y),(GLsizei)t->width,1,GL_RGBA,GL_UNSIGNED_BYTE,t->row);
        if(glGetError()!=GL_NO_ERROR){ok=0;break;}
    }
    glBindTexture(GL_TEXTURE_2D,0);
    return rg_target_bind(t)&&ok;
}
int rg_target_present(RgTarget *t,unsigned w,unsigned h,int linear){
    if(!t||!t->fbo||!w||!h||w>INT_MAX||h>INT_MAX)return 0;
    unsigned dw=w,dh=h;
    if((uint64_t)w*t->height>(uint64_t)h*t->width)dw=(unsigned)((uint64_t)h*t->width/t->height);
    else dh=(unsigned)((uint64_t)w*t->height/t->width);
    if(!dw||!dh)return 0;
    unsigned x=(w-dw)/2,y=(h-dh)/2;
    GLboolean sc=glIsEnabled(GL_SCISSOR_TEST),cm[4];GLfloat old[4];
    glGetBooleanv(GL_COLOR_WRITEMASK,cm);glGetFloatv(GL_COLOR_CLEAR_VALUE,old);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);glDisable(GL_SCISSOR_TEST);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,t->fbo);
    glBlitFramebuffer(0,0,(GLint)t->width,(GLint)t->height,(GLint)x,(GLint)y,(GLint)(x+dw),(GLint)(y+dh),GL_COLOR_BUFFER_BIT,linear?GL_LINEAR:GL_NEAREST);
    glClearColor(old[0],old[1],old[2],old[3]);glColorMask(cm[0],cm[1],cm[2],cm[3]);if(sc)glEnable(GL_SCISSOR_TEST);
    int ok=glGetError()==GL_NO_ERROR;
    return rg_target_bind(t)&&ok;
}
