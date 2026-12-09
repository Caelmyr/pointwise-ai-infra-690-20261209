#include "reel.h"

#include <stdlib.h>

/*
 * Block summaries split each step's residue chains into SUMMARY_BLOCK-sized
 * pieces. Every cell sampled by one (lo, hi, step) request belongs to the
 * single residue chain r = lo % step, so a range answer is two chain-local
 * prefixes. Each prefix is one block boundary plus an edge scan of at most
 * SUMMARY_BLOCK - 1 raw cells, keeping query cost bounded for every step while
 * each step's table stays small enough to retain all 255 possible steps.
 */

static size_t chain_cells(const struct reel *reel, size_t step, size_t residue) {
    if (residue >= reel->length) return 0;
    return (reel->length - 1 - residue) / step + 1;
}

/* Block boundary entries: one before block zero and one after each full block. */
static size_t chain_entries(size_t cells) {
    return cells == 0 ? 0 : cells / SUMMARY_BLOCK + 1;
}

struct edge_measures {
    uint64_t ink;
    uint64_t witness;
    size_t locked;
};

static struct edge_measures scan_edge(const unsigned char *cells, size_t position,
                                      size_t step, size_t remaining) {
    struct edge_measures result = {0};
    for (size_t count = 0; count < remaining; ++count, position += step) {
        uint32_t code = cells[position] & 127u;
        result.ink += code;
        result.witness += (uint64_t)(position + 1) * code;
        result.locked += cells[position] >> 7;
    }
    return result;
}

/* Sum of the first index cells of one residue chain. */
static struct edge_measures chain_prefix(const struct reel *reel,
                                         const struct step_summary *summary,
                                         size_t residue, size_t index) {
    size_t block = index / SUMMARY_BLOCK;
    size_t inside = index % SUMMARY_BLOCK;
    size_t at = summary->offset[residue] + block;
    struct edge_measures result = {
        summary->ink[at], summary->witness[at], summary->locked[at],
    };
    size_t position = residue + block * SUMMARY_BLOCK * summary->step;
    struct edge_measures tail = scan_edge(reel->cells, position, summary->step, inside);
    result.ink += tail.ink;
    result.witness += tail.witness;
    result.locked += tail.locked;
    return result;
}

static bool build_summary(struct reel *reel, size_t step) {
    size_t residues = step;
    size_t *offset = calloc(residues + 1, sizeof(*offset));
    if (offset == NULL) return false;
    size_t total = 0;
    for (size_t residue = 0; residue < residues; ++residue) {
        offset[residue] = total;
        total += chain_entries(chain_cells(reel, step, residue));
    }
    offset[residues] = total;

    uint32_t *ink = calloc(total, sizeof(*ink));
    uint32_t *locked = calloc(total, sizeof(*locked));
    uint64_t *witness = calloc(total, sizeof(*witness));
    if (ink == NULL || locked == NULL || witness == NULL) {
        free(offset);
        free(ink);
        free(locked);
        free(witness);
        return false;
    }
    for (size_t residue = 0; residue < residues; ++residue) {
        size_t at = offset[residue];
        uint32_t sum_ink = 0;
        size_t sum_locked = 0;
        uint64_t sum_witness = 0;
        size_t seen = 0;
        for (size_t position = residue; position < reel->length; position += step) {
            if (seen % SUMMARY_BLOCK == 0) {
                ink[at] = sum_ink;
                locked[at] = sum_locked;
                witness[at] = sum_witness;
                ++at;
            }
            uint32_t code = reel->cells[position] & 127u;
            sum_ink += code;
            sum_witness += (uint64_t)(position + 1) * code;
            sum_locked += reel->cells[position] >> 7;
            ++seen;
        }
        if (seen != 0 && seen % SUMMARY_BLOCK == 0) {
            ink[at] = sum_ink;
            locked[at] = sum_locked;
            witness[at] = sum_witness;
        }
    }
    struct step_summary *summary = &reel->summaries[step];
    free(summary->offset);
    free(summary->ink);
    free(summary->locked);
    free(summary->witness);
    summary->step = step;
    summary->entries = total;
    summary->offset = offset;
    summary->ink = ink;
    summary->locked = locked;
    summary->witness = witness;
    return true;
}

static const struct step_summary *summary_for(struct reel *reel, size_t step) {
    struct step_summary *summary = &reel->summaries[step];
    if (summary->step == 0 && !build_summary(reel, step)) return NULL;
    return summary;
}

struct measures reel_measure(const struct reel *reel, size_t lo, size_t hi, size_t step) {
    /* Summary tables are memoized scratch space; measuring stays logically const. */
    const struct step_summary *summary = summary_for((struct reel *)reel, step);
    if (summary == NULL) {
        struct measures fallback = {0};
        for (size_t index = lo; index < hi; index += step) {
            uint32_t code = reel->cells[index] & 127u;
            fallback.ink += code;
            fallback.witness += (uint64_t)(index + 1) * code;
            fallback.locked += reel->cells[index] >> 7;
        }
        return fallback;
    }
    size_t residue = lo % step;
    size_t first = (lo - residue) / step;
    size_t last_count = (hi - 1 - residue) / step + 1;
    struct edge_measures right = chain_prefix(reel, summary, residue, last_count);
    struct edge_measures left = chain_prefix(reel, summary, residue, first);
    struct measures result;
    result.ink = right.ink - left.ink;
    result.witness = right.witness - left.witness;
    result.locked = right.locked - left.locked;
    return result;
}

bool reel_same(const struct measures *a, const struct measures *b) {
    return a->ink == b->ink && a->witness == b->witness && a->locked == b->locked;
}
