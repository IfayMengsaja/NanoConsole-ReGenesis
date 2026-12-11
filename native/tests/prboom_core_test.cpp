// SPDX-License-Identifier: GPL-2.0-or-later
// Real PrBoom smoke. Separate process per mode; no commercial fixture.
#include "session.hpp"
#include <chrono>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <set>
#include <cmath>
static void require(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
int main(int argc,char** argv){
    try{
        require(argc==5,"Usage: prboom_core_test core.so freedoom2.wad save-dir baseline|mapped");
        const std::string mode=argv[4];
        require(mode=="baseline"||mode=="mapped","unknown mode");
        std::filesystem::create_directories(argv[3]);
        Session s;
        if(!s.open(argv[1],argv[2],argv[3],mode=="mapped"?Session::Profile::DoomMapped:Session::Profile::DoomBaseline))
            throw std::runtime_error(s.error);
        require(s.option("prboom-resolution")=="320x200","resolution option not negotiated");
        require(s.option("prboom-render_threads")=="OFF","thread option not negotiated");
        require(s.option("prboom-color_format")=="16bits","color option not negotiated");
        require(s.option("prboom-mmap_wads")==(mode=="mapped"?"enabled":"disabled"),"mmap option not negotiated");
        std::cerr<<"[rg] open complete; first retro_run"<<std::endl;
        std::set<uint64_t> hashes;
        unsigned video_frames=0,audio_frames=0,nonzero_audio=0;
        std::vector<double> ms;ms.reserve(600);
        for(unsigned i=0;i<600;i++){
            uint32_t input=0;
            // Exercise menu/confirm, direction and fire in classic joypad mapping.
            if(i==90)input=1u<<3;
            if(i==120||i==150||i==180)input=1u<<8;
            if(i>=240&&i<330)input=1u<<4;
            if(i>=360&&i<420)input=1u<<9;
            const auto begin=std::chrono::steady_clock::now();
            require(s.frame(input),"retro_run failed");
            ms.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());
            if(!s.pixels.empty()){
                require(s.width>=320&&s.width<=640&&s.height==200&&s.pixels.size()==size_t(s.width)*s.height,"unexpected framebuffer");
                uint64_t h=14695981039346656037ull;
                for(auto p:s.pixels){h^=p;h*=1099511628211ull;}
                hashes.insert(h);++video_frames;
            }
            if(!s.audio.empty()){
                require(s.audio.size()%2==0,"invalid stereo PCM");
                ++audio_frames;
                if(std::any_of(s.audio.begin(),s.audio.end(),[](int16_t x){return x!=0;}))++nonzero_audio;
            }
        }
        require(video_frames>500&&hashes.size()>5,"no changing video");
        require(audio_frames>300&&nonzero_audio>0,"no active stereo PCM");
        const auto fps=s.fps;
        std::cerr<<"[rg] close after frame loop"<<std::endl;
        s.close();
        std::sort(ms.begin(),ms.end());
        std::cout<<"mode="<<mode<<" advertised_fps="<<fps<<" video_frames="<<video_frames
                 <<" unique_frames="<<hashes.size()<<" audio_frames="<<audio_frames
                 <<" nonzero_audio_frames="<<nonzero_audio<<" host_retro_run_p95_ms="<<ms[569]<<"\n";
        std::cout<<"PRBOOM_SMOKE_PASS "<<mode<<"\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
