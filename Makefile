CC     ?= gcc
CFLAGS  = -std=c11 -O2 -Wall -Wextra -pedantic
SRC     = src/main.c src/term.c src/fire.c src/font.c
OBJ     = $(SRC:.c=.o)
HDR     = src/term.h src/fire.h src/font.h

.PHONY: all clean run

all: doomfire

doomfire: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

%.o: %.c $(HDR)
	$(CC) $(CFLAGS) -c $< -o $@

run: doomfire
	./doomfire

clean:
	rm -f doomfire $(OBJ)
