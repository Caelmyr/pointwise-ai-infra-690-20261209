#include "registry.h"

#include <string.h>

static size_t address(const char *id) {
    uint64_t code = UINT64_C(14695981039346656037);
    for (const unsigned char *symbol = (const unsigned char *)id; *symbol != '\0'; ++symbol) {
        code ^= *symbol;
        code *= UINT64_C(1099511628211);
    }
    return (size_t)(code % LOOKUP_CAP);
}

static size_t locate(const struct checker *desk, const char *id) {
    size_t slot = address(id);
    while (desk->lookup[slot] != 0) {
        const struct receipt *row = &desk->records[desk->lookup[slot] - 1];
        if (strcmp(row->id, id) == 0) break;
        slot = (slot + 1) % LOOKUP_CAP;
    }
    return slot;
}

const struct receipt *checker_find(const struct checker *desk, const char *id) {
    size_t position = desk->lookup[locate(desk, id)];
    if (position == 0) return NULL;
    return &desk->records[position - 1];
}

const struct receipt *checker_record(struct checker *desk, const struct receipt *value) {
    if (desk->recorded == RECORD_CAP) return NULL;
    size_t slot = locate(desk, value->id);
    if (desk->lookup[slot] != 0) return NULL;
    struct receipt *entry = &desk->records[desk->recorded];
    *entry = *value;
    desk->lookup[slot] = ++desk->recorded;
    return entry;
}
