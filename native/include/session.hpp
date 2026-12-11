// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "retro_min.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <mutex>
class Session {
public:
    Session()=default;
    ~Session(){close();}
    Session(const Session&)=delete;
    Session& operator=(const Session&)=delete;
    enum class Profile { Default, DoomBaseline, DoomMapped };
    bool open(const std::string& library,const std::string& rom,const std::string& dir,Profile profile=Profile::Default);
    // Read back the negotiated legacy option, not a guarantee the core applies it.
    std::string option(const std::string& key) const;
    void close();
    bool frame(uint32_t input);
    bool save();
    std::string error;
    double fps=60,sample_rate=44100;
    unsigned width=0,height=0;
    std::vector<uint32_t> pixels;
    std::vector<int16_t> audio;
private:
    static thread_local Session* current;
    void* handle=nullptr;
    bool initialized=false,loaded=false,ready=false,mgba_save_compat=false;
    static std::mutex process_core;
    std::unique_lock<std::mutex> core_lock;
    Profile profile=Profile::Default;
    unsigned format=0;
    uint32_t buttons=0;
    std::string rom_path,system_dir,save_path;
    std::unordered_map<std::string,std::string> variables;
    void* content_map=nullptr;
    size_t content_size=0;
    void (*deinit)()=nullptr;
    void (*unload)()=nullptr;
    void (*run)()=nullptr;
    void* (*mem_data)(unsigned)=nullptr;
    size_t (*mem_size)(unsigned)=nullptr;
    static bool environment(unsigned,void*);
    static void video(const void*,unsigned,unsigned,size_t);
    static void sample(int16_t,int16_t);
    static size_t batch(const int16_t*,size_t);
    static void poll(){}
    static int16_t input(unsigned,unsigned,unsigned,unsigned);
    bool restore();
};
