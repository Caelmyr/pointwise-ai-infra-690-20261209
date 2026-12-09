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

static bool summaries_open(struct reel *reel) {
    reel->summaries = calloc(STEP_CAP + 1, sizeof(*reel->summaries));
    return reel->summaries != NULL;
}

bool reel_open(struct reel *out, const char *path) {
    *out = (struct reel){0};
    FILE *file = fopen(path, "rb");
    if (file == NULL) return false;
    out->cells = malloc(REEL_CAP);
    bool complete = out->cells != NULL && summaries_open(out) && collect(out, file);
    bool closed = fclose(file) == 0;
    if (!complete || !closed) {
        reel_close(out);
        return false;
    }
    return true;
}

void reel_close(struct reel *reel) {
    if (reel->summaries != NULL) {
        for (size_t step = 1; step <= STEP_CAP; ++step) {
            free(reel->summaries[step].offset);
            free(reel->summaries[step].ink);
            free(reel->summaries[step].locked);
            free(reel->summaries[step].witness);
        }
        free(reel->summaries);
    }
    free(reel->cells);
    *reel = (struct reel){0};
}

bool reel_interval(const struct reel *reel, size_t lo, size_t hi) {
    return lo < hi && hi <= reel->length;
}
