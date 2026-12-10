// SPDX-License-Identifier: GPL-2.0-or-later
#include "session.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
#include <chrono>
int main(int argc,char** argv){assert(argc==3);auto dir=std::filesystem::path(argv[2]);std::filesystem::create_directories(dir);std::filesystem::remove(dir/"battery.srm");std::ofstream(dir/"demo.chd")<<"test";
Session s;assert(!s.open("/nonexistent.so","x",dir.string()));assert(!s.error.empty());assert(!s.open(argv[1],"/nonexistent.chd",dir.string()));
assert(s.open(argv[1],(dir/"demo.chd").string(),dir.string()));assert(s.fps==60);assert(s.frame(1));assert(s.width==2&&s.height==1);assert(s.pixels[0]==0xffff0000&&s.pixels[1]==0xff00ff00);assert(s.audio.size()==2&&s.audio[1]==-12);assert(s.save());auto stamp=std::filesystem::last_write_time(dir/"battery.srm");assert(s.save());assert(stamp==std::filesystem::last_write_time(dir/"battery.srm"));
std::thread other([&]{Session t;assert(!t.open(argv[1],(dir/"demo.chd").string(),dir.string()));});other.join();s.close();assert(!s.frame(0));
assert(s.open(argv[1],(dir/"demo.chd").string(),dir.string()));assert(s.frame(1));s.close();std::ifstream f(dir/"battery.srm",std::ios::binary);assert(f.get()==2);f.close();
std::ofstream(dir/"bad.chd")<<"!";assert(!s.open(argv[1],(dir/"bad.chd").string(),dir.string()));{std::ifstream in(dir/"battery.srm",std::ios::binary);assert(in.get()==2);}
std::ofstream(dir/"battery.srm",std::ios::binary|std::ios::trunc)<<"bad";assert(!s.open(argv[1],(dir/"demo.chd").string(),dir.string()));{std::ifstream in(dir/"battery.srm",std::ios::binary);assert(std::string(std::istreambuf_iterator<char>(in),{})=="bad");}
std::cout<<"Lifecycle, video, audio, input, battery save, error paths OK\n";}
