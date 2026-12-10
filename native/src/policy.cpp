#include "regenesis.h"
#include <cmath>
#include <algorithm>
extern "C" void rg_init(rg_policy *p) { if(p) *p = {100, 0, 0}; }
extern "C" uint32_t rg_update(rg_policy *p, double gpu, double budget,
                               uint32_t thermal, uint32_t pressure) {
    if (!p) return 100;
    if (!std::isfinite(gpu) || !std::isfinite(budget) || gpu < 0 || budget <= 0) return p->scale_pct;
    if (thermal >= 3 || pressure) {
        p->scale_pct = std::max(50u, p->scale_pct > 10 ? p->scale_pct - 10 : 50u);
        p->slow_windows = p->fast_windows = 0;
    } else if (gpu > budget * 0.95 || thermal >= 2) {
        p->fast_windows = 0;
        if (++p->slow_windows >= 3) {
            p->scale_pct = std::max(50u, p->scale_pct - 10);
            p->slow_windows = 0;
        }
    } else if (gpu < budget * 0.70 && thermal == 0) {
        p->slow_windows = 0;
        if (++p->fast_windows >= 10) {
            p->scale_pct = std::min(100u, p->scale_pct + 10);
            p->fast_windows = 0;
        }
    } else { p->slow_windows = p->fast_windows = 0; }
    return p->scale_pct;
}
