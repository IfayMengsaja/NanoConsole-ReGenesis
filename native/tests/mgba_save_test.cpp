// SPDX-License-Identifier: GPL-2.0-or-later
#include "session.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <vector>
namespace fs=std::filesystem;
static void write(const fs::path& p,const std::vector<unsigned char>& d){std::ofstream f(p,std::ios::binary|std::ios::trunc);f.write(reinterpret_cast<const char*>(d.data()),d.size());assert(f);}
static std::vector<unsigned char> read(const fs::path& p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){assert(argc==3);fs::path dir=argv[2];fs::create_directories(dir);auto save=dir/"battery.srm";auto auto_rom=dir/"auto.gba";auto small_rom=dir/"small.gba";std::ofstream(auto_rom)<<"t";std::ofstream(small_rom)<<"s";Session s;
std::vector<unsigned char> small(8192,0xff);small[0]=42;write(save,small);
// Short save restored before mGBA autodetect; first run determines actual size.
assert(s.open(argv[1],auto_rom.string(),dir.string()));assert(s.frame(0));s.close();assert(read(save)==small);
// Exit before autodetect: padded 128 KiB file can be safely reopened.
assert(s.open(argv[1],auto_rom.string(),dir.string()));s.close();auto padded=read(save);assert(padded.size()==131072&&padded[0]==42&&padded.back()==0xff);
assert(s.open(argv[1],small_rom.string(),dir.string()));s.close();assert(read(save)==small);
// Never discard non-erased tail; original remains byte-for-byte intact.
padded.back()=0x00;write(save,padded);assert(!s.open(argv[1],small_rom.string(),dir.string()));assert(read(save)==padded);
// Also protect an existing full-size save if the core shrinks AFTER loading.
assert(s.open(argv[1],auto_rom.string(),dir.string()));assert(s.frame(0));assert(!s.save());s.close();assert(read(save)==padded);
std::vector<unsigned char> bad(777,1);write(save,bad);assert(!s.open(argv[1],auto_rom.string(),dir.string()));assert(read(save)==bad);
}
