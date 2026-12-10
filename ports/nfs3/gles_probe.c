// SPDX-License-Identifier: GPL-2.0-or-later
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include "gles_draw.h"
#include "gles_texture.h"
#include "gles_target.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void require(int ok,const char *msg){if(!ok){fprintf(stderr,"FAIL: %s (EGL 0x%x GL 0x%x)\n",msg,eglGetError(),glGetError());exit(1);}}
static void pixel(const char *name,int r,int g,int b){
    unsigned char p[4]={0};glReadPixels(16,16,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
    if(abs((int)p[0]-r)>2||abs((int)p[1]-g)>2||abs((int)p[2]-b)>2){
        fprintf(stderr,"%s expected %d,%d,%d got %u,%u,%u\n",name,r,g,b,p[0],p[1],p[2]);exit(1);}
}
static void clear(void){glDepthMask(GL_TRUE);glClearColor(0,0,0,1);glClearDepthf(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
static void draw(RgGles *p,GfxState *s,GLuint tex,uint32_t color,uint32_t spec,float z){
    GfxVertex v[3]={{0,0,z,1,color,spec,0,0},{128,0,z,1,color,spec,0,0},{0,128,z,1,color,spec,0,0}};
    require(rg_gles_draw(p,s,GFX_TRIS,v,3,tex,64,64),"draw");
}
void rg_queue_probe(void);
void rg_backend_probe(void);
int main(void){
    EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);require(d!=EGL_NO_DISPLAY,"display");
    require(eglInitialize(d,NULL,NULL),"initialize");require(eglBindAPI(EGL_OPENGL_ES_API),"bind API");
    EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_DEPTH_SIZE,24,EGL_NONE};
    EGLConfig cfg;EGLint count=0;
    require(eglChooseConfig(d,attrs,&cfg,1,&count)&&count>0,"ES3 config");
    EGLint pa[]={EGL_WIDTH,64,EGL_HEIGHT,64,EGL_NONE},ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    EGLSurface surf=eglCreatePbufferSurface(d,cfg,pa);require(surf!=EGL_NO_SURFACE,"pbuffer");
    EGLContext ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ca);require(ctx!=EGL_NO_CONTEXT,"context");
    require(eglMakeCurrent(d,surf,surf,ctx),"make current");
    printf("GLES renderer: %s\n",(const char*)glGetString(GL_RENDERER));
    glViewport(0,0,64,64);glDisable(GL_DITHER);
    RgGles p;require(rg_gles_init(&p),"pipeline");
    GfxState s={0};clear();draw(&p,&s,0,0xffff0000,0xff000000,.5f);pixel("ARGB",255,0,0);
    clear();s.fog=1;s.fog_color=0x000000ff;draw(&p,&s,0,0xffff0000,0x00000000,.5f);pixel("fog",0,0,255);
    clear();memset(&s,0,sizeof s);s.specular=1;draw(&p,&s,0,0xff400000,0xff002000,.5f);pixel("specular",64,32,0);
    clear();memset(&s,0,sizeof s);s.alpha_test=1;s.alpha_func=GFX_CMP_GREATER;s.alpha_ref=128;draw(&p,&s,0,0x40ff0000,0,.5f);pixel("alpha discard",0,0,0);
    draw(&p,&s,0,0xffff0000,0,.5f);pixel("alpha pass",255,0,0);
    GLuint tex;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);unsigned char rgba[]={32,96,160,255};
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    clear();memset(&s,0,sizeof s);s.tex=1;s.texop=GFX_TEX_DECAL;draw(&p,&s,tex,0xffffffff,0,.5f);pixel("texture decal",32,96,160);
    clear();s.texop=GFX_TEX_MODULATE;draw(&p,&s,tex,0xff80ff00,0,.5f);pixel("texture modulate",16,96,0);
    clear();memset(&s,0,sizeof s);draw(&p,&s,0,0xff000040,0,.5f);s.blend=1;s.blend_fn=GFX_BLEND_ADD;draw(&p,&s,0,0xff400000,0,.5f);pixel("additive",64,0,64);
    clear();memset(&s,0,sizeof s);s.depth_test=1;s.depth_write=1;s.depth_func=GFX_CMP_LESS;draw(&p,&s,0,0xff00ff00,0,.2f);draw(&p,&s,0,0xffff0000,0,.8f);pixel("depth occlusion",0,255,0);
    clear();draw(&p,&s,0,0xff000040,0,.5f);s.blend=1;s.blend_fn=GFX_BLEND_ADD;s.depth_func=GFX_CMP_LEQUAL;draw(&p,&s,0,0xff400000,0,.5f);pixel("headlight additive",64,0,64);
    GLint mask=1;glGetIntegerv(GL_DEPTH_WRITEMASK,&mask);require(mask==0,"light pass must not write depth");
    RgTextures tm;require(rg_tex_init(&tm,84),"texture manager init");
    int tid=rg_tex_new(&tm,4,4,3|GFX_TEX_AUTOMIP);
    require(tid>0&&tm.used==84&&tm.peak==84,"mip-chain budget");
    require(rg_tex_new(&tm,1,1,1)==0,"budget rejection");
    require(rg_tex_new(&tm,0,4,1)==0&&rg_tex_new(&tm,4,4,4)==0,"dimension validation");
    uint32_t argb[16];for(unsigned i=0;i<16;i++)argb[i]=0xff2060a0;
    memset(&s,0,sizeof s);s.tex=tid;s.texop=GFX_TEX_DECAL;s.linear=1;
    require(rg_tex_bind(&tm,tid,&s)==0,"uninitialized texture");
    require(!rg_tex_upload(&tm,tid,0,4,4,argb,15),"short texture input");
    require(rg_tex_upload(&tm,tid,0,4,4,argb,16),"base texture upload");
    require(rg_tex_bind(&tm,tid,&s)==0,"incomplete mip chain");
    require(rg_tex_upload(&tm,tid,1,2,2,argb,4)&&rg_tex_upload(&tm,tid,2,1,1,argb,1),"mip upload");
    GLuint managed=rg_tex_bind(&tm,tid,&s);require(managed!=0,"complete mip chain");
    clear();draw(&p,&s,managed,0xffffffff,0,.5f);pixel("managed ARGB texture",32,96,160);
    require(rg_tex_free(&tm,tid)&&tm.used==0&&tm.peak==84,"budget reclamation");
    require(!rg_tex_free(&tm,tid),"duplicate free");
    require(rg_tex_new(&tm,1,1,1)>0&&tm.used==4,"allocation after free");
    rg_tex_close(&tm);
    puts("NFS3 texture manager PASS: mip chain, ARGB, budget rejection/reuse, bounds and cleanup.");
    RgTarget fb;rg_target_init(&fb,64u*64u*8u+64u*32u*8u);
    require(rg_target_resize(&fb,64,32)&&fb.bytes==16384,"framebuffer allocate");
    GLuint original=fb.fbo;
    require(rg_target_resize(&fb,64,32)&&fb.fbo==original,"same-size framebuffer reuse");
    require(!rg_target_resize(&fb,128,128)&&fb.fbo==original,"resize budget rejection preserves old target");
    uint32_t frame[64*64];
    for(unsigned i=0;i<64*32;i++)frame[i]=i<64*16?0xffff0000:0xff0000ff;
    require(!rg_target_write_rows(&fb,frame,64*32-1,0,32),"short frame write rejection");
    require(rg_target_write_rows(&fb,frame,64*32,0,32),"frame write");
    memset(frame,0,sizeof frame);
    require(rg_target_read(&fb,frame,64*32),"frame read");
    for(unsigned i=0;i<64*32;i++)require(frame[i]==(i<64*16?0xffff0000u:0xff0000ffu),"top-first frame orientation");
    require(rg_target_present(&fb,64,64,0),"letterbox present");
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    pixel("letterbox bottom image",0,0,255);
    unsigned char bar[4];glReadPixels(32,2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,bar);
    require(bar[0]==0&&bar[1]==0&&bar[2]==0,"letterbox black bar");
    require(rg_target_resize(&fb,64,64)&&fb.bytes==32768&&fb.peak==49152,"transactional resize");
    clear();memset(&s,0,sizeof s);draw(&p,&s,0,0xff00ff00,0,.5f);pixel("offscreen draw",0,255,0);
    rg_target_close(&fb);require(fb.bytes==0&&fb.fbo==0,"framebuffer cleanup");
    glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,64,64);
    puts("NFS3 framebuffer PASS: budget, reuse, transactional resize, top-first frame locks, letterbox and draw.");
    glDeleteTextures(1,&tex);rg_gles_close(&p);
    require(glGetError()==GL_NO_ERROR,"cleanup");
    eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,ctx);eglDestroySurface(d,surf);eglTerminate(d);
    rg_queue_probe();
    rg_backend_probe();
    puts("NFS3 GLES3 pixel probe PASS: ARGB, fog, specular, alpha, texture, blending, depth and light pass.");
    return 0;
}
