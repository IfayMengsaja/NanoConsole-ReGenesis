// SPDX-License-Identifier: GPL-2.0-or-later
// Exercise real mGBA (not mock/diagnostic core) with an original test cartridge.
#include "session.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
static void require(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
static void phase(Session& s, uint32_t input, uint32_t color){
    unsigned audio_frames=0;
    for(int i=0;i<180;++i){
        require(s.frame(input),"retro_run failed");
        if(!s.audio.empty())++audio_frames;
    }
    require(s.width==240&&s.height==160&&s.pixels.size()==38400,"bad framebuffer geometry");
    require(std::count(s.pixels.begin(),s.pixels.end(),color)==38400,"wrong color: input or framebuffer failure");
    require(audio_frames>100,"missing PCM callbacks");
}
int main(int argc,char** argv){
    try{
        require(argc==4,"Usage: real_core_test core.so fixture.gba save-directory");
        std::filesystem::create_directories(argv[3]);
        Session s;
        if(!s.open(argv[1],argv[2],argv[3])) throw std::runtime_error(s.error);
        require(s.fps>59&&s.fps<61,"unexpected GBA timing");
        phase(s,0,0xff00ff00);
        phase(s,1u<<8,0xffff0000);
        phase(s,0,0xff00ff00);
        require(s.save(),"save failed");
        s.close();
        if(!s.open(argv[1],argv[2],argv[3]))throw std::runtime_error(s.error);
        phase(s,0,0xff00ff00);
        s.close();
        std::cout<<"Real mGBA: 720 frames, video, A button, PCM callbacks and reopen PASS\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
