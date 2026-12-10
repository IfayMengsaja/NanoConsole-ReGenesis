// SPDX-License-Identifier: GPL-2.0-or-later
#include "quality_gate.hpp"
#include <algorithm>
namespace rg {
bool FrameWindow::add(uint32_t us,uint32_t fps) noexcept {
    if(!us||(fps!=30&&fps!=60)||count>=1000000)return false;
    ++bins[std::min(500u,(us-1)/500)];++count;
    // Intervals longer than 1.5 nominal frame periods.
    if(uint64_t(us)*fps>1500000)++misses;
    return true;
}
FrameStats FrameWindow::stats() const noexcept {
    FrameStats s{};s.samples=count;s.missed=misses;if(!count)return s;
    const auto q=[&](unsigned pct){const auto rank=(uint64_t(count)*pct+99)/100;uint64_t cumulative=0;for(unsigned i=0;i<bins.size();++i){cumulative+=bins[i];if(cumulative>=rank)return (i+1)*500u;}return 250500u;};
    s.p50_us=q(50);s.p95_us=q(95);s.p99_us=q(99);return s;
}
Advice QualityGate::update(const QualitySample& s) noexcept {
    if(!s.total_mib||s.available_mib>s.total_mib||s.pss_mib>s.total_mib||s.thermal>6||(s.fps!=30&&s.fps!=60)){reset();return Advice::Insufficient;}
    // Android-visible RAM may be less than advertised 4 GB. Reserve headroom.
    const auto reserve=std::max(512u,s.total_mib/5);
    const auto pss_budget=std::min(850u,s.total_mib/4);
    if(s.low_memory||s.available_mib<reserve||s.thermal>=3||s.pss_mib>pss_budget){reset();return Advice::Lower;}
    const auto& f=s.frames;
    if(!s.pss_mib||f.samples<s.fps*5||f.missed>f.samples||!f.p50_us||f.p50_us>f.p95_us||f.p95_us>f.p99_us){reset();return Advice::Insufficient;}
    const uint32_t period=1000000/s.fps;
    const bool slow=uint64_t(f.p95_us)*100>uint64_t(period)*120||uint64_t(f.p99_us)*100>uint64_t(period)*200||uint64_t(f.missed)*100>uint64_t(f.samples)*2;
    if(slow||s.thermal==2){good=0;if(++bad>=2){reset();return Advice::Lower;}return Advice::Hold;}
    bad=0;
    // Promotion requires three long, clean windows and extra RAM headroom.
    if(s.thermal<=1&&s.available_mib>=reserve+384&&s.pss_mib<=pss_budget*3/4&&uint64_t(f.p95_us)*100<=uint64_t(period)*110&&uint64_t(f.p99_us)*100<=uint64_t(period)*150&&uint64_t(f.missed)*200<=f.samples){if(++good>=3){reset();return Advice::TrialHigher;}}
    else good=0;
    return Advice::Hold;
}
}
