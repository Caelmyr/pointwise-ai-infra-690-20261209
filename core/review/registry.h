#ifndef ROLL_REGISTRY_H
#define ROLL_REGISTRY_H

#include "../ticket/ticket.h"

#define HOLD_CAP 64u
#define RECORD_CAP 2048u
#define LOOKUP_CAP (2u * RECORD_CAP)

struct hold {
    size_t lo;
    size_t hi;
};

struct receipt {
    char id[LABEL_CAP];
    char primary[TICKET_CAP];
    char backup[TICKET_CAP];
    char policy[6];
    bool backup_won;
    size_t release_at;
    bool accepted;
};

struct checker {
    struct hold holds[HOLD_CAP];
    size_t held;
    struct receipt records[RECORD_CAP];
    size_t recorded;
    /* One-based positions into records. Zero denotes an unused slot. */
    size_t lookup[LOOKUP_CAP];
};

const struct receipt *checker_find(const struct checker *desk, const char *id);
const struct receipt *checker_record(struct checker *desk, const struct receipt *value);

#endif
