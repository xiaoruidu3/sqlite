CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -pedantic -g

SRC = minisqlite.c ms_parser.c ms_vm.c ms_database.c
OBJ = $(SRC:.c=.o)

.PHONY: all clean

all: minisqlite

minisqlite: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f minisqlite $(OBJ)
