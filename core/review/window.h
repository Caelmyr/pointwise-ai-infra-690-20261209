#ifndef ROLL_REVIEW_H
#define ROLL_REVIEW_H

#include "registry.h"

bool checker_hold(struct checker *desk, const struct reel *reel, size_t lo, size_t hi);
const struct receipt *checker_read(struct checker *desk, const struct reel *reel,
                                   const char *id,const char *raw);
const struct receipt *checker_take(struct checker *desk, const struct reel *reel,
                                   const char *id, const char *policy, const char *primary, const char *backup);
bool checker_save(const struct checker *desk,const char *path);
bool checker_restore(struct checker *desk,const struct reel *reel,const char *path);
void checker_print(const struct receipt *receipt);

#endif
