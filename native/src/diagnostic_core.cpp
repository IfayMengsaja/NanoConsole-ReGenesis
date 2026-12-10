// SPDX-License-Identifier: GPL-2.0-or-later
// Original synthetic input/video/audio exercise; not an emulator or commercial game.
#include "retro_min.h"
#include <array>
#include <algorithm>
#include <cmath>
static retro_environment_t env;static retro_video_refresh_t video;static retro_audio_sample_batch_t batch;static retro_input_state_t input;
static std::array<uint16_t,240*160> image;static int x=120,y=80;static unsigned char ram[2]={0,0};
extern "C" {
unsigned retro_api_version(){return 1;}
void retro_set_environment(retro_environment_t f){env=f;}void retro_set_video_refresh(retro_video_refresh_t f){video=f;}void retro_set_audio_sample(retro_audio_sample_t){}void retro_set_audio_sample_batch(retro_audio_sample_batch_t f){batch=f;}void retro_set_input_poll(retro_input_poll_t){}void retro_set_input_state(retro_input_state_t f){input=f;}
void retro_init(){unsigned fmt=2;env(10,&fmt);x=120;y=80;ram[0]=ram[1]=0;}void retro_deinit(){}
void retro_get_system_info(retro_system_info* s){*s={"ReGenesis diagnostic","1","demo",true,false};}void retro_get_system_av_info(retro_system_av_info* a){*a={{240,160,240,160,1.5f},{60,48000}};}
bool retro_load_game(const retro_game_info* g){return g&&g->path;}void retro_unload_game(){}
void retro_run(){auto press=[](unsigned id){return input(0,1,0,id)!=0;};x=std::clamp(x+2*(int(press(7))-int(press(6))),5,234);y=std::clamp(y+2*(int(press(5))-int(press(4))),5,154);if(press(3)){x=120;y=80;}for(int j=0;j<160;j++)for(int i=0;i<240;i++)image[j*240+i]=((i%20==0)||(j%20==0))?0x2945:0x10a2;for(int j=y-5;j<=y+5;j++)for(int i=x-5;i<=x+5;i++)image[j*240+i]=press(8)?0xf800:0x07e0;video(image.data(),240,160,480);std::array<int16_t,1600> audio{};if(press(8))for(unsigned i=0;i<800;i++)audio[i*2]=audio[i*2+1]=((i/40)%2)?1500:-1500;batch(audio.data(),800);ram[0]=static_cast<unsigned char>(x);ram[1]=static_cast<unsigned char>(y);}
void* retro_get_memory_data(unsigned){return ram;}size_t retro_get_memory_size(unsigned){return sizeof ram;}
}
