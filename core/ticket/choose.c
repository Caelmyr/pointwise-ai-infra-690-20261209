#include "ticket.h"

#include <string.h>

bool ticket_label(const char *value) {
    if (*value == '\0') {
        return false;
    }
    size_t length = 0;
    for (const unsigned char *next = (const unsigned char *)value; *next != '\0'; ++next) {
        bool alpha = (*next >= 'A' && *next <= 'Z') || (*next >= 'a' && *next <= 'z');
        bool digit = *next >= '0' && *next <= '9';
        if (!(alpha || digit || *next == '-' || *next == '_' || *next == '.')) {
            return false;
        }
        if (++length >= LABEL_CAP) {
            return false;
        }
    }
    return true;
}

bool ticket_pack(const struct reel *reel, const struct offer *offer, struct ticket *out) {
    if (!ticket_label(offer->label) || !reel_interval(reel, offer->lo, offer->hi) ||
        offer->step == 0 || offer->step > STEP_CAP) {
        return false;
    }
    *out = (struct ticket){reel->edition, *offer, reel_measure(reel, offer->lo, offer->hi, offer->step)};
    return true;
}

bool ticket_policy(const char *policy) {
    return strcmp(policy, "first") == 0 || strcmp(policy, "any") == 0;
}

const struct ticket *ticket_preferred(const struct ticket *a, bool a_ready,
                                      const struct ticket *b, bool b_ready, const char *policy) {
    if (!a_ready) return b_ready ? b : NULL;
    if (b_ready && strcmp(policy, "any") == 0 && strcmp(b->offer.label, a->offer.label) < 0) {
        return b;
    }
    return a;
}

bool ticket_pick(const struct reel *reel, const struct offer *left, const struct offer *right,
                 const char *policy, struct ticket *out) {
    struct ticket a;
    struct ticket b;
    if (!ticket_policy(policy) || !ticket_pack(reel, left, &a) || !ticket_pack(reel, right, &b)) {
        return false;
    }
    const struct ticket *chosen = ticket_preferred(&a, a.facts.locked == 0,
                                                   &b, b.facts.locked == 0, policy);
    if (chosen == NULL) return false;
    *out = *chosen;
    return true;
}
