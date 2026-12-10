// SPDX-License-Identifier: GPL-2.0-or-later
#include "retro_min.h"
#include <cstdint>
#include <cstring>
static retro_environment_t env; static retro_video_refresh_t video;static retro_audio_sample_batch_t batch;static retro_input_state_t input;
#ifdef MGBA_MOCK
static unsigned char ram[131072];static size_t ram_size;
#else
static unsigned char ram[8];
#endif
static bool bad_timing;static const unsigned char* rom_data;
extern "C" {
unsigned retro_api_version(){return 1;}
void retro_set_environment(retro_environment_t f){env=f;}
void retro_set_video_refresh(retro_video_refresh_t f){video=f;}
void retro_set_audio_sample(retro_audio_sample_t){}
void retro_set_audio_sample_batch(retro_audio_sample_batch_t f){batch=f;}
void retro_set_input_poll(retro_input_poll_t){}
void retro_set_input_state(retro_input_state_t f){input=f;}
void retro_init(){unsigned fmt=2;env(10,&fmt);std::memset(ram,0,sizeof ram);bad_timing=false;rom_data=nullptr;
#ifdef MGBA_MOCK
std::memset(ram,0xff,sizeof ram);ram_size=sizeof ram;
#endif
}
void retro_deinit(){}
void retro_get_system_info(retro_system_info* s){
#ifdef MGBA_MOCK
*s={"mGBA","mock","gba",false,false};
#else
*s={"mock","1","chd",false,false};
#endif
}
void retro_get_system_av_info(retro_system_av_info* a){*a={{2,1,2,1,2},{bad_timing?0.0:60.0,44100}};}
bool retro_load_game(const retro_game_info* g){if(!g||!g->path||!g->data||g->size<1)return false;rom_data=static_cast<const unsigned char*>(g->data);bad_timing=*rom_data=='!';
#ifdef MGBA_MOCK
if(*rom_data=='s')ram_size=8192;
#endif
return true;}
void retro_unload_game(){}
void retro_run(){
#ifdef MGBA_MOCK
ram_size=8192;
#endif
uint16_t p[]={0xf800,0x07e0};video(p,2,1,sizeof p);int16_t a[]={12,-12};batch(a,1);if(rom_data&&*rom_data=='t'&&input(0,1,0,0))ram[0]++;}
void* retro_get_memory_data(unsigned){return ram;}
size_t retro_get_memory_size(unsigned){
#ifdef MGBA_MOCK
return ram_size;
#else
return sizeof ram;
#endif
}
}
