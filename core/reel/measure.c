#include "reel.h"

#include <string.h>

struct measures reel_measure(const struct reel *reel, size_t lo, size_t hi, size_t step) {
    struct measures result = {0};
    size_t length = hi - lo;
    memcpy(reel->transfer, reel->cells + lo, length);
    for (size_t index = 0; index < length; index += step) {
        unsigned char cell = reel->transfer[index];
        uint64_t code = cell & 127u;
        result.ink += code;
        result.witness += (lo + index + 1) * code;
        result.locked += cell >> 7;
    }
    return result;
}

bool reel_same(const struct measures *a, const struct measures *b) {
    return a->ink == b->ink && a->witness == b->witness && a->locked == b->locked;
}
