// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <array>
#include <cstdint>
namespace rg {
// Fixed-memory histogram of presentation intervals, not CPU or GPU execution time.
struct FrameStats {
    uint32_t samples=0, p50_us=0, p95_us=0, p99_us=0, missed=0;
};
class FrameWindow {
    // 0.5 ms buckets, 250 ms overflow; counts saturate at 1M.
    std::array<uint32_t,501> bins{};
    uint32_t count=0, misses=0;
public:
    bool add(uint32_t interval_us,uint32_t target_fps) noexcept;
    FrameStats stats() const noexcept;
    void clear() noexcept {bins.fill(0);count=misses=0;}
};
struct QualitySample {
    uint32_t total_mib, available_mib, pss_mib, thermal, fps;
    bool low_memory;
    FrameStats frames;
};
enum class Advice { Insufficient, Hold, Lower, TrialHigher };
// Only a recommendation; never alters game simulation or external process.
class QualityGate {
    unsigned good=0,bad=0;
public:
    Advice update(const QualitySample& s) noexcept;
    void reset() noexcept {good=bad=0;}
};
}
