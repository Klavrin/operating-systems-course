CC = gcc
CFLAGS = -Wall -Wextra

all: syscalls

syscalls: syscalls.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f syscalls note.txt *.trace
