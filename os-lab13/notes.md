# Lab 13 · Semaphores in Your Own Kernel (xv6)

**Sergiu Gherasim, FAF-242** · Technical University of Moldova, FCIM · Operating Systems · Laboratory work no. 13

The formatted report is [`report-13.tex`](report-13.tex) (LaTeX, compiles with `LOGO_UTM.png` in the same folder; screenshots in `screenshots/sc-1.png` ... `sc-4.png`).  
The source files are [`sem.c`](sem.c) (new `kernel/sem.c`), [`semtest.c`](semtest.c), [`mix.c`](mix.c) and [`kernel-changes.diff`](kernel-changes.diff) (syscall numbers, table, user header, stubs and the `Makefile` lines).

## Purpose of the work

- Build counting semaphores in the xv6 kernel as three system calls: `sem_init` (24), `sem_down` (25), `sem_up` (26)
- Test them with `semtest` (order and ping-pong) and `mix` (a semaphore as a lock)

```make
	$U/_zombie\
	$U/_semtest\
	$U/_mix\
```
and in `OBJS`, after `$K/sysproc.o \`: `$K/sem.o \`.

## Part 1. Check 1

```text
$ semtest
3 semtest: unknown sys call 24
4 semtest: unknown sys call 25
child: I ran after the parent
parent: done, I let the child go
...
```

## Part 2. Check 2

```text
$ semtest
parent: done, I let the child go
child: I ran after the parent
ping 1
  pong 1
ping 2
  pong 2
ping 3
  pong 3
semtest: OK
```

The child waited asleep in `sem_down(0)` although the parent waited 10 ticks.

## Part 3. mix

`mix` (no lock) printed mixed lines like `AAbAbAbAAAAAAAAAAAAAAAAbAbAbAbbbb...`; `mix lock` printed five whole `A` lines and five whole `b` lines.

### Observe

1. **Why mixed?** One line = 31 `write(1, p, 1)` calls (30 letters + newline); the other process, on another CPU, writes in between.
2. **Critical section:** `sem_down(3);` before and `sem_up(3);` after the inner loop of `lines()`.
3. **`while`, not `if`:** `wakeup` wakes all sleepers but `sem_up` adds one unit; the first takes it, the others find 0 again and must sleep again.
4. **Sleeping with the spinlock:** `sem_up` needs the same lock and could never run to wake the sleeper (deadlock, spinning CPU); a kernel must not sleep holding a spinlock. So: `sleep_prepare`, `release`, `sleep()`.
