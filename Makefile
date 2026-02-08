CC      := clang
CFLAGS  := -Wall -Wextra -Wpedantic -std=c11 -O2
LDFLAGS := 
PTHREAD := -pthread

.PHONY: all clean

all: hash_view bruteforce

hash_view: hash_view.c
	$(CC) $(CFLAGS) $< -o $@

bruteforce: bruteforce.c
	$(CC) $(CFLAGS) $(PTHREAD) $< -o $@

clean:
	rm -f hash_view bruteforce
