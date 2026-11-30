# Lab 12 · Producer, Consumer and the Other Tools

**Sergiu Gherasim, FAF-242** · Technical University of Moldova, FCIM · Operating Systems · Laboratory work no. 12

The formatted report is [`report-12.tex`](report-12.tex) (LaTeX, compiles with `LOGO_UTM.png` in the same folder; screenshots in `screenshots/sc-1.png` ... `sc-6.png`).  
The source files are [`prodcons.c`](prodcons.c), [`condvar.c`](condvar.c), [`readers.c`](readers.c), the fixed [`deadlock.c`](deadlock.c), the original [`deadlock-orig.c`](deadlock-orig.c) and the [`Makefile`](Makefile).

All programs were compiled with `gcc -Wall -pthread` on Debian 13 (aarch64) in a UTM virtual machine.

## Purpose of the work

- Solve producer/consumer with two counting semaphores and a mutex
- Solve the ordering problem with a condition variable
- Readers and writers with two semaphores
- Build a deadlock and remove it

## Part 1. Producer and consumer

`./prodcons` printed `put 1..4` (buffer 1..4), then alternating `take`/`put` (buffer 3/4), then `take 5..8` down to 0. Never above 4.

1. **What stops the producer?** `sem_wait(&empty)` (starts at 4 = free slots).
2. **Who waits at the start?** The consumer, in `sem_wait(&full)` (starts at 0).
3. **Mutex before `sem_wait(&empty)`:** after `put 4` the buffer is full; the producer holds the mutex and waits for a free slot, the consumer needs the mutex to take an item: deadlock. `timeout 5` killed it, exit code 124.

## Part 2. Condition variable

```text
$ ./condvar
B: not ready, I sleep
A: message written
B: I read "hello"
```

1. **Who remembers?** The normal variable `ready`; the condition variable only holds the sleeper.
2. **`if` instead of `while`:** same output here (one writer, one reader, no other wake-up).
3. **Why `while`?** A wake-up does not prove the condition: spurious wake-ups, or another waiter took the item first (broadcast), so re-check after waking.

## Part 3. Readers and writers

```text
writer 2 writes 10  (alone)
writer 1 writes 20  (alone)
reader 2 reads 20   (readers inside: 1)
reader 1 reads 20   (readers inside: 2)
reader 3 reads 20   (readers inside: 3)
```

1. **Two lines:** `if (++readers == 1) sem_wait(&room);` (first reader locks out writers) and `if (--readers == 0) sem_post(&room);` (last reader lets them in).
2. **Why `rlock`?** `++readers`/`--readers` are load-add-store; without the lock updates are lost, the counter can be wrong, a writer can enter during a read or a reader can block forever.
3. **Endless readers:** `readers` never reaches 0, `room` is never posted, writer 2 starves.

## Part 4. Deadlock

```text
$ timeout 5 ./deadlock-orig; echo "exit code: $?"
one: I have A, I want B
two: I have B, I want A
exit code: 124
$ timeout 5 ./deadlock; echo "exit code: $?"      (fixed: two() locks A first)
one: I have A, I want B
one: I have both
two: I have B, I want A
two: I have both
done
exit code: 0
```

1. **The circle:** `one` holds A and waits for B; `two` holds B and waits for A.
2. **Without `sleep(1)`, ten runs:** `0 0 124 0 0 0 0 0 124 0`, it hung in 2 of 10. Worse: the bug hides in tests and appears at random.
3. **Same order:** whoever holds B already has A, so nobody holding B can wait for A; no circle can form.
