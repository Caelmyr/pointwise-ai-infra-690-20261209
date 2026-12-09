#include "ticket.h"
#include "../cells.h"

#include <inttypes.h>
#include <string.h>

bool ticket_print(const struct ticket *ticket, char out[TICKET_CAP]) {
    const struct offer *offer = &ticket->offer;
    const struct measures *facts = &ticket->facts;
    int written;
    if (offer->step == 1) {
        written = snprintf(out, TICKET_CAP, "R1:%016" PRIx64 ":%zu:%zu:%s:%" PRIu64 ":%" PRIu64 ":%zu",
                           ticket->edition, offer->lo, offer->hi, offer->label,
                           facts->ink, facts->witness, facts->locked);
    } else {
        written = snprintf(out, TICKET_CAP, "R2:%016" PRIx64 ":%zu:%zu:%s:%" PRIu64 ":%" PRIu64 ":%zu:%zu",
                           ticket->edition, offer->lo, offer->hi, offer->label,
                           facts->ink, facts->witness, facts->locked, offer->step);
    }
    return written > 0 && (size_t)written < TICKET_CAP;
}

static bool read_common(struct ticket *out, char *field[9]) {
    return roll_hex(field[1], &out->edition) && roll_size(field[2], REEL_CAP, &out->offer.lo) &&
           roll_size(field[3], REEL_CAP, &out->offer.hi) && ticket_label(field[4]) &&
           roll_decimal(field[5], &out->facts.ink) && roll_decimal(field[6], &out->facts.witness) &&
           roll_size(field[7], REEL_CAP, &out->facts.locked);
}

bool ticket_read(const char *text, struct ticket *out) {
    char copy[TICKET_CAP];
    char canonical[TICKET_CAP];
    char *field[9];
    if (strlen(text) >= TICKET_CAP) return false;
    strcpy(copy, text);
    size_t count = roll_fields(copy, ":", field, 9);
    bool original = count == 8 && strcmp(field[0], "R1") == 0;
    bool sampled = count == 9 && strcmp(field[0], "R2") == 0;
    if ((!original && !sampled) || !read_common(out, field)) return false;
    out->offer.step = 1;
    if (sampled && (!roll_size(field[8], STEP_CAP, &out->offer.step) || out->offer.step < 2)) return false;
    struct reel_layout layout;
    if (!reel_geometry(out->offer.lo, out->offer.hi, out->offer.step, &layout) ||
        !reel_plausible(&layout, out->offer.lo, &out->facts)) return false;
    strcpy(out->offer.label, field[4]);
    return ticket_print(out, canonical) && strcmp(canonical, text) == 0;
}

bool ticket_matches(const struct ticket *ticket, const struct reel *reel) {
    const struct offer *offer = &ticket->offer;
    if (ticket->edition != reel->edition || !reel_interval(reel, offer->lo, offer->hi) ||
        offer->step == 0 || offer->step > STEP_CAP) {
        return false;
    }
    struct measures now = reel_measure(reel, offer->lo, offer->hi, offer->step);
    return reel_same(&now, &ticket->facts);
}
