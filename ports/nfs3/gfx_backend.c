// SPDX-License-Identifier: GPL-2.0-or-later
#include "gfx_backend.h"
#include "gles_draw.h"
#include "gles_texture.h"
#include "gles_target.h"
#include "render_queue.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <pthread.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef __ANDROID__
#include <android/native_window.h>
#endif
enum { C_VIEW,C_CLEAR,C_DRAW,C_PRESENT,C_TARGET,C_NEW,C_UPLOAD,C_FREE,C_READ,C_WRITE };
enum { TARGET_BUDGET=24*1024*1024, TEX_BUDGET=64*1024*1024 };
typedef struct {
    EGLDisplay d; EGLSurface surface; EGLContext context;
    int initialized,current;
    unsigned w,h;
#ifdef __ANDROID__
    ANativeWindow *window;
#endif
    RgGles draw; RgTextures tex; RgTarget display,mode;
    RgTarget *active;
    int x0,y0,x1,y1,dx,dy,dw,dh;
} Backend;
typedef struct {
    int i[6]; unsigned u[4]; float f[3]; GfxState state;
    const void *src; void *dst;
} Cmd;
static pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
static Backend g;
static RgQueue *queue;
static int healthy;
static unsigned configured_w=960,configured_h=540;
#ifdef __ANDROID__
static ANativeWindow *configured_window;
int rg_gfx_set_window(ANativeWindow *window){
    pthread_mutex_lock(&mutex);
    int ok=!queue;
    if(ok){
        if(window)ANativeWindow_acquire(window);
        if(configured_window)ANativeWindow_release(configured_window);
        configured_window=window;
    }
    pthread_mutex_unlock(&mutex);return ok;
}
#endif
static int clamp(int n,int max){return n<0?0:n>max?max:n;}
static void scissor(int x0,int y0,int x1,int y1){
    int w=(int)g.active->width,h=(int)g.active->height;
    x0=clamp(x0,w);x1=clamp(x1,w);y0=clamp(y0,h);y1=clamp(y1,h);
    if(x1<x0)x1=x0;
    if(y1<y0)y1=y0;
    glEnable(GL_SCISSOR_TEST);glScissor(x0,h-y1,x1-x0,y1-y0);
}
static void restore_view(void){scissor(g.x0,g.y0,g.x1,g.y1);}
static void reset_view(void){g.x0=g.y0=0;g.x1=(int)g.active->width;g.y1=(int)g.active->height;restore_view();}
static int init(void *ctx){
    Backend *a=ctx;
    a->d=eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if(a->d==EGL_NO_DISPLAY||!eglInitialize(a->d,NULL,NULL))return 0;
    a->initialized=1;
    if(!eglBindAPI(EGL_OPENGL_ES_API))return 0;
    EGLint surface_type=EGL_PBUFFER_BIT;
#ifdef __ANDROID__
    if(a->window)surface_type=EGL_WINDOW_BIT;
#endif
    EGLint attrs[]={EGL_SURFACE_TYPE,surface_type,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig cfg;EGLint count=0;
    if(!eglChooseConfig(a->d,attrs,&cfg,1,&count)||count<1)return 0;
    EGLint pa[]={EGL_WIDTH,(EGLint)a->w,EGL_HEIGHT,(EGLint)a->h,EGL_NONE},ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
#ifdef __ANDROID__
    if(a->window){
        EGLint format=0;
        if(!eglGetConfigAttrib(a->d,cfg,EGL_NATIVE_VISUAL_ID,&format)||
           ANativeWindow_setBuffersGeometry(a->window,0,0,format)!=0)return 0;
        a->surface=eglCreateWindowSurface(a->d,cfg,a->window,NULL);
    }else
#endif
    a->surface=eglCreatePbufferSurface(a->d,cfg,pa);
    a->context=eglCreateContext(a->d,cfg,EGL_NO_CONTEXT,ca);
    if(a->surface==EGL_NO_SURFACE||a->context==EGL_NO_CONTEXT||!eglMakeCurrent(a->d,a->surface,a->surface,a->context))return 0;
    a->current=1;
    rg_target_init(&a->display,TARGET_BUDGET);
    if(!rg_target_resize(&a->display,a->w,a->h))return 0;
    rg_target_init(&a->mode,TARGET_BUDGET-a->display.bytes);
    if(!rg_tex_init(&a->tex,TEX_BUDGET)||!rg_gles_init(&a->draw))return 0;
    a->active=&a->display;glDisable(GL_DITHER);reset_view();
    return glGetError()==GL_NO_ERROR;
}
static void cleanup(void *ctx){
    Backend *a=ctx;
    if(a->current){
        rg_gles_close(&a->draw);rg_tex_close(&a->tex);rg_target_close(&a->mode);rg_target_close(&a->display);
        eglMakeCurrent(a->d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
    }
    if(a->initialized){
        if(a->context!=EGL_NO_CONTEXT)eglDestroyContext(a->d,a->context);
        if(a->surface!=EGL_NO_SURFACE)eglDestroySurface(a->d,a->surface);
        eglTerminate(a->d);
    }
    eglReleaseThread();
}
static int execute(void *ctx,unsigned op,const void *payload,size_t bytes){
    Backend *a=ctx;
    if(bytes!=sizeof(Cmd))return 0;
    const Cmd *c=payload;RgTarget *t=a->active;
    switch(op){
    case C_VIEW:
        a->x0=c->i[0];a->y0=c->i[1];a->x1=c->i[2];a->y1=c->i[3];restore_view();break;
    case C_CLEAR:
        scissor(c->i[0],c->i[1],c->i[2],c->i[3]);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_TRUE);
        glClearColor(((c->u[0]>>16)&255)/255.f,((c->u[0]>>8)&255)/255.f,(c->u[0]&255)/255.f,1);
        glClearDepthf(1);
        glClear((c->i[4]?GL_COLOR_BUFFER_BIT:0)|(c->i[5]?GL_DEPTH_BUFFER_BIT:0));restore_view();break;
    case C_DRAW:{
        GLuint tex=c->state.tex?rg_tex_bind(&a->tex,c->state.tex,&c->state):0;
        if(c->state.tex&&!tex)return 0;
        return rg_gles_draw(&a->draw,&c->state,c->i[0],c->src,c->u[0],tex,t->width,t->height);
    }
    case C_TARGET:{
        unsigned w=c->u[0],h=c->u[1];
        if(!w){a->active=&a->display;}
        else{
            float sc=c->f[0],x=c->f[1],y=c->f[2];
            double dw=(double)w*sc,dh=(double)h*sc;
            if(!isfinite(sc)||!isfinite(x)||!isfinite(y)||sc<=0||dw<1||dh<1||dw>8192||dh>8192||x< -8192||x>8192||y< -8192||y>8192)return 0;
            if(!rg_target_resize(&a->mode,w,h))return 0;
            a->dx=(int)floorf(x+.5f);a->dy=(int)floorf(y+.5f);
            a->dw=(int)floor(dw+.5);a->dh=(int)floor(dh+.5);
            a->active=&a->mode;
        }
        if(!rg_target_bind(a->active))return 0;
        reset_view();break;
    }
    case C_PRESENT:{
        EGLint sw=0,sh=0;
        if(!eglQuerySurface(a->d,a->surface,EGL_WIDTH,&sw)||!eglQuerySurface(a->d,a->surface,EGL_HEIGHT,&sh)||sw<=0||sh<=0)return 0;
        if(t==&a->display){if(!rg_target_present(t,(unsigned)sw,(unsigned)sh,1))return 0;}
        else{
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);glDisable(GL_SCISSOR_TEST);
            glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
            glBindFramebuffer(GL_READ_FRAMEBUFFER,t->fbo);
            /* Map logical mode placement into the physical letterboxed output. */
            double scale=fmin((double)sw/a->w,(double)sh/a->h);
            double ox=(sw-a->w*scale)*.5,oy=(sh-a->h*scale)*.5;
            int left=(int)lround(ox+a->dx*scale),right=(int)lround(ox+(a->dx+a->dw)*scale);
            int bottom=(int)lround(oy+((int)a->h-a->dy-a->dh)*scale),top=(int)lround(oy+((int)a->h-a->dy)*scale);
            glBlitFramebuffer(0,0,(GLint)t->width,(GLint)t->height,left,bottom,right,top,GL_COLOR_BUFFER_BIT,GL_LINEAR);
            if(glGetError()!=GL_NO_ERROR||!rg_target_bind(t))return 0;
            restore_view();
        }
#ifdef __ANDROID__
        if(a->window&&!eglSwapInterval(a->d,c->i[0]?1:0))return 0;
#endif
        if(!eglSwapBuffers(a->d,a->surface)){fprintf(stderr,"NFS3 EGL swap failed: 0x%x\n",eglGetError());return 0;}
        return 1;
    }
    case C_NEW:
        *(int*)c->dst=rg_tex_new(&a->tex,c->u[0],c->u[1],c->u[2]);
        return *(int*)c->dst>0;
    case C_UPLOAD:
        if(c->u[1]>2048||c->u[2]>2048)return 0;
        return rg_tex_upload(&a->tex,c->i[0],c->u[0],c->u[1],c->u[2],c->src,(size_t)c->u[1]*c->u[2]);
    case C_FREE:return rg_tex_free(&a->tex,c->i[0]);
    case C_READ:return rg_target_read(t,c->dst,(size_t)t->width*t->height);
    case C_WRITE:{
        unsigned y0=c->u[0],y1=c->u[1];
        if(y1>t->height)y1=t->height;
        if(y0>=y1)return 1;
        return rg_target_write_rows(t,c->src,(size_t)t->width*(y1-y0),y0,y1);
    }
    default:return 0;
    }
    return glGetError()==GL_NO_ERROR;
}
/* The descriptor is copied by the queue; referenced data remains borrowed until
 * completion. The mutex serializes submit+wait and lifecycle. No asynchronous
 * pointer ownership, large payload copy or silent command dropping. */
