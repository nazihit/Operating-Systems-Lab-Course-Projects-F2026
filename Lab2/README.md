# Lab 2 · System calls on x86

[Operating Systems Laboratory](../) · University of Tehran · Fall 2026

[Description · 18 pages](Description.pdf) · [Team report · 47 pages](Report.pdf) · [Submission ZIP](Submission.zip) · [Lab 2 commit](https://github.com/nazihit/Operating-Systems-Lab-Course-Projects-F2026/commit/666b158725c8244a7b71da58e35de254f9854fc0)

## From a user program to the kernel

We traced the existing `getpid` call in GDB, then added five system calls and six user programs. The first exercise shows how arguments cross the user–kernel boundary. The others change process management, page permissions and filesystem behavior.

1. [`user.h`](../Source/user.h) declares the interface. For the arithmetic call, [`usys.S`](../Source/usys.S) saves `%ebx`, loads two arguments into `%ebx` and `%ecx` and puts the call number in `%eax`.
2. The stub executes `int $T_SYSCALL`. [`trapasm.S`](../Source/trapasm.S) saves the registers and [`trap.c`](../Source/trap.c) transfers control to [`syscall.c`](../Source/syscall.c).
3. The dispatcher chooses a handler using the number in [`syscall.h`](../Source/syscall.h). It places the return value in the saved `%eax` register. The arithmetic stub restores `%ebx` as it returns to the caller.

The [report](Report.pdf) covers the calling convention and trap frame on pages **1–9**. Pages **10–14** show how we distinguished `getpid` from other system calls using breakpoints and the saved registers.

## What we implemented

| Call | Behavior and source | Report pages |
| --- | --- | --- |
| `simple_arithmetic_syscall(a, b)` | [`sysproc.c`](../Source/sysproc.c) reads two saved registers and computes `(a + b) * (a - b)`. | 15–18 |
| `mprotect(addr, len, prot)` | [`vm.c`](../Source/vm.c) validates the full range before changing any writable bits. [`sysfile.c`](../Source/sysfile.c) also checks whether `read` can write into the caller’s buffer. | 19–28 |
| `waitpid(pid)` | [`proc.c`](../Source/proc.c) waits for a chosen child even if another exits first. The existing `wait()` uses `waitpid(-1)` to collect any child. | 28–32 |
| `symlink(target, path)` | [`sysfile.c`](../Source/sysfile.c) stores a pathname in a [symbolic-link inode](../Source/stat.h). `open` follows up to ten links. [`O_NOFOLLOW`](../Source/fcntl.h) opens the link itself. | 33–38 |
| `get_ancestors(pid)` | [`proc.c`](../Source/proc.c) records the parent chain under the process table lock, then releases it before printing the path to `init`. | 38–42 |

## Run the tests

Start `make -C Source qemu-nox` from the repository root. At the xv6 prompt, type the program names individually. Process IDs vary between runs.

| Program | What to look for |
| --- | --- |
| [`getpid_test`](../Source/getpid_test.c) | Prints the calling process ID. |
| [`arith_test`](../Source/arith_test.c) | Reports `16`, `-16` and `-21` with `(ok)`. |
| [`mprotect_test`](../Source/mprotect_test.c) | Reading a file into a protected page returns `-1`. Restoring write access succeeds. An invalid two-page request leaves the first page writable. |
| [`waitpid_test`](../Source/waitpid_test.c) | The children exit out of order. Each selected wait returns the requested ID. A second wait on the same child returns `-1`. |
| [`symlink_test`](../Source/symlink_test.c) | A chain resolves, dangling links and loops fail, and deleting a link leaves its target intact. |
| [`ancestors_test`](../Source/ancestors_test.c) | Shows three generations, a zombie and an orphan adopted by `init`. PID 9999 returns `-1`. |

**Why does `trap 14` appear?** The memory test forks a child that deliberately writes to a read-only page. The kernel stops the child. The parent continues and prints `write after PROT_WRITE: ok`.

## Integration and regression testing

Adding six programs to the [Makefile](../Source/Makefile) left too little space for the large-file test. We increased `FSSIZE` from 1,000 to 2,000 blocks in [`param.h`](../Source/param.h). The combined image also keeps the [Lab 1](../Lab1/) shell and compression utility.

On a fresh filesystem image, run [`usertests`](../Source/usertests.c) at the xv6 prompt. The suite ends with `ALL TESTS PASSED`. Pages **43–44** of the [report](Report.pdf) show the regression run. Pages **45–47** document the original team branches and references. For the final call numbers, see [`syscall.h`](../Source/syscall.h).
