// SPDX-License-Identifier: GPL-2.0-or-later
#include <jni.h>
#include <android/native_window_jni.h>
#include "gfx_backend.h"
#include "input_android.h"
#include "audio_android.h"
#include "audio.h"
#include <time.h>
#include <math.h>
#include <stdint.h>
static uint32_t width,height;
static int texture;
JNIEXPORT jboolean JNICALL Java_org_regenesis_nfs3probe_RenderActivity_nativeStart(JNIEnv *env,jclass cls,jobject surface,jint w,jint h){
    (void)cls;
    ANativeWindow *win=ANativeWindow_fromSurface(env,surface);
    if(!win)return JNI_FALSE;
    int ok=rg_gfx_configure((unsigned)w,(unsigned)h)&&rg_gfx_set_window(win);
    ANativeWindow_release(win);
    if(!ok)return JNI_FALSE;
    gfx_open(&width,&height);
    if(!rg_gfx_ok()||!width||!height){gfx_close();return JNI_FALSE;}
    const uint32_t pixels[4]={0xff267dc0,0xffe6f1ff,0xff12314d,0xff32c9a0};
    texture=gfx_tex_new(2,2,1);
    if(texture)gfx_tex_upload(texture,0,2,2,pixels);
    if(!texture||!rg_gfx_ok()){gfx_close();texture=0;return JNI_FALSE;}
    return JNI_TRUE;
}
JNIEXPORT jboolean JNICALL Java_org_regenesis_nfs3probe_RenderActivity_nativeFrame(JNIEnv *env,jclass cls,jfloat seconds){
    (void)env;(void)cls;
    if(!texture||!rg_gfx_ok()||!isfinite(seconds))return JNI_FALSE;
    gfx_target(0,0,0,0,0);
    gfx_viewport(0,0,(int)width,(int)height);
    gfx_clear(0,0,(int)width,(int)height,0xff101a29,1,1);
    float w=(float)width,h=(float)height, cx=w*.5f+sinf(seconds)*w*.18f,cy=h*.5f;
    float s=h*.32f;
    GfxVertex v[6]={{cx-s,cy-s,.5f,1,0xffffffff,0xff000000,0,0},{cx+s,cy-s,.5f,1,0xffffffff,0xff000000,1,0},{cx+s,cy+s,.5f,1,0xffffffff,0xff000000,1,1},{cx-s,cy-s,.5f,1,0xffffffff,0xff000000,0,0},{cx+s,cy+s,.5f,1,0xffffffff,0xff000000,1,1},{cx-s,cy+s,.5f,1,0xffffffff,0xff000000,0,1}};
    GfxState st={0};st.tex=texture;st.texop=GFX_TEX_DECAL;st.linear=1;
    gfx_draw(&st,GFX_TRIS,v,6);
    gfx_present(1);
    return rg_gfx_ok()?JNI_TRUE:JNI_FALSE;
}
JNIEXPORT void JNICALL Java_org_regenesis_nfs3probe_RenderActivity_nativeStop(JNIEnv *env,jclass cls){
    (void)env;(void)cls;
    gfx_close();texture=0;width=height=0;
}
JNIEXPORT void JNICALL Java_org_regenesis_nfs3probe_RenderActivity_nativeSetKey(JNIEnv *env,jclass cls,jint dik,jboolean down){
    (void)env;(void)cls;rg_input_set_key((uint32_t)dik,down?1:0);
}
JNIEXPORT void JNICALL Java_org_regenesis_nfs3probe_RenderActivity_nativeSetPad(JNIEnv *env,jclass cls,jint slot,jboolean connected,jint lx,jint ly,jint rx,jint ry,jint l2,jint r2,jint buttons){
    (void)env;(void)cls;
    if(slot>=0)rg_input_set_pad((uint32_t)slot,connected?1:0,lx,ly,rx,ry,l2,r2,(uint32_t)buttons);
}
JNIEXPORT void JNICALL Java_org_regenesis_nfs3probe_RenderActivity_nativeSetTouchPad(JNIEnv *env,jclass cls,jboolean connected,jint lx,jint ly,jint l2,jint r2,jint buttons){
    (void)env;(void)cls;rg_input_set_touch_pad(0,connected?1:0,lx,ly,0,0,l2,r2,(uint32_t)buttons);
}
JNIEXPORT void JNICALL Java_org_regenesis_nfs3probe_RenderActivity_nativeClearInput(JNIEnv *env,jclass cls){
    (void)env;(void)cls;rg_input_clear();
}


/* App-level AAudio smoke test only. This does not yet route the game's mixer. */
JNIEXPORT jboolean JNICALL Java_org_regenesis_nfs3probe_RenderActivity_nativeAudioTest(JNIEnv *env,jclass cls){
    (void)env;(void)cls;
    const uint32_t rate=44100,chunk=441;
    int16_t pcm[882];
    int ok=audio_open(rate);
    if(!ok)return JNI_FALSE;
    for(uint32_t block=0;block<40&&ok;block++){
        for(uint32_t i=0;i<chunk;i++){
            double t=(double)(block*chunk+i)/(double)rate;
            int16_t sample=(int16_t)(1500.0*sin(6.283185307179586*440.0*t));
            pcm[2*i]=sample;pcm[2*i+1]=sample;
        }
        audio_push(pcm,chunk);
        ok=rg_audio_ok();
        struct timespec delay={0,10000000L};
        nanosleep(&delay,NULL);
    }
    for(uint32_t i=0;i<200&&ok&&audio_queued()!=0;i++){
        struct timespec delay={0,10000000L};
        nanosleep(&delay,NULL);
        ok=rg_audio_ok();
    }
    if(audio_queued()!=0)ok=0;
    audio_close();
    return ok?JNI_TRUE:JNI_FALSE;
}
JNIEXPORT void JNICALL Java_org_regenesis_nfs3probe_RenderActivity_nativeAudioStop(JNIEnv *env,jclass cls){
    (void)env;(void)cls;audio_close();
}
