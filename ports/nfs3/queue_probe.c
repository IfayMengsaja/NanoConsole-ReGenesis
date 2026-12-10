// SPDX-License-Identifier: GPL-2.0-or-later
#include "render_queue.h"
#include "gles_draw.h"
#include "gles_target.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct {
    EGLDisplay d; EGLContext c; EGLSurface s;
    RgGles pipeline; RgTarget target;
    pthread_t owner; unsigned expected; int initialized, current, cleaned;
} Context;
typedef struct { uint32_t color; unsigned sequence; } Command;
static void require(int ok,const char *msg){if(!ok){fprintf(stderr,"Queue probe FAIL: %s\n",msg);exit(1);}}
static int init(void *arg){
    Context *a=arg;
    a->owner=pthread_self();
    a->d=eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if(a->d==EGL_NO_DISPLAY||!eglInitialize(a->d,NULL,NULL))return 0;
    a->initialized=1;
    if(!eglBindAPI(EGL_OPENGL_ES_API))return 0;
    EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig cfg;EGLint count=0;
    if(!eglChooseConfig(a->d,attrs,&cfg,1,&count)||count<1)return 0;
    EGLint pa[]={EGL_WIDTH,32,EGL_HEIGHT,32,EGL_NONE},ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    a->s=eglCreatePbufferSurface(a->d,cfg,pa);
    a->c=eglCreateContext(a->d,cfg,EGL_NO_CONTEXT,ca);
    if(a->s==EGL_NO_SURFACE||a->c==EGL_NO_CONTEXT||!eglMakeCurrent(a->d,a->s,a->s,a->c))return 0;
    a->current=1;
    rg_target_init(&a->target,32*32*8);
    if(!rg_target_resize(&a->target,32,32)||!rg_gles_init(&a->pipeline))return 0;
    glDisable(GL_DITHER);
    return 1;
}
static int execute(void *arg,unsigned op,const void *payload,size_t bytes){
    Context *a=arg;
    if(!pthread_equal(a->owner,pthread_self())||eglGetCurrentContext()!=a->c||bytes!=sizeof(Command)||op!=1)return 0;
    const Command *cmd=payload;
    if(cmd->sequence!=a->expected++)return 0;
    GfxState st={0};
    GfxVertex v[3]={{0,0,.5f,1,cmd->color,0xff000000,0,0},{64,0,.5f,1,cmd->color,0xff000000,0,0},{0,64,.5f,1,cmd->color,0xff000000,0,0}};
    if(!rg_gles_draw(&a->pipeline,&st,GFX_TRIS,v,3,0,32,32))return 0;
    unsigned char p[4];glReadPixels(16,16,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
    return glGetError()==GL_NO_ERROR&&p[0]==((cmd->color>>16)&255)&&p[1]==((cmd->color>>8)&255)&&p[2]==(cmd->color&255)&&p[3]==255;
}
static void cleanup(void *arg){
    Context *a=arg;
    if(a->current){rg_gles_close(&a->pipeline);rg_target_close(&a->target);eglMakeCurrent(a->d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);}
    if(a->initialized){
        if(a->c!=EGL_NO_CONTEXT)eglDestroyContext(a->d,a->c);
        if(a->s!=EGL_NO_SURFACE)eglDestroySurface(a->d,a->s);
        eglTerminate(a->d);
    }
    eglReleaseThread();a->cleaned=pthread_equal(a->owner,pthread_self());
}
void rg_queue_probe(void){
    Context a={.d=EGL_NO_DISPLAY,.c=EGL_NO_CONTEXT,.s=EGL_NO_SURFACE};
    RgQueueOps ops={init,execute,cleanup};
    const size_t budget=4*sizeof(Command);
    RgQueue *q=rg_queue_open(budget,ops,&a);require(q!=NULL,"worker EGL initialization");
    uint64_t ticket=0;Command cmd={0};
    require(!rg_queue_submit(q,1,&cmd,budget+1,&ticket),"oversize rejection");
    for(unsigned i=0;i<128;i++){
        cmd=(Command){0xff000000u|((i*71u)&0xffffffu),i};
        require(rg_queue_submit(q,1,&cmd,sizeof cmd,&ticket)&&ticket==i+1,"FIFO submit");
        memset(&cmd,0,sizeof cmd); /* caller may immediately reuse its source memory */
    }
    require(rg_queue_wait(q,ticket),"worker fence");
    require(rg_queue_peak(q)<=budget&&rg_queue_peak(q)>=sizeof cmd,"bounded payload including in-flight");
    require(!rg_queue_wait(q,ticket+1),"invalid fence");
    rg_queue_stop(q);require(!rg_queue_submit(q,1,&cmd,sizeof cmd,&ticket),"stopped queue");
    require(rg_queue_close(q)&&a.cleaned&&a.expected==128,"drain and worker cleanup");
    memset(&a,0,sizeof a);a.d=EGL_NO_DISPLAY;a.c=EGL_NO_CONTEXT;a.s=EGL_NO_SURFACE;
    q=rg_queue_open(budget,ops,&a);require(q!=NULL,"failure case init");
    require(rg_queue_submit(q,99,&cmd,sizeof cmd,&ticket),"submit invalid command");
    require(!rg_queue_wait(q,ticket)&&!rg_queue_close(q)&&a.cleaned,"sticky failure and cleanup");
    puts("NFS3 render queue PASS: 128 ordered GPU commands, owned payload, bounded bytes, fences, shutdown and worker failure.");
}
