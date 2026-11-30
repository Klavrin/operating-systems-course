CC = gcc
CFLAGS = -Wall -pthread

PROGS = race mutex sem order parking atomic

all: $(PROGS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(PROGS) sem2 order1 plot1
