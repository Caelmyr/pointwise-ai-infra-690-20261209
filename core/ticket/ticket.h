#ifndef ROLL_TICKET_H
#define ROLL_TICKET_H

#include "../reel/reel.h"

#include <stdio.h>

#define LABEL_CAP 40u
#define TICKET_CAP 224u

struct offer {
    size_t lo;
    size_t hi;
    size_t step;
    char label[LABEL_CAP];
};

struct ticket {
    uint64_t edition;
    struct offer offer;
    struct measures facts;
};

bool ticket_label(const char *value);
bool ticket_pack(const struct reel *reel, const struct offer *offer, struct ticket *out);
bool ticket_pick(const struct reel *reel, const struct offer *left, const struct offer *right,
                 const char *policy, struct ticket *out);
bool ticket_policy(const char *policy);
const struct ticket *ticket_preferred(const struct ticket *a, bool a_ready,
                                      const struct ticket *b, bool b_ready, const char *policy);
bool ticket_print(const struct ticket *ticket, char out[TICKET_CAP]);
bool ticket_read(const char *text, struct ticket *out);
bool ticket_matches(const struct ticket *ticket, const struct reel *reel);

#endif
