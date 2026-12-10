#ifndef REGENESIS_H
#define REGENESIS_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Call from a single game/control thread. Inputs: once per measurement window,
 * e.g. 1 second, not every frame. Thermal: 0 normal, 1 light, 2 moderate,
 * 3 severe or above. p95_gpu_ms: GPU-only frame duration, not CPU time. */
typedef struct rg_policy { uint32_t scale_pct, slow_windows, fast_windows; } rg_policy;
void rg_init(rg_policy *p);
/* Only adjusts render scale; never adjusts simulation, AI, or timing.
 * Adapter must verify scale support and apply at a safe frame boundary. */
uint32_t rg_update(rg_policy *p, double p95_gpu_ms, double budget_ms,
                   uint32_t thermal, uint32_t memory_pressure);
#ifdef __cplusplus
}
#endif
#endif
