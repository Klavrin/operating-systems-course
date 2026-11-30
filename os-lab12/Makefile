CC = gcc
CFLAGS = -Wall -pthread

PROGS = prodcons condvar readers deadlock deadlock-orig

all: $(PROGS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(PROGS) prodcons-swap condvar-if nosleep
