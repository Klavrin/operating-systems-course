# Lab 9 · Watching System Calls with strace

**Sergiu Gherasim, FAF-242** · Technical University of Moldova, FCIM · Operating Systems · Laboratory work no. 9

The formatted report is [`report-9.tex`](report-9.tex) (LaTeX, compiles with `LOGO_UTM.png` in the same folder; screenshots go in `screenshots/sc-1.png` ... `sc-8.png`).  
The source files for this lab are [`syscalls.c`](syscalls.c) and the [`Makefile`](Makefile) (`all`, `syscalls`, `clean`).

All experiments were done on Debian 13 (kernel `6.12.111+deb13-arm64`, aarch64) in a UTM virtual machine, as user `sergiu`, with `strace 6.13` and `gcc 14.2.0`.

## Purpose of the work

- Watch the system calls of a real command (`ls -l`) with `strace` and find the one that prints to the screen
- Write a small C program that uses `open`, `write`, `read`, `close` directly and see each one as a system call
- Count one kind of call with `strace -c` and see how buffering changes the number of `write` calls

## Part 1. The calls of a real command

```text
$ strace -f -e trace=openat,read,write,close ls -l
openat(AT_FDCWD, "/etc/ld.so.cache", O_RDONLY|O_CLOEXEC) = 3
close(3)                                = 0
...
openat(AT_FDCWD, "/etc/passwd", O_RDONLY|O_CLOEXEC) = 4
read(4, "root:x:0:0:root:/root:/bin/bash\n"..., 4096) = 2191
...
write(1, "total 24\n", 9total 24
)          = 9
openat(AT_FDCWD, "/etc/localtime", O_RDONLY|O_CLOEXEC) = 3
...
write(1, "-rw-r--r-- 1 sergiu sergiu    14"..., 55 ... note.txt) = 55
write(1, "-rwxrwxr-x 1 sergiu sergiu 70736"..., 55 ... syscalls) = 55
write(1, "-rw-r--r-- 1 sergiu sergiu  1054"..., 57 ... syscalls.c) = 57
close(1)                                = 0
close(2)                                = 0
+++ exited with 0 +++
```

What `ls -l` does before it prints: the loader opens `ld.so.cache` and the shared libraries (reads the 832-byte ELF header of each), libc loads the locale files (many fail with `ENOENT`), `ls` opens the directory, reads `/etc/passwd`, `/etc/group` and `/etc/localtime` because of `-l`, and prints the listing with one `write(1, ...)` per line (9 + 55 + 55 + 57 = 176 bytes), because stdout is a terminal.

How many calls in total:

```text
$ strace -f -o ls.trace ls -l > /dev/null
$ wc -l < ls.trace
225
$ strace -c -f ls -l > /dev/null
% time     seconds  usecs/call     calls    errors syscall
  0.00    0.000000           0        51        25 openat
  0.00    0.000000           0        32           close
 ...
  0.00    0.000000           0         1           write
100.00    0.000000           0       221        39 total
```

About **220 system calls** (221 in the `-c` summary; the trace has 225 lines because it also has `exit_group`, the `+++ exited +++` line and small run-to-run differences). 51 are `openat`, 25 of them fail. With stdout redirected to `/dev/null` there is only **one** `write`, because the output is fully buffered. The four failed `socket`/`connect` pairs are the C library trying the `nscd` socket, which is not installed.

### Observe

**Which system call does `ls` use to print to the screen? To which descriptor does it write?**

The `write` system call, to file descriptor **1** (standard output): `write(1, "total 24\n", 9) = 9`. On a terminal stdio is line-buffered, so `ls` makes one `write` per line (four here, 176 bytes total). Redirected to a file it makes a single `write`.

## Part 2. A program that calls the kernel directly

`syscalls.c` opens `note.txt` for writing, writes one line, closes it, opens it again for reading and reads the line back (`printf` only reports to the screen).

```text
$ gcc -Wall -Wextra -o syscalls syscalls.c
$ ./syscalls
open returned descriptor 3
write sent 14 bytes
read got 14 bytes: hello, kernel
$ cat note.txt
hello, kernel
```

No warnings. `"hello, kernel\n"` is 13 characters plus the newline: 14 bytes.

