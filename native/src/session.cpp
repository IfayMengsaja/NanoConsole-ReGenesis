// SPDX-License-Identifier: GPL-2.0-or-later
#include "session.hpp"
#include <dlfcn.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <cstdio>
#include <cstdarg>
#include <filesystem>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdlib>
thread_local Session* Session::current=nullptr;
std::mutex Session::process_core;
namespace {
void core_log(retro_log_level level,const char* format,...){
    if(!format || level<RETRO_LOG_INFO || level>RETRO_LOG_ERROR)return;
    char message[2048];
    va_list args;va_start(args,format);
    std::vsnprintf(message,sizeof message,format,args);va_end(args);
#ifdef __ANDROID__
    // Avoid synchronous per-frame log I/O on low-end devices.
    if(level<RETRO_LOG_WARN)return;
#endif
    std::fprintf(stderr,"[libretro:%d] %s",static_cast<int>(level),message);
    std::fflush(stderr);
}
constexpr size_t max_rom=64*1024*1024, max_save=16*1024*1024, max_samples=16384; constexpr unsigned max_side=2048; }
#define LOAD(var,symbol) do { var=reinterpret_cast<decltype(var)>(dlsym(handle,symbol)); if(!var){error=std::string("Missing symbol: ")+symbol;close();return false;} } while(0)
bool Session::open(const std::string& library,const std::string& rom,const std::string& dir,Profile requested){
    close(); error.clear();profile=requested;
    if(current){error="One session per emulation thread";return false;}
    core_lock=std::unique_lock<std::mutex>(process_core,std::try_to_lock);
    if(!core_lock.owns_lock()){error="Another core is active in this process";return false;}
    handle=dlopen(library.c_str(),RTLD_NOW|RTLD_LOCAL);
    if(!handle){const char* e=dlerror();error=e?e:"Cannot load core";close();return false;}
    current=this;rom_path=rom;system_dir=dir;save_path=dir+"/battery.srm";
    unsigned(*api)()=nullptr;void(*init)()=nullptr;
    void(*info)(retro_system_info*)=nullptr;void(*av)(retro_system_av_info*)=nullptr;
    bool(*load)(const retro_game_info*)=nullptr;
    void(*env)(retro_environment_t)=nullptr;void(*vid)(retro_video_refresh_t)=nullptr;
    void(*aud)(retro_audio_sample_t)=nullptr;void(*bat)(retro_audio_sample_batch_t)=nullptr;
    void(*pol)(retro_input_poll_t)=nullptr;void(*inp)(retro_input_state_t)=nullptr;
    LOAD(api,"retro_api_version");LOAD(init,"retro_init");LOAD(deinit,"retro_deinit");
    LOAD(info,"retro_get_system_info");LOAD(av,"retro_get_system_av_info");LOAD(load,"retro_load_game");
    LOAD(unload,"retro_unload_game");LOAD(run,"retro_run");LOAD(env,"retro_set_environment");
    LOAD(vid,"retro_set_video_refresh");LOAD(aud,"retro_set_audio_sample");LOAD(bat,"retro_set_audio_sample_batch");
    LOAD(pol,"retro_set_input_poll");LOAD(inp,"retro_set_input_state");LOAD(mem_data,"retro_get_memory_data");LOAD(mem_size,"retro_get_memory_size");
    if(api()!=1){error="Unsupported libretro API";close();return false;}
    const bool doom=profile!=Profile::Default;
    if(doom)std::fprintf(stderr,"[rg] set_environment\n");
    env(environment);vid(video);aud(sample);bat(batch);pol(poll);inp(input);
    if(doom)std::fprintf(stderr,"[rg] retro_init\n");
    init();initialized=true;
    if(doom){
        auto controller=reinterpret_cast<void(*)(unsigned,unsigned)>(dlsym(handle,"retro_set_controller_port_device"));
        if(!controller){error="Doom core missing controller API";close();return false;}
        controller(0,1); // RETRO_DEVICE_JOYPAD, PrBoom classic
    }
    retro_system_info si{};info(&si);mgba_save_compat=si.library_name && std::strcmp(si.library_name,"mGBA")==0;retro_game_info gi{rom_path.c_str(),nullptr,0,nullptr};
    if(!si.need_fullpath){
        // Caller supplies an immutable, private local ROM for the session lifetime.
        const int fd=::open(rom.c_str(),O_RDONLY|O_CLOEXEC|O_NONBLOCK);
        struct stat st{};
        if(fd<0||fstat(fd,&st)!=0||!S_ISREG(st.st_mode)||st.st_size<=0||static_cast<uint64_t>(st.st_size)>max_rom){if(fd>=0)::close(fd);error="Core requires regular ROM; max 64 MiB";close();return false;}
        content_size=static_cast<size_t>(st.st_size);
        void* mapped=mmap(nullptr,content_size,PROT_READ,MAP_PRIVATE,fd,0);
        ::close(fd);
        if(mapped==MAP_FAILED){content_size=0;error="ROM mapping failed";close();return false;}
        content_map=mapped;gi.data=content_map;gi.size=content_size;
    } else {std::ifstream file(rom,std::ios::binary);if(!file){error="ROM not readable";close();return false;}}
    if(doom)std::fprintf(stderr,"[rg] retro_load_game\n");
    if(!load(&gi)){error="Core rejected content";close();return false;}loaded=true;
    if(doom)std::fprintf(stderr,"[rg] retro_get_system_av_info\n");
    retro_system_av_info ai{};av(&ai);
    if(!std::isfinite(ai.timing.fps)||ai.timing.fps<10||ai.timing.fps>240||!std::isfinite(ai.timing.sample_rate)||ai.timing.sample_rate<8000||ai.timing.sample_rate>192000){error="Unsupported core timing";close();return false;}
    fps=ai.timing.fps;sample_rate=ai.timing.sample_rate;
    if(doom)std::fprintf(stderr,"[rg] restore\n");
    if(!restore()){error="Existing save is unreadable or incompatible; preserved";close();return false;}
    ready=true;return true;
}
#undef LOAD
void Session::close(){
    if(loaded){if(ready){try{save();}catch(...){}}unload();}loaded=false;ready=false;mgba_save_compat=false;
    if(initialized)deinit();initialized=false;
    if(handle)dlclose(handle);handle=nullptr;
    if(current==this)current=nullptr;
    width=height=0;format=buttons=0;variables.clear();if(content_map)munmap(content_map,content_size);content_map=nullptr;content_size=0;std::vector<uint32_t>().swap(pixels);std::vector<int16_t>().swap(audio);
    if(core_lock.owns_lock())core_lock.unlock();
}
bool Session::frame(uint32_t mask){if(!ready||current!=this)return false;buttons=mask;audio.clear();run();return true;}
bool Session::save(){
    if(!ready||current!=this)return false;
    const size_t n=mem_size(0);const void* data=mem_data(0);
    if(!n)return true;if(!data||n>max_save)return false;
    // Avoid rewriting unchanged saves; read in small fixed chunks.
    {std::ifstream old(save_path,std::ios::binary|std::ios::ate);
     // A core can shrink its reported save size after the first frame. Never
     // replace a larger mGBA save if that would discard non-erased bytes.
     if(mgba_save_compat&&old&&old.tellg()>static_cast<std::streamoff>(n)){
        const auto old_size=old.tellg();
        if(old_size!=131072)return false;
        old.seekg(static_cast<std::streamoff>(n));
        char tail[4096];auto remaining=static_cast<size_t>(old_size)-n;
        while(remaining){auto count=std::min(sizeof tail,remaining);if(!old.read(tail,count))return false;
            for(size_t i=0;i<count;i++)if(static_cast<unsigned char>(tail[i])!=0xff)return false;
            remaining-=count;
        }
        old.clear();old.seekg(0,std::ios::end);
     }
     if(old&&old.tellg()==static_cast<std::streamoff>(n)){
        old.seekg(0);char buf[4096];size_t offset=0;
        while(offset<n){const auto count=std::min(sizeof buf,n-offset);if(!old.read(buf,count)||std::memcmp(buf,static_cast<const char*>(data)+offset,count))break;offset+=count;}
        if(offset==n)return true;
     }}
    std::string tmp=save_path+".tmp.XXXXXX";
    int fd=mkstemp(tmp.data());if(fd<0)return false;
    bool ok=true;size_t offset=0;
    while(offset<n){const auto wrote=::write(fd,static_cast<const char*>(data)+offset,n-offset);if(wrote<0&&errno==EINTR)continue;if(wrote<=0){ok=false;break;}offset+=static_cast<size_t>(wrote);}
    if(ok&&fsync(fd)!=0)ok=false;
    if(::close(fd)!=0)ok=false;
    if(!ok||std::rename(tmp.c_str(),save_path.c_str())!=0){std::remove(tmp.c_str());return false;}
    int dirfd=::open(system_dir.c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    if(dirfd<0)return false;
    ok=fsync(dirfd)==0;::close(dirfd);return ok;
}
bool Session::restore(){
    struct stat st{};
    if(stat(save_path.c_str(),&st)!=0)return errno==ENOENT;
    const size_t n=mem_size(0);void* data=mem_data(0);
    if(!S_ISREG(st.st_mode)||!data||!n||n>max_save||st.st_size<=0||static_cast<uint64_t>(st.st_size)>max_save)return false;
    const auto old=static_cast<size_t>(st.st_size);
    std::ifstream f(save_path,std::ios::binary);
    if(old==n)return bool(f.read(static_cast<char*>(data),n));
    // mGBA GBA save autodetection initially exposes 128 KiB, then may shrink.
    // Accept only standard cartridge sizes with one side exactly 128 KiB.
    // A smaller destination is safe only when discarded bytes are erased (0xff).
    const auto standard=[](size_t z){return z==512||z==8192||z==32768||z==65536||z==131072;};
    if(!mgba_save_compat||!standard(old)||!standard(n)||(old!=131072&&n!=131072))return false;
    const auto common=std::min(old,n);
    if(old>n){
        f.seekg(static_cast<std::streamoff>(n));
        char buf[4096];size_t remaining=old-n;
        while(remaining){auto amount=std::min(remaining,sizeof buf);if(!f.read(buf,amount))return false;
            for(size_t i=0;i<amount;++i)if(static_cast<unsigned char>(buf[i])!=0xff)return false;
            remaining-=amount;
        }
        f.clear();f.seekg(0);
    }
    if(!f.read(static_cast<char*>(data),common))return false;
    if(n>old)std::memset(static_cast<unsigned char*>(data)+old,0xff,n-old);
    return true;
}
std::string Session::option(const std::string& key) const{
    const auto it=variables.find(key);return it==variables.end()?std::string{}:it->second;
}
bool Session::environment(unsigned cmd,void* data){
    auto* s=current;if(!s)return false;
    if(cmd==51 || cmd==(51u|0x10000u))return true; // GET_INPUT_BITMASKS may have null data
    if(!data)return false;
    switch(cmd){
    case 3:*static_cast<bool*>(data)=true;return true; // GET_CAN_DUPE
    case 9: *static_cast<const char**>(data)=s->system_dir.c_str();return true;
    case 10:{auto f=*static_cast<const unsigned*>(data);if(f>2)return false;s->format=f;return true;}
    case 15:{auto* v=static_cast<retro_variable*>(data);auto it=s->variables.find(v->key?v->key:"");v->value=it==s->variables.end()?nullptr:it->second.c_str();return v->value!=nullptr;}
    case 16:{
        auto* v=static_cast<const retro_variable*>(data);
        for(unsigned i=0;i<1024&&v[i].key&&v[i].value;i++){
            std::string choices=v[i].value;
            auto p=choices.find(';');if(p==std::string::npos)continue;
            choices.erase(0,p+1);auto first=choices.find_first_not_of(' ');
            if(first==std::string::npos)continue;choices.erase(0,first);
            std::string selected=choices.substr(0,choices.find('|'));
            const std::string key=v[i].key;const char* wanted=nullptr;
            if(s->profile!=Profile::Default){
                if(key=="prboom-resolution")wanted="320x200";
                else if(key=="prboom-render_threads")wanted="OFF";
                else if(key=="prboom-color_format")wanted="16bits";
                else if(key=="prboom-mmap_wads")wanted=s->profile==Profile::DoomMapped?"enabled":"disabled";
            }
            if(wanted){
                size_t pos=0;
                while(pos<=choices.size()){
                    const auto end=choices.find('|',pos);
                    if(choices.substr(pos,end==std::string::npos?end:end-pos)==wanted){selected=wanted;break;}
                    if(end==std::string::npos)break;pos=end+1;
                }
            }
            s->variables[key]=selected;
        }
        return true;
    }
    case 17:*static_cast<bool*>(data)=false;return true;
    case 27:static_cast<retro_log_callback*>(data)->log=core_log;return true;
    case 31:*static_cast<const char**>(data)=s->system_dir.c_str();return true;
    case 47: case (47u|0x10000u):*static_cast<unsigned*>(data)=3;return true; // GET_AUDIO_VIDEO_ENABLE
    case 52:*static_cast<unsigned*>(data)=0;return true; // GET_CORE_OPTIONS_VERSION: legacy
    default:return false;
    }
}
void Session::video(const void* data,unsigned w,unsigned h,size_t pitch){
    auto* s=current;if(!s||!data||data==reinterpret_cast<const void*>(-1)||!w||!h||w>max_side||h>max_side)return;
    const unsigned bpp=s->format==1?4:2;if(pitch<size_t(w)*bpp||pitch>size_t(max_side)*16)return;
    s->pixels.resize(size_t(w)*h);s->width=w;s->height=h;
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
        const auto* p=static_cast<const unsigned char*>(data)+y*pitch+x*bpp;uint32_t v=0;std::memcpy(&v,p,bpp);
        if(s->format==1)v=0xff000000u|(v&0xffffffu);else{unsigned r,g,b;if(s->format==2){r=(v>>11)&31;g=(v>>5)&63;b=v&31;g=(g<<2)|(g>>4);}else{r=(v>>10)&31;g=(v>>5)&31;b=v&31;g=(g<<3)|(g>>2);}r=(r<<3)|(r>>2);b=(b<<3)|(b>>2);v=0xff000000u|(r<<16)|(g<<8)|b;}
        s->pixels[size_t(y)*w+x]=v;
    }
}
void Session::sample(int16_t l,int16_t r){int16_t p[2]={l,r};batch(p,1);}
size_t Session::batch(const int16_t* data,size_t frames){auto* s=current;if(!s||!data)return 0;const size_t count=std::min(frames,(max_samples-s->audio.size())/2);s->audio.insert(s->audio.end(),data,data+2*count);return count;}
int16_t Session::input(unsigned port,unsigned device,unsigned index,unsigned id){auto* s=current;if(!s||port||device!=1||index)return 0;if(id==256)return static_cast<int16_t>(s->buttons&0xffff);return id<16?static_cast<int16_t>((s->buttons>>id)&1):0;}
