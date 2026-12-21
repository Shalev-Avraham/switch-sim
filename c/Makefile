# Build and run the C test suite.
#   make test            build with gcc and run
#   make test CC=clang   same with clang (CI runs both)

CC      = gcc
CFLAGS  = -std=c11 -g -O1 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror
SAN     = -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all

.PHONY: test clean

test: test_eth_parse
	./test_eth_parse

test_eth_parse: test_eth_parse.c eth_parse.c eth_parse.h
	$(CC) $(CFLAGS) $(SAN) -o $@ test_eth_parse.c eth_parse.c

clean:
	rm -f test_eth_parse
