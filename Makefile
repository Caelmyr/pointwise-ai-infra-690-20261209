CC ?= cc
CFLAGS ?= -O2
SOURCES = core/cells.c main.c core/reel/load.c core/reel/measure.c core/reel/geometry.c core/ticket/choose.c core/ticket/wire.c core/review/window.c core/review/archive.c core/review/registry.c
HEADERS = core/cells.h core/reel/reel.h core/ticket/ticket.h core/review/window.h core/review/registry.h

rollrelay: $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) -std=c11 -Wall -Wextra -Werror -pedantic $(SOURCES) -o $@

clean:
	rm -f rollrelay

.PHONY: clean
