#include "session.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
int main(int argc,char** argv){assert(argc==3);auto dir=std::filesystem::path(argv[2]);std::filesystem::create_directories(dir);std::ofstream(dir/"test.demo")<<"demo";Session s;assert(s.open(argv[1],(dir/"test.demo").string(),dir.string()));assert(s.frame(0));assert(s.width==240&&s.height==160&&s.pixels.size()==38400);assert(s.pixels[80*240+120]==0xff00ff00);assert(s.audio.size()==1600&&s.audio[0]==0);for(int i=0;i<10;i++)assert(s.frame((1u<<7)|(1u<<8)));assert(s.pixels[80*240+140]==0xffff0000);assert(s.audio[0]!=0);assert(s.frame(1u<<3));assert(s.pixels[80*240+120]==0xff00ff00);for(int i=0;i<3600;i++)assert(s.frame(0));assert(s.save());s.close();assert(!s.frame(0));}
