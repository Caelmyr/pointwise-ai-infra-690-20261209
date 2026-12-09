/* Transfer files preserve the original proof and the decision made at handoff. */
#include "window.h"
#include "../cells.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool write_receipt(FILE *file, const struct receipt *row) {
    if (row->backup[0] != '\0') {
        return fprintf(file, "P %s %d %zu %s %d %s %s\n", row->id, row->accepted,
                       row->release_at, row->policy, row->backup_won, row->primary, row->backup) >= 0;
    }
    return fprintf(file, "R %s %d %zu %s\n", row->id, row->accepted, row->release_at, row->primary) >= 0;
}

static bool write_register(FILE *file, const struct checker *desk) {
    int version = 1;
    for (size_t i = 0; i < desk->recorded; ++i) {
        if (desk->records[i].backup[0] != '\0') version = 2;
    }
    if (fprintf(file, "V%d %zu %zu\n", version, desk->held, desk->recorded) < 0) return false;
    for (size_t i = 0; i < desk->held; ++i) {
        if (fprintf(file, "H %zu %zu\n", desk->holds[i].lo, desk->holds[i].hi) < 0) return false;
    }
    for (size_t i = 0; i < desk->recorded; ++i) {
        if (!write_receipt(file, &desk->records[i])) return false;
    }
    return true;
}

bool checker_save(const struct checker *desk, const char *path) {
    if (!ticket_label(path)) return false;
    FILE *file = fopen(path, "wx");
    if (file == NULL) return false;
    bool written = write_register(file, desk);
    bool closed = fclose(file) == 0;
    if (!written || !closed) {
        remove(path);
        return false;
    }
    return true;
}

static bool check_paper(const struct reel *reel, const char *paper, bool must_be_clear) {
    struct ticket parsed;
    return ticket_read(paper, &parsed) && ticket_matches(&parsed, reel) &&
           (!must_be_clear || parsed.facts.locked == 0);
}

static bool read_receipt(struct receipt *out, const struct checker *desk, const struct reel *reel,
                         char **words, size_t count, bool v2) {
    bool single = count == 5 && strcmp(words[0], "R") == 0;
    bool paired = v2 && count == 8 && strcmp(words[0], "P") == 0;
    size_t accept;
    size_t winner = 0;
    if ((!single && !paired) || !ticket_label(words[1]) || !roll_size(words[2], 1, &accept) ||
        !roll_size(words[3], desk->held, &out->release_at)) {
        return false;
    }
    const char *primary = words[4];
    if (paired) {
        if (!ticket_policy(words[4]) || !roll_size(words[5], accept, &winner) ||
            !check_paper(reel, words[7], winner == 1)) return false;
        strcpy(out->policy, words[4]);
        strcpy(out->backup, words[7]);
        primary = words[6];
    }
    if (!check_paper(reel, primary, accept == 1 && winner == 0)) return false;
    strcpy(out->id, words[1]);
    strcpy(out->primary, primary);
    out->accepted = accept == 1;
    out->backup_won = winner == 1;
    return true;
}

static bool gather_records(FILE *file, struct checker *desk, const struct reel *reel, size_t count, bool v2) {
    char line[640];
    char *words[8];
    for (size_t i = 0; i < count; ++i) {
        struct receipt record = {0};
        if (roll_line(file, line, sizeof(line), true) != 1 ||
            !read_receipt(&record, desk, reel, words, roll_fields(line, " \r", words, 8), v2)) {
            return false;
        }
        if (desk->recorded != 0 && record.release_at < desk->records[desk->recorded - 1].release_at) {
            return false;
        }
        if (checker_record(desk, &record) == NULL) return false;
    }
    return true;
}

static bool read_register(FILE *file, struct checker *out, const struct reel *reel) {
    char line[128];
    char *words[3];
    size_t holds, records;
    if (roll_line(file, line, sizeof(line), true) != 1 ||
        roll_fields(line, " \r", words, 3) != 3 ||
        (strcmp(words[0], "V1") != 0 && strcmp(words[0], "V2") != 0) ||
        !roll_size(words[1], HOLD_CAP, &holds) || !roll_size(words[2], RECORD_CAP, &records)) {
        return false;
    }
    bool v2 = strcmp(words[0], "V2") == 0;
    for (size_t i = 0; i < holds; ++i) {
        size_t lo, hi;
        if (roll_line(file, line, sizeof(line), true) != 1 ||
            roll_fields(line, " \r", words, 3) != 3 || strcmp(words[0], "H") != 0 ||
            !roll_size(words[1], REEL_CAP, &lo) || !roll_size(words[2], REEL_CAP, &hi) ||
            !checker_hold(out, reel, lo, hi)) return false;
    }
    return gather_records(file, out, reel, records, v2) && fgetc(file) == EOF && !ferror(file);
}

bool checker_restore(struct checker *desk, const struct reel *reel, const char *path) {
    if (!ticket_label(path) || desk->recorded || desk->held) return false;
    FILE *file = fopen(path, "r");
    if (file == NULL) return false;
    struct checker *restored = calloc(1, sizeof(*restored));
    bool loaded = restored != NULL && read_register(file, restored, reel);
    bool closed = fclose(file) == 0;
    if (loaded && closed) *desk = *restored;
    free(restored);
    return loaded && closed;
}
