#include "frame_copy.hpp"
#include <cassert>
#include <array>
int main(){std::array<uint32_t,4> p={0xff112233,0x00445566,0xffabcdef,0xff000000};std::array<uint8_t,24> out;out.fill(0x77);assert(rg::copy_rgba(p.data(),4,2,2,out.data(),12));assert(out[0]==0x11&&out[1]==0x22&&out[2]==0x33&&out[3]==255);assert(out[4]==0x44&&out[7]==255&&out[8]==0x77&&out[12]==0xab&&out[15]==255&&out[20]==0x77);assert(!rg::copy_rgba(p.data(),3,2,2,out.data(),12));assert(!rg::copy_rgba(p.data(),4,2,2,out.data(),7));assert(!rg::copy_rgba(nullptr,4,2,2,out.data(),12));}
