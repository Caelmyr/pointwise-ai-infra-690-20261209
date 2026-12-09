#ifndef ROLL_REEL_H
#define ROLL_REEL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define REEL_CAP 262144u
#define STEP_CAP 255u

struct measures {
    uint64_t ink;
    uint64_t witness;
    size_t locked;
};

struct reel_layout {
    size_t count;
    size_t last;
};

struct reel {
    unsigned char *cells;
    unsigned char *transfer;
    size_t length;
    uint64_t edition;
};

bool reel_open(struct reel *out, const char *path);
void reel_close(struct reel *reel);
bool reel_geometry(size_t lo, size_t hi, size_t step, struct reel_layout *out);
bool reel_plausible(const struct reel_layout *layout, size_t lo, const struct measures *facts);
bool reel_interval(const struct reel *reel, size_t lo, size_t hi);
struct measures reel_measure(const struct reel *reel, size_t lo, size_t hi, size_t step);
bool reel_same(const struct measures *a, const struct measures *b);

#endif
