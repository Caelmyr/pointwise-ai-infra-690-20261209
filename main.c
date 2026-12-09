#include "core/cells.h"
#include "core/reel/reel.h"
#include "core/ticket/ticket.h"
#include "core/review/window.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_CAP 768u
#define WORD_CAP 12u

static bool offer_read(char **words,struct offer *offer) {
    if (!roll_size(words[0],REEL_CAP,&offer->lo) || !roll_size(words[1],REEL_CAP,&offer->hi) || !ticket_label(words[2])) {
        return false;
    }
    offer->step = 1;
    strcpy(offer->label,words[2]);
    return true;
}

static bool print_ticket(const struct ticket *ticket) {
    char value[TICKET_CAP];
    if (!ticket_print(ticket,value)) return false;
    printf("receipt %s %s\n",ticket->facts.locked ? "held" : "ready",value);
    return true;
}

static bool publish(const struct reel *reel,char **words,size_t count) {
    struct offer left;
    struct offer right;
    struct ticket printed;
    if (count == 4 && strcmp(words[0],"window") == 0 && offer_read(words+1,&left) &&
        ticket_pack(reel,&left,&printed)) {
        return print_ticket(&printed);
    }
    if (count == 5 && strcmp(words[0], "sample") == 0 && offer_read(words + 2, &left) &&
        roll_size(words[1], STEP_CAP, &left.step) && ticket_pack(reel, &left, &printed)) {
        return print_ticket(&printed);
    }
    if (count == 8 && strcmp(words[0],"lend") == 0 && offer_read(words+2,&left) &&
        offer_read(words+5,&right) && ticket_pick(reel,&left,&right,words[1],&printed)) {
        return print_ticket(&printed);
    }
    return false;
}

static bool examine(struct checker *desk,const struct reel *reel,char **words,size_t count) {
    size_t lo,hi;
    if (count == 3 && strcmp(words[0],"hold") == 0 && roll_size(words[1],REEL_CAP,&lo) && roll_size(words[2],REEL_CAP,&hi) &&
        checker_hold(desk,reel,lo,hi)) {
        printf("hold %zu %zu %zu\n",desk->held,lo,hi);
        return true;
    }
    if (count == 2 && strcmp(words[0],"archive") == 0 && checker_save(desk,words[1])) {
        printf("archive %zu %zu %s\n",desk->held,desk->recorded,words[1]);
        return true;
    }
    if (count == 2 && strcmp(words[0],"restore") == 0 && checker_restore(desk,reel,words[1])) {
        printf("restore %zu %zu %s\n",desk->held,desk->recorded,words[1]);
        return true;
    }
    const struct receipt *out = NULL;
    if (count == 3 && strcmp(words[0],"check") == 0) {
        out = checker_read(desk,reel,words[1],words[2]);
    } else if (count == 5 && strcmp(words[0], "take") == 0) {
        out = checker_take(desk, reel, words[1], words[2], words[3], words[4]);
    } else if (count == 2 && strcmp(words[0],"history") == 0) {
        out = checker_find(desk,words[1]);
    }
    if (out == NULL) return false;
    checker_print(out);
    return true;
}

int main(int argc,char **argv) {
    if (argc != 3 || (strcmp(argv[1],"desk") != 0 && strcmp(argv[1],"check") != 0)) {
        fprintf(stderr,"usage: rollrelay desk|check original.reel\n");
        return 2;
    }
    struct reel source;
    if (!reel_open(&source,argv[2])) {
        fprintf(stderr,"could not read original reel\n");
        return 2;
    }
    const struct reel *reel = &source;
    bool scanning = strcmp(argv[1],"check") == 0;
    struct checker *desk = scanning ? calloc(1, sizeof(*desk)) : NULL;
    if (scanning && desk == NULL) {
        fprintf(stderr, "could not open check register\n");
        reel_close(&source);
        return 2;
    }
    char line[LINE_CAP];
    char *words[WORD_CAP];
    while (!ferror(stdin)) {
        int framing = roll_line(stdin, line, sizeof(line), false);
        if (framing == 0) break;
        if (framing < 0) {
            puts("error invalid command frame");
        } else {
            size_t count = roll_fields(line, " \t\r", words, WORD_CAP);
            if (count == 0) continue;
            bool handled = count <= WORD_CAP && (scanning ? examine(desk,reel,words,count) : publish(reel,words,count));
            if (!handled) puts("error invalid command or receipt");
        }
        if (fflush(stdout) != 0) break;
    }
    free(desk);
    reel_close(&source);
    return ferror(stdin) || ferror(stdout) ? 2 : 0;
}
