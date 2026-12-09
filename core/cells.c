#include "cells.h"

#include <string.h>

static bool accumulate(const char *text,unsigned base,uint64_t *out) {
    uint64_t value = 0;
    if (*text == '\0') return false;
    for (const unsigned char *symbol=(const unsigned char *)text; *symbol!='\0'; ++symbol) {
        unsigned digit;
        if (*symbol >= '0' && *symbol <= '9') digit = *symbol - '0';
        else if (*symbol >= 'a' && *symbol <= 'f') digit = *symbol - 'a' + 10;
        else return false;
        if (digit >= base || value > (UINT64_MAX - digit) / base) return false;
        value = value * base + digit;
    }
    *out = value;
    return true;
}

bool roll_size(const char *text,size_t maximum,size_t *out) {
    uint64_t parsed;
    if (!roll_decimal(text,&parsed) || parsed > maximum) return false;
    *out = (size_t)parsed;
    return true;
}

bool roll_decimal(const char *text,uint64_t *out) {
    return accumulate(text,10,out);
}

bool roll_hex(const char *text,uint64_t *out) {
    return strlen(text) == 16 && accumulate(text,16,out);
}

size_t roll_fields(char *line,const char *separators,char **out,size_t capacity) {
    size_t count = 0;
    line += strspn(line,separators);
    while (*line != '\0') {
        if (count == capacity) return count+1;
        out[count++] = line;
        line += strcspn(line,separators);
        if (*line != '\0') {
            *line++ = '\0';
            line += strspn(line,separators);
        }
    }
    return count;
}

int roll_line(FILE *file, char *out, size_t capacity, bool require_newline) {
    size_t used = 0;
    bool invalid = false;
    int next;
    while ((next = fgetc(file)) != EOF && next != '\n') {
        if (used + 1 == capacity || next == 0) {
            invalid = true;
        } else {
            out[used++] = (char)next;
        }
    }
    if (invalid || ferror(file)) return -1;
    if (next == EOF && used == 0) return 0;
    if (next == EOF && require_newline) return -1;
    out[used] = '\0';
    return 1;
}
