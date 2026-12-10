// SPDX-License-Identifier: GPL-2.0-or-later
#include "gow_profile.hpp"
#include <cassert>
#include <stdexcept>
using namespace rg;
int main(){
    const std::string input="# preserve\nresolution=4\nfps=max\nvsync=0\nhd_textures=1\nps2_audio=1\nauto_qte=0\ncustom=x\nresolution=3\n";
    const auto low=gow_profile(input,GowPreset::Low);
    assert(low=="# preserve\nresolution=1\nfps=30\nvsync=1\nhd_textures=0\nps2_audio=1\nauto_qte=0\ncustom=x\n");
    assert(gow_profile(low,GowPreset::Low)==low);
    assert(gow_profile("custom=x",GowPreset::Balanced)=="custom=x\nresolution=2\nfps=30\nvsync=1\nhd_textures=0\n");
    assert(gow_profile("# x\r\nresolution=4\r\n",GowPreset::Enhanced)=="# x\r\nresolution=2\r\nfps=60\r\nvsync=1\r\nhd_textures=1\r\n");
    assert(gow_profile("",GowPreset::Low)=="resolution=1\nfps=30\nvsync=1\nhd_textures=0\n");
    bool failed=false;try{gow_profile(std::string("x\0y",3),GowPreset::Low);}catch(const std::invalid_argument&){failed=true;}assert(failed);
    failed=false;try{gow_profile(std::string(1024*1024+1,'x'),GowPreset::Low);}catch(const std::invalid_argument&){failed=true;}assert(failed);
}
