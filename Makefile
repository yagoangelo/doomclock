CC     ?= gcc
CFLAGS  = -std=c11 -O2 -Wall -Wextra -pedantic
SRC     = src/main.c src/term.c src/fire.c src/font.c src/timer.c src/theme.c
OBJ     = $(SRC:.c=.o)
HDR     = src/term.h src/fire.h src/font.h src/timer.h src/theme.h

.PHONY: all clean run test

all: doomfire

doomfire: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

%.o: %.c $(HDR)
	$(CC) $(CFLAGS) -c $< -o $@

run: doomfire
	./doomfire

clean:
	rm -f doomfire $(OBJ) tests/test_timer

tests/test_timer: tests/test_timer.c src/timer.c src/theme.c src/font.c src/fire.c $(HDR)
	$(CC) $(CFLAGS) -Isrc -o $@ tests/test_timer.c src/timer.c src/theme.c src/font.c src/fire.c

test: doomfire tests/test_timer
	./tests/test_timer
	python3 tests/test_cli.py
	python3 tests/test_terminal.py
