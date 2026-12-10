// SPDX-License-Identifier: GPL-2.0-or-later
#include "frame_copy.hpp"
#include <limits>
namespace rg {
bool copy_rgba(const uint32_t* src,size_t count,unsigned w,unsigned h,void* dst,size_t stride) noexcept {
    if(!src||!dst||!w||!h||w>2048||h>2048||count!=size_t(w)*h||stride<size_t(w)*4||stride>std::numeric_limits<size_t>::max()/h)return false;
    auto* base=static_cast<uint8_t*>(dst);
    for(unsigned y=0;y<h;++y){auto* row=base+size_t(y)*stride;for(unsigned x=0;x<w;++x){const auto p=src[size_t(y)*w+x];row[4*x]=uint8_t(p>>16);row[4*x+1]=uint8_t(p>>8);row[4*x+2]=uint8_t(p);row[4*x+3]=255;}}
    return true;
}
}
