#include "window.h"

#include <string.h>

bool checker_hold(struct checker *desk, const struct reel *reel, size_t lo, size_t hi) {
    if (desk->held >= HOLD_CAP || !reel_interval(reel, lo, hi)) return false;
    desk->holds[desk->held++] = (struct hold){lo, hi};
    return true;
}

static bool read_proof(struct ticket *ticket, const struct reel *reel, const char *paper) {
    return ticket_read(paper, ticket) && ticket_matches(ticket, reel);
}

static bool same_request(const struct receipt *entry, const char *policy,
                         const char *primary, const char *backup) {
    return strcmp(entry->policy, policy) == 0 && strcmp(entry->primary, primary) == 0 &&
           strcmp(entry->backup, backup) == 0;
}

static const struct receipt *review(struct checker *desk, const struct reel *reel,
                                    const char *id, const char *policy, const char *primary, const char *backup) {
    if (!ticket_label(id)) return NULL;
    const struct receipt *previous = checker_find(desk, id);
    if (previous != NULL) return same_request(previous, policy, primary, backup) ? previous : NULL;
    if (desk->recorded == RECORD_CAP) return NULL;

    struct ticket a;
    struct ticket b;
    bool paired = *backup != '\0';
    if (!read_proof(&a, reel, primary) || (paired && !read_proof(&b, reel, backup))) return NULL;
    const struct ticket *chosen = ticket_preferred(&a, a.facts.locked == 0,
                                                   &b, paired && b.facts.locked == 0, policy);

    struct receipt entry = {.release_at = desk->held, .accepted = chosen != NULL, .backup_won = chosen == &b};
    strcpy(entry.id, id);
    strcpy(entry.primary, primary);
    strcpy(entry.backup, backup);
    strcpy(entry.policy, policy);
    return checker_record(desk, &entry);
}

const struct receipt *checker_read(struct checker *desk, const struct reel *reel,
                                   const char *id, const char *raw) {
    return review(desk, reel, id, "", raw, "");
}

const struct receipt *checker_take(struct checker *desk, const struct reel *reel,
                                   const char *id, const char *policy, const char *primary, const char *backup) {
    if (!ticket_policy(policy) || *backup == '\0') return NULL;
    return review(desk, reel, id, policy, primary, backup);
}

void checker_print(const struct receipt *receipt) {
    const char *chosen = receipt->backup_won ? receipt->backup : receipt->primary;
    printf("check %s %s %zu %s\n", receipt->id, receipt->accepted ? "accepted" : "held", receipt->release_at, chosen);
}