```text
$ strace -e trace=openat,write,read,close ./syscalls
...
openat(AT_FDCWD, "note.txt", O_WRONLY|O_CREAT|O_TRUNC, 0644) = 3
write(1, "open returned descriptor 3\n", 27) = 27
write(3, "hello, kernel\n", 14)         = 14
write(1, "write sent 14 bytes\n", 20)   = 20
close(3)                                = 0
openat(AT_FDCWD, "note.txt", O_RDONLY)  = 3
read(3, "hello, kernel\n", 63)          = 14
write(1, "read got 14 bytes: hello, kernel"..., 33) = 33
close(3)                                = 0
+++ exited with 0 +++
```

| C code | System call |
|---|---|
| `open("note.txt", O_CREAT\|O_WRONLY\|O_TRUNC, 0644)` | `openat(AT_FDCWD, "note.txt", ...) = 3` |
| `write(fd, msg, strlen(msg))` | `write(3, "hello, kernel\n", 14) = 14` |
| `close(fd)` | `close(3) = 0` |
| `open("note.txt", O_RDONLY)` | `openat(AT_FDCWD, "note.txt", O_RDONLY) = 3` |
| `read(fd, buf, sizeof(buf) - 1)` | `read(3, "hello, kernel\n", 63) = 14` |
| `close(fd)` | `close(3) = 0` |
| `printf(...)` (3 times) | `write(1, ...)` (3 times) |

Notes: `open` arrives as `openat(AT_FDCWD, ...)`; `read` asks for 63 bytes but gets 14 (the file is that long); descriptor 3 is reused after `close`; `printf` is not a system call, on a terminal it is line buffered so each line is one `write(1, ...)`.

### Observe

**The descriptor returned by the first `openat` is 3, not 0, 1 or 2. Why are those three already taken?**

Every process starts with 0 = standard input, 1 = standard output, 2 = standard error already open. The shell creates them (for an interactive shell they point to the terminal) and they are inherited through `fork` and kept through `exec`. The kernel gives `open` the lowest free number, so the first file gets 3.

## Part 3. Counting one kind of call

```text
$ strace -c ./syscalls
open returned descriptor 3
write sent 14 bytes
read got 14 bytes: hello, kernel
% time     seconds  usecs/call     calls    errors syscall
  0.00    0.000000           0         1         1 faccessat
  0.00    0.000000           0         4           openat
  0.00    0.000000           0         4           close
  0.00    0.000000           0         2           read
  0.00    0.000000           0         4           write
  ...
100.00    0.000000           0        41         1 total
```

The whole program makes **41 calls**; my `main` accounts for only 13, the rest is the cost of starting a dynamically linked C program. The only error is `faccessat` on `/etc/ld.so.preload`.

The number of `write` calls depends on where stdout goes:

```text
$ strace -c -e trace=write ./syscalls
...
100.00    0.000083          20         4           total
$ strace -c -e trace=write ./syscalls | cat
...
100.00    0.000018           9         2           total
```

- Terminal: stdio is **line buffered**, 3 `write(1, ...)` + 1 `write(3, ...)` = **4**.
- Pipe or file: stdio is **fully buffered**, the three messages (27 + 20 + 33 = 80 bytes) leave in one `write(1, ..., 80)` at exit, plus the file write = **2**.

```text
$ strace -c -e trace=openat ls -l > /dev/null
100.00    0.000206           4        51        25 total
$ strace -c -e trace=write seq 1 100000 > /dev/null
100.00    0.000000           0        72           total
```

`seq 1 100000` prints 588 895 bytes but makes only **72** `write` calls: 588 895 / 8192 ≈ 71.9, rounded up to 72. Without buffering it would be 100 000 calls.

## Conclusion

`strace` shows the door between programs and the kernel: a simple `ls -l` makes about 220 system calls and only a few of them, `write(1, ...)` calls, print the result (one per line on a terminal, one in total when redirected). My own program showed a one-to-one match between `open`/`write`/`read`/`close` and the system calls (with `open` arriving as `openat` and `read` returning fewer bytes than requested). The first file got descriptor 3 because 0, 1 and 2 are inherited from the shell. `strace -c` showed that `printf` is not a system call and that stdio buffering changes the count (4 writes on a terminal, 2 through a pipe, 72 instead of 100 000 for `seq`).
