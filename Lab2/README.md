# Lab 2 · System calls on x86

[Operating Systems Laboratory](../) · University of Tehran · Fall 2026

[Assignment](Assignment.pdf) · [Team report](Report.pdf) · [Submission ZIP](Submission.zip)

We added five system calls and used the existing `getpid` call as a reference. A useful starting point is [`arith_test.c`](../arith_test.c). It passes two integers to the kernel and checks the result, so you can follow one request from C to assembly and back.

## Follow a call

1. [`user.h`](../user.h) declares the interface. The arithmetic stub in [`usys.S`](../usys.S) saves `%ebx`, loads the arguments into `%ebx` and `%ecx` and puts the call number in `%eax`.
2. The stub executes `int $T_SYSCALL`. The kernel uses the numbers in [`syscall.h`](../syscall.h) to find the handler in [`syscall.c`](../syscall.c).
3. [`sysproc.c`](../sysproc.c) reads the arguments from the saved registers and computes `(a + b) * (a - b)`. The dispatcher puts the result in `%eax`. The user stub restores `%ebx` before returning.

## What changed in the kernel

| Interface | Implementation |
| --- | --- |
| `get_ancestors(pid)` | [`proc.c`](../proc.c) collects parent IDs under the process table lock and prints the chain after releasing it. The chain ends at `init`. |
| `waitpid(pid)` | [`proc.c`](../proc.c) waits for the requested child even if another exits first. The existing `wait()` now calls `waitpid(-1)` to accept any child. |
| `symlink(target, path)` | [`sysfile.c`](../sysfile.c) stores a target path in a new [inode type](../stat.h). `open` follows up to ten links. [`O_NOFOLLOW`](../fcntl.h) opens the link itself. |
| `mprotect(addr, len, prot)` | [`vm.c`](../vm.c) checks the full range before changing page permissions. [`sysfile.c`](../sysfile.c) checks that `read` can write to the destination buffer. |

The [Makefile](../Makefile) adds six programs to the filesystem image. [`param.h`](../param.h) raises the image size from 1,000 to 2,000 blocks. The combined build keeps [Lab 1’s shell and compression utility](../Lab1/).

## Run the tests

Start `make qemu-nox` from the [root](../). Type each program name at the xv6 prompt. Process IDs vary between runs.

| Program | Expected result |
| --- | --- |
| [`getpid_test`](../getpid_test.c) | Prints the calling process ID. |
| [`arith_test`](../arith_test.c) | Reports `16`, `-16` and `-21` with `(ok)`. |
| [`ancestors_test`](../ancestors_test.c) | Shows a multigeneration chain, a zombie and an orphan adopted by `init`. PID 9999 returns `-1`. |
| [`waitpid_test`](../waitpid_test.c) | Children exit out of order. Each selected wait returns the requested ID. A second wait on the same child returns `-1`. |
| [`symlink_test`](../symlink_test.c) | A chain resolves, a loop and a dangling link fail, and unlinking the link leaves its target intact. |
| [`mprotect_test`](../mprotect_test.c) | Reading a file into a protected page returns `-1`. Restoring write access succeeds. An invalid two-page request leaves the first page writable. |

**Why does `trap 14` appear?** The memory test forks a child that deliberately writes to a read-only page. The kernel stops the child. The parent continues and prints `write after PROT_WRITE: ok`.
