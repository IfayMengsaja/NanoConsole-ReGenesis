#include "regenesis.h"
#include <cassert>
#include <limits>
int main() {
    rg_policy p; rg_init(&p);
    assert(rg_update(&p, 38, 33.3, 0, 0) == 100);
    assert(rg_update(&p, 38, 33.3, 0, 0) == 100);
    assert(rg_update(&p, 38, 33.3, 0, 0) == 90);
    for(int i=0;i<20;i++) rg_update(&p, 20, 33.3, 3, 0);
    assert(p.scale_pct == 50);
    for(int i=0;i<9;i++) rg_update(&p, 10, 33.3, 0, 0);
    assert(p.scale_pct == 50);
    assert(rg_update(&p, 10, 33.3, 0, 0) == 60);
    assert(rg_update(&p, std::numeric_limits<double>::quiet_NaN(), 33.3, 0, 0) == 60);
    assert(rg_update(&p, 10, 33.3, 0, 1) == 50);
}
