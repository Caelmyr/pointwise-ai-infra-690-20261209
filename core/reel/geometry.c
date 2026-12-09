#include "reel.h"

bool reel_geometry(size_t lo, size_t hi, size_t step, struct reel_layout *out) {
    if (lo >= hi || hi > REEL_CAP || step == 0 || step > STEP_CAP) return false;
    size_t hops = (hi - 1 - lo) / step;
    out->count = hops + 1;
    out->last = lo + hops * step;
    return true;
}

bool reel_plausible(const struct reel_layout *layout, size_t lo, const struct measures *facts) {
    if (facts->locked > layout->count || facts->ink > UINT64_C(127) * layout->count) return false;
    uint64_t earliest = (lo + 1) * facts->ink;
    uint64_t latest = (layout->last + 1) * facts->ink;
    return facts->witness >= earliest && facts->witness <= latest;
}
