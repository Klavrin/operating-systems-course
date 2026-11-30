# Lab 10 · Add a System Call, trace (xv6)

**Sergiu Gherasim, FAF-242** · Technical University of Moldova, FCIM · Operating Systems · Laboratory work no. 10

The formatted report is [`report-10.tex`](report-10.tex) (LaTeX, compiles with `LOGO_UTM.png` in the same folder; screenshots in `screenshots/sc-1.png` ... `sc-3.png`).  
The source files are [`trace.c`](trace.c) and [`kernel-changes.diff`](kernel-changes.diff) (kernel and header changes; the Makefile change is the `UPROGS` line below).

## Purpose of the work

- Add the system call `trace` (number 23) to xv6, following it from user space to the kernel
- Print every selected system call of a process with `printk`, using a per-process mask
- Experiment with the mask

```make
	$U/_zombie\
	$U/_trace\
```

## Parts 1 and 2

Number 23 in `kernel/syscall.h`, `int trace(int);` in `user/user.h`, `entry("trace");` in `user/usys.pl`, `user/trace.c`; then `int trace_mask;` in `struct proc`, `sys_trace()` in `kernel/sysproc.c`, the table entry and the table of names in `kernel/syscall.c`, the print after the call, and `np->trace_mask = p->trace_mask;` in `fork()`.

```text
$ trace 32 grep hello README
3: syscall read -> 1023
3: syscall read -> 965
3: syscall read -> 453
3: syscall read -> 0
```

1023 + 965 + 453 = 2441, the size of README.

## Part 3

```text
$ trace 2147483647 grep hello README
4: syscall trace -> 0
4: syscall exec -> 3
4: syscall open -> 3
4: syscall read -> 1023 / 965 / 453 / 0
4: syscall close -> 0
$ trace 2 usertests forkforkfork     (pids 3, 4, 5, 6, 7 print; last: fork -> -1)
$ trace 65536 echo hi
hi3: syscall write -> 2

3: syscall write -> 1
$ trace 2129920 grep hello README
4: syscall open -> 3
4: syscall close -> 0
```

### Observe

1. **Why only read?** Mask 32 = 2^5 and 5 is `SYS_read`; the kernel prints only when `(trace_mask >> num) & 1`, so open (15) and close (21) are filtered out.
2. **Which line lets three pids print?** `np->trace_mask = p->trace_mask;` in `fork()` (kernel/proc.c): children inherit the mask.
3. **Why is the trace line between "hi" and the newline?** `echo` calls `write` twice (the text, then the newline); the kernel prints the trace after each call returns.
4. **Mask for open and close only:** 2^15 + 2^21 = 32768 + 2097152 = **2129920**.
