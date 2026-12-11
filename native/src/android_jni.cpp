// SPDX-License-Identifier: GPL-2.0-or-later
#include <jni.h>
#include <android/bitmap.h>
#include "frame_copy.hpp"
#include "quality_gate.hpp"
#include <memory>
#include <string>
#include "session.hpp"
#include "gow_profile.hpp"
extern "C" uint32_t rg_cache_budget_mib(uint64_t,uint32_t);
namespace {
thread_local std::unique_ptr<Session> session;
thread_local rg::FrameWindow frame_window;
thread_local rg::QualityGate quality_gate;
std::string from_java(JNIEnv* e,jstring v){if(!v)return {};const char* p=e->GetStringUTFChars(v,nullptr);if(!p)return {};std::string result(p);e->ReleaseStringUTFChars(v,p);return result;}
}
#define JNI(name) Java_org_regenesis_console_NativeBridge_##name
extern "C" {
JNIEXPORT jstring JNICALL JNI(open)(JNIEnv* e,jclass,jstring core,jstring rom,jstring saves){
    try{ session=std::make_unique<Session>();if(session->open(from_java(e,core),from_java(e,rom),from_java(e,saves)))return nullptr;auto error=session->error;session.reset();return e->NewStringUTF(error.c_str()); }
    catch(...){session.reset();return e->NewStringUTF("Native initialization failed");}
}
JNIEXPORT jstring JNICALL JNI(openDoom)(JNIEnv* e,jclass,jstring core,jstring rom,jstring saves,jboolean mapped){
    try{
        session=std::make_unique<Session>();
        auto profile=mapped?Session::Profile::DoomMapped:Session::Profile::DoomBaseline;
        if(session->open(from_java(e,core),from_java(e,rom),from_java(e,saves),profile))return nullptr;
        auto error=session->error;session.reset();return e->NewStringUTF(error.c_str());
    }catch(...){session.reset();return e->NewStringUTF("DOOM native initialization failed");}
}
JNIEXPORT jboolean JNICALL JNI(frame)(JNIEnv*,jclass,jint buttons){try{return session&&session->frame(static_cast<uint32_t>(buttons));}catch(...){return false;}}
JNIEXPORT jint JNICALL JNI(width)(JNIEnv*,jclass){return session?session->width:0;}
JNIEXPORT jint JNICALL JNI(height)(JNIEnv*,jclass){return session?session->height:0;}
JNIEXPORT jdouble JNICALL JNI(fps)(JNIEnv*,jclass){return session?session->fps:60.;}
JNIEXPORT jint JNICALL JNI(rate)(JNIEnv*,jclass){return session?static_cast<jint>(session->sample_rate):44100;}
JNIEXPORT jint JNICALL JNI(video)(JNIEnv* e,jclass,jintArray dst){if(!session||!dst)return 0;auto n=session->pixels.size();if(n>static_cast<size_t>(e->GetArrayLength(dst)))return -1;if(n)e->SetIntArrayRegion(dst,0,n,reinterpret_cast<const jint*>(session->pixels.data()));return static_cast<jint>(n);}
JNIEXPORT jboolean JNICALL JNI(videoBitmap)(JNIEnv* e,jclass,jobject bitmap){
    if(!session||!bitmap)return false;
    AndroidBitmapInfo info{};
    if(AndroidBitmap_getInfo(e,bitmap,&info)!=ANDROID_BITMAP_RESULT_SUCCESS||info.format!=ANDROID_BITMAP_FORMAT_RGBA_8888||info.width!=session->width||info.height!=session->height)return false;
    void* pixels=nullptr;
    if(AndroidBitmap_lockPixels(e,bitmap,&pixels)!=ANDROID_BITMAP_RESULT_SUCCESS)return false;
    bool ok=rg::copy_rgba(session->pixels.data(),session->pixels.size(),info.width,info.height,pixels,info.stride);
    return AndroidBitmap_unlockPixels(e,bitmap)==ANDROID_BITMAP_RESULT_SUCCESS&&ok;
}
JNIEXPORT void JNICALL JNI(telemetryReset)(JNIEnv*,jclass){frame_window.clear();quality_gate.reset();}
JNIEXPORT void JNICALL JNI(telemetryFrame)(JNIEnv*,jclass,jlong us,jint fps){if(us>0&&us<=UINT32_MAX)frame_window.add(static_cast<uint32_t>(us),fps);}
JNIEXPORT jlongArray JNICALL JNI(telemetryWindow)(JNIEnv* e,jclass,jint total,jint avail,jint pss,jint thermal,jint fps,jboolean low){
    auto f=frame_window.stats();frame_window.clear();
    auto advice=quality_gate.update({static_cast<uint32_t>(total),static_cast<uint32_t>(avail),static_cast<uint32_t>(pss),static_cast<uint32_t>(thermal),static_cast<uint32_t>(fps),bool(low),f});
    jlong vals[]={f.samples,f.p50_us,f.p95_us,f.p99_us,f.missed,static_cast<jlong>(advice)};
    auto arr=e->NewLongArray(6);if(arr)e->SetLongArrayRegion(arr,0,6,vals);return arr;
}
JNIEXPORT jint JNICALL JNI(audio)(JNIEnv* e,jclass,jshortArray dst){if(!session||!dst)return 0;auto n=session->audio.size();if(n>static_cast<size_t>(e->GetArrayLength(dst)))return -1;if(n)e->SetShortArrayRegion(dst,0,n,session->audio.data());return static_cast<jint>(n);}
JNIEXPORT jboolean JNICALL JNI(save)(JNIEnv*,jclass){try{return session&&session->save();}catch(...){return false;}}
JNIEXPORT void JNICALL JNI(close)(JNIEnv*,jclass){session.reset();}
JNIEXPORT jbyteArray JNICALL JNI(gowProfile)(JNIEnv* e,jclass,jbyteArray src,jint preset){
    if(!src || preset<0 || preset>2)return nullptr;
    const jsize n=e->GetArrayLength(src);if(n>1024*1024)return nullptr;
    try{
        std::string input(static_cast<size_t>(n),'\0');
        if(n)e->GetByteArrayRegion(src,0,n,reinterpret_cast<jbyte*>(input.data()));
        if(e->ExceptionCheck())return nullptr;
        const auto output=rg::gow_profile(input,static_cast<rg::GowPreset>(preset));
        auto dst=e->NewByteArray(static_cast<jsize>(output.size()));
        if(dst)e->SetByteArrayRegion(dst,0,static_cast<jsize>(output.size()),reinterpret_cast<const jbyte*>(output.data()));
        return dst;
    }catch(...){return nullptr;}
}
JNIEXPORT jint JNICALL JNI(cacheBudget)(JNIEnv*,jclass,jlong mib,jboolean low){return rg_cache_budget_mib(mib<0?0:static_cast<uint64_t>(mib),low?1:0);}
}
