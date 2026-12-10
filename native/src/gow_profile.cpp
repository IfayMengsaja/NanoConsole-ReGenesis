// SPDX-License-Identifier: GPL-2.0-or-later
#include "gow_profile.hpp"
#include <array>
#include <stdexcept>
namespace rg {
GowSettings gow_settings(GowPreset p) noexcept {
    switch(p) {
        case GowPreset::Balanced: return {2,30,false};
        case GowPreset::Enhanced: return {2,60,true};
        default: return {1,30,false};
    }
}
std::string gow_profile(std::string_view input, GowPreset preset) {
    if(input.size()>1024*1024 || input.find('\0')!=std::string_view::npos)
        throw std::invalid_argument("Invalid or oversized options file");
    const auto s=gow_settings(preset);
    const std::array<std::string_view,4> keys={"resolution","fps","vsync","hd_textures"};
    const std::array<std::string,4> values={std::to_string(s.resolution),std::to_string(s.fps),"1",s.hd_textures?"1":"0"};
    const std::string_view newline=input.find("\r\n")!=std::string_view::npos?"\r\n":"\n";
    std::array<bool,4> written{};
    std::string out;
    for(size_t pos=0;pos<input.size();) {
        const auto end=input.find('\n',pos);
        const auto next=end==std::string_view::npos?input.size():end+1;
        auto line=input.substr(pos,next-pos);
        bool matched=false;
        for(size_t i=0;i<keys.size();++i) {
            if(line.size()>keys[i].size() && line.substr(0,keys[i].size())==keys[i] && line[keys[i].size()]=='=') {
                if(!written[i]) {out+=keys[i];out+='=';out+=values[i];out+=newline;written[i]=true;}
                matched=true;break;
            }
        }
        if(!matched)out+=line;
        pos=next;
    }
    for(size_t i=0;i<keys.size();++i) if(!written[i]) {
        if(!out.empty()&&out.back()!='\n')out+=newline;
        out+=keys[i];out+='=';out+=values[i];out+=newline;
    }
    return out;
}
}
