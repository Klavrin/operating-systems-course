# Lab 11 · The Race and the Semaphore

**Sergiu Gherasim, FAF-242** · Technical University of Moldova, FCIM · Operating Systems · Laboratory work no. 11

The formatted report is [`report-11.tex`](report-11.tex) (LaTeX, compiles with `LOGO_UTM.png` in the same folder; screenshots in `screenshots/sc-1.png` ... `sc-6.png`).  
The source files are [`race.c`](race.c), [`mutex.c`](mutex.c), [`sem.c`](sem.c), [`order.c`](order.c), [`parking.c`](parking.c), the optional [`atomic.c`](atomic.c) and the [`Makefile`](Makefile).

All programs were compiled with `gcc -Wall -pthread` (no `-O2`) on Debian 13 (aarch64) in a UTM virtual machine.

## Purpose of the work

- See a race condition: two threads add to one counter without protection
- Fix it with a mutex and with a semaphore that starts at 1
- Use a semaphore as a signal (start 0) and as a counter (start 3, the parking lot)

## Part 1. The race

```text
$ ./race
counter = 1091893 (expected 2000000)
counter = 1030773 (expected 2000000)
counter = 1031751 (expected 2000000)
```

1. **Three steps of `counter++`:** load the value from memory into a register, add 1, store the register back.
2. **Lost addition:** A loads 5; B loads 5, adds, stores 6; A adds to its old 5 and stores 6. Two additions, the counter grew by one.
3. **Different every run:** the interleaving of the threads depends on scheduling and timing, so the number of lost additions changes.

## Part 2. Mutex and semaphore

`mutex` and `sem` printed `counter = 2000000` in all six runs. Times: race 0.006 s (wrong), mutex 0.067 s, sem 0.047 s, atomic 0.051 s.

1. **Always 2 000 000?** Yes, only one thread at a time is in the critical section.
2. **`sem_init(&s, 0, 2)`:** both threads pass `sem_wait` together, the lock is gone: results 1893108, 1952853, 1946769, 1951434, 1952903 (wrong).
3. **Why slower?** Every addition needs a lock and an unlock, and a thread may have to wait (even sleep in the kernel) for the other, so the threads cannot run in parallel in the critical section.

## Part 3. Signal

```text
$ ./order                           $ ./order1   (start value 1)
B: waiting for the message...       B: waiting for the message...
A: message written                  B: I read ""
B: I read "hello"                   A: message written
```

1. **Start value 1:** B reads an empty string, because the door is already open: B's `sem_wait` succeeds at once, before A has written.
2. **Start value 0:** "nothing is ready yet", a closed door that blocks the waiter until another thread posts.

## Part 4. Parking lot

The largest `inside` is **3**, guaranteed by `sem_wait(&places)` with the start value `PLACES = 3`. With `PLACES 1` the semaphore becomes a lock (one car at a time, `inside` is 0 or 1).

Optional `atomic.c`: `atomic_fetch_add` is one indivisible step; result 2000000 in 0.051 s.
