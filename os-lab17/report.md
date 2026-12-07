# Lab 17 · Threads Share Memory, and Race (Linux)

**Sergiu Gherasim, FAF-242** · Operating Systems · Laboratory work no. 17

Files: `fire.c` (the handout program), `fire4.c` (Part 2, four threads), `fire-mutex.c` (a preview of the fix, not required), screenshots in `screenshots/sc-1.png` ... `sc-4.png`. The formatted report is `report-17.tex`. Everything was run in the Debian 13 virtual machine (UTM, 6 CPUs, `gcc -Wall -Wextra -pthread`, no warnings).

## Results

| Run | Threads | Expected | Counter | Lost |
|---|---|---|---|---|
| fire #1 | 2 | 2000000 | 1142193 | 857807 |
| fire #2 | 2 | 2000000 | 1043569 | 956431 |
| fire #3 | 2 | 2000000 | 1034121 | 965879 |
| fire4 #1 | 4 | 4000000 | 2049830 | 1950170 |
| fire4 #2 | 4 | 4000000 | 1831058 | 2168942 |
| fire4 #3 | 4 | 4000000 | 1704524 | 2295476 |
| fire-mutex (x2) | 4 | 4000000 | 4000000 | 0 |

Eight more runs of `./fire` (screenshot 4) gave 1042856, 1999435, 1024384, 1048704, 1084362, 1347167, 1017199 and 1026745: every run lost updates, and no two runs gave the same number.

## Observe 1. Thread 2 prints a non-zero counter at the start. What does that prove about the memory of the two threads?

In run 3 of screenshot 1 thread 2 printed `counter = 22360` while it had not added anything yet: that number was written by thread 1. So both threads read and write the **same variable at the same address**: threads of one process share the whole memory (globals, heap), and a change made by one thread is visible to the other at once, with no copy and no message. (Thread 1 printed 0 and thread 2 printed 0 in the other runs only because thread 2 started before thread 1 had added anything.) In the first try, thread 2 once printed exactly 1000000: thread 1 had already finished, which also proves it saw thread 1's work.

## Observe 2. Why is the final counter less than 2000000, and different each run? Explain with the three steps of `counter++`.

`counter++` is not one step but three: **(1) load** `counter` from memory into a register, **(2) add** 1 in the register, **(3) store** the register back to memory. Two threads can interleave these steps:

```
thread 1: load counter  -> r = 500
thread 2: load counter  -> r = 500      (thread 1 has not stored yet)
thread 1: add, store    -> counter = 501
thread 2: add, store    -> counter = 501   (should be 502: one increment is lost)
```

Both threads read the same old value, so two increments produce only one. This happens at random places, depending on exactly when the scheduler runs each thread on each CPU, so the number of lost updates changes every run (here about 1.0 to 1.35 million of 2 million). The total can never be more than 2000000, because no increment can be created, only overwritten.

## Part 2. Four threads

With 4 threads (`fire4.c`) the loss gets bigger: 1.95 to 2.30 million lost updates of 4 million (49% to 57%), against 0.86 to 0.97 million of 2 million (43% to 48%) with two threads. More threads touching the same variable means more overlapping read-add-write sequences, so a bigger share of the increments is overwritten.

## Observe 3. In one sentence: what single idea would stop the lost updates?

**Mutual exclusion:** make the three steps of `counter++` a critical section protected by a lock (mutex), so only one thread at a time can load-add-store the counter and the others wait. (As a preview, `fire-mutex.c` does this with `pthread_mutex_lock/unlock` and gives exactly 4000000 in both runs of screenshot 3; building the lock myself is next week's work.)
