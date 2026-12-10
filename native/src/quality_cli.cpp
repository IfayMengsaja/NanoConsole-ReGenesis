// SPDX-License-Identifier: GPL-2.0-or-later
#include "quality_gate.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <array>
#include <charconv>
int main(int argc,char** argv){
    if(argc!=2){std::cerr<<"Usage: rg-quality windows.csv\n";return 2;}
    std::ifstream f(argv[1]);std::string line;
    if(!std::getline(f,line)||line!="total_mib,available_mib,pss_mib,thermal,fps,low_memory,samples,p50_us,p95_us,p99_us,missed"){std::cerr<<"Invalid CSV header\n";return 2;}
    rg::QualityGate gate;unsigned row=0;unsigned prior_fps=0;
    while(std::getline(f,line)){
        if(line.empty())continue;std::istringstream in(line);std::string field;std::array<uint32_t,11> a{};
        for(auto& v:a){if(!std::getline(in,field,',')){std::cerr<<"Missing field\n";return 2;}auto r=std::from_chars(field.data(),field.data()+field.size(),v);if(r.ec!=std::errc{}||r.ptr!=field.data()+field.size()){std::cerr<<"Invalid number\n";return 2;}}
        if(in.peek()!=EOF||line.back()==','||a[5]>1){std::cerr<<"Invalid CSV row\n";return 2;}
        if(prior_fps!=a[4])gate.reset();prior_fps=a[4];
        auto advice=gate.update({a[0],a[1],a[2],a[3],a[4],bool(a[5]),{a[6],a[7],a[8],a[9],a[10]}});
        const char* labels[]={"INSUFFICIENT","HOLD","LOWER_GRAPHICS_OR_INVESTIGATE","TRIAL_HIGHER_GRAPHICS"};
        std::cout<<++row<<','<<labels[static_cast<unsigned>(advice)]<<'\n';
    }
    return row?0:2;
}
