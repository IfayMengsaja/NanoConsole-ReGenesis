// SPDX-License-Identifier: GPL-2.0-or-later
#include "gow_profile.hpp"
#include <fstream>
#include <iostream>
#include <array>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
int main(int argc,char** argv) {
    if(argc!=4) {std::cerr<<"Usage: rg-gow-profile low|balanced|enhanced ORIGINAL_INI NEW_INI\nOutput must not exist.\n";return 2;}
    const std::string preset=argv[1];
    rg::GowPreset p;
    if(preset=="low")p=rg::GowPreset::Low;
    else if(preset=="balanced")p=rg::GowPreset::Balanced;
    else if(preset=="enhanced")p=rg::GowPreset::Enhanced;
    else {std::cerr<<"Unknown preset\n";return 2;}
    std::ifstream f(argv[2],std::ios::binary);
    if(!f){std::cerr<<"Cannot open options file\n";return 1;}
    std::array<char,4096> buf{};std::string input;
    while(f){f.read(buf.data(),buf.size());input.append(buf.data(),static_cast<size_t>(f.gcount()));if(input.size()>1024*1024){std::cerr<<"Options file too large\n";return 1;}}
    if(f.bad()||!f.eof()){std::cerr<<"Read failed\n";return 1;}
    try{
        const auto output=rg::gow_profile(input,p);
        int fd=::open(argv[3],O_WRONLY|O_CREAT|O_EXCL,0600);
        if(fd<0){std::cerr<<"Cannot create new output (must not exist)\n";return 1;}
        size_t done=0;
        while(done<output.size()) {
            const auto n=::write(fd,output.data()+done,output.size()-done);
            if(n<0 && errno==EINTR)continue;
            if(n<=0){::close(fd);::unlink(argv[3]);std::cerr<<"Write failed\n";return 1;}
            done+=static_cast<size_t>(n);
        }
        const bool synced=::fsync(fd)==0;
        const bool closed=::close(fd)==0;
        if(!synced||!closed){::unlink(argv[3]);std::cerr<<"Output sync failed\n";return 1;}
        return 0;
    }
    catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
