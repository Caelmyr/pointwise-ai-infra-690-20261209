#ifndef ROLL_NUMBERS_H
#define ROLL_NUMBERS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

bool roll_size(const char *text, size_t maximum, size_t *out);
bool roll_decimal(const char *text, uint64_t *out);
bool roll_hex(const char *text, uint64_t *out);
size_t roll_fields(char *line, const char *separators, char **out, size_t capacity);

/* Return 1 for a line, 0 at clean end, and -1 for a rejected frame. */
int roll_line(FILE *file, char *out, size_t capacity, bool require_newline);

#endif