static int call(unsigned op,Cmd c){
    pthread_mutex_lock(&mutex);
    uint64_t ticket=0;
    int ok=healthy&&queue&&rg_queue_submit(queue,op,&c,sizeof c,&ticket)&&rg_queue_wait(queue,ticket);
    if(!ok&&healthy){fprintf(stderr,"NFS3 gfx operation %u failed\n",op);healthy=0;}
    pthread_mutex_unlock(&mutex);return ok;
}
int rg_gfx_configure(unsigned w,unsigned h){
    pthread_mutex_lock(&mutex);
    int ok=!queue&&w&&h&&w<=2048&&h<=2048&&(size_t)w*h*8<=TARGET_BUDGET;
    if(ok){configured_w=w;configured_h=h;}
    pthread_mutex_unlock(&mutex);return ok;
}
int rg_gfx_ok(void){pthread_mutex_lock(&mutex);int ok=healthy;pthread_mutex_unlock(&mutex);return ok;}
void gfx_open(uint32_t *width,uint32_t *height){
    pthread_mutex_lock(&mutex);
    if(!queue){
        memset(&g,0,sizeof g);g.d=EGL_NO_DISPLAY;g.context=EGL_NO_CONTEXT;g.surface=EGL_NO_SURFACE;
        g.w=configured_w;g.h=configured_h;
#ifdef __ANDROID__
        g.window=configured_window;
#endif
        RgQueueOps ops={init,execute,cleanup};
        queue=rg_queue_open(8*sizeof(Cmd),ops,&g);healthy=queue!=NULL;
        if(!healthy)fprintf(stderr,"NFS3 EGL backend initialization failed\n");
    }
    if(width)*width=healthy?g.w:0;
    if(height)*height=healthy?g.h:0;
    pthread_mutex_unlock(&mutex);
}
void gfx_close(void){
    pthread_mutex_lock(&mutex);
    if(queue){rg_queue_close(queue);queue=NULL;}
    healthy=0;
#ifdef __ANDROID__
    if(configured_window){ANativeWindow_release(configured_window);configured_window=NULL;}
#endif
    pthread_mutex_unlock(&mutex);
}
/* PS3-only timed park contract is unsupported; never report a false success. */
int gfx_stop(uint32_t ms){(void)ms;return 0;}
void gfx_target(uint32_t w,uint32_t h,float sc,float ox,float oy){call(C_TARGET,(Cmd){.u={w,h},.f={sc,ox,oy}});}
void gfx_viewport(int x0,int y0,int x1,int y1){call(C_VIEW,(Cmd){.i={x0,y0,x1,y1}});}
void gfx_clear(int x0,int y0,int x1,int y1,uint32_t color,int cc,int cd){call(C_CLEAR,(Cmd){.i={x0,y0,x1,y1,cc,cd},.u={color}});}
void gfx_draw(const GfxState *s,int prim,const GfxVertex *v,uint32_t n){
    if(!s||!v||!n)return;
    call(C_DRAW,(Cmd){.i={prim},.u={n},.state=*s,.src=v});
}
void gfx_present(int vsync){call(C_PRESENT,(Cmd){.i={vsync}});}
GfxVertex *gfx_vertex_space(uint32_t n){(void)n;return NULL;}
void gfx_vertex_touch(GfxVertex *v,uint32_t n){(void)v;(void)n;}
int gfx_tex_new(uint32_t w,uint32_t h,uint32_t levels){
    int id=0;return call(C_NEW,(Cmd){.u={w,h,levels},.dst=&id})?id:0;
}
void gfx_tex_upload(int id,uint32_t level,uint32_t w,uint32_t h,const uint32_t *argb){call(C_UPLOAD,(Cmd){.i={id},.u={level,w,h},.src=argb});}
void gfx_tex_free(int id){call(C_FREE,(Cmd){.i={id}});}
void gfx_read(uint32_t *argb){call(C_READ,(Cmd){.dst=argb});}
void gfx_write_rows(const uint32_t *argb,uint32_t y0,uint32_t y1){call(C_WRITE,(Cmd){.u={y0,y1},.src=argb});}
void gfx_write(const uint32_t *argb){gfx_write_rows(argb,0,UINT32_MAX);}
