#include "reel.h"

#include <stdio.h>
#include <stdlib.h>

#define READ_CHUNK 8192u
#define EDITION_START UINT64_C(14695981039346656037)
#define EDITION_MULTIPLIER UINT64_C(1099511628211)

static void add_to_edition(struct reel *reel, const unsigned char *cells, size_t count) {
    for (size_t index = 0; index < count; ++index) {
        reel->edition ^= cells[index];
        reel->edition *= EDITION_MULTIPLIER;
    }
}

static bool collect(struct reel *out, FILE *file) {
    out->edition = EDITION_START;
    size_t available = REEL_CAP;
    while (available != 0) {
        size_t request = available < READ_CHUNK ? available : READ_CHUNK;
        unsigned char *next = out->cells + out->length;
        size_t used = fread(next, 1, request, file);
        add_to_edition(out, next, used);
        out->length += used;
        available -= used;
        if (used != request) return out->length != 0 && feof(file) && !ferror(file);
    }
    return fgetc(file) == EOF && !ferror(file);
}

bool reel_open(struct reel *out, const char *path) {
    *out = (struct reel){0};
    FILE *file = fopen(path, "rb");
    if (file == NULL) return false;
    out->cells = malloc(REEL_CAP);
    out->transfer = malloc(REEL_CAP);
    bool complete = out->cells != NULL && out->transfer != NULL && collect(out, file);
    bool closed = fclose(file) == 0;
    if (!complete || !closed) {
        reel_close(out);
        return false;
    }
    return true;
}

void reel_close(struct reel *reel) {
    free(reel->cells);
    free(reel->transfer);
    *reel = (struct reel){0};
}

bool reel_interval(const struct reel *reel, size_t lo, size_t hi) {
    return lo < hi && hi <= reel->length;
}
