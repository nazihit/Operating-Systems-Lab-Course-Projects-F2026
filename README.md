# Operating Systems Laboratory · xv6 on x86

**University of Tehran** · Fall 2026 (پاییز ۱۴۰۵)

We extended the x86 edition of MIT’s xv6 in two steps. First we made the shell remember and edit commands. Then we added five system calls, including one that lets a process mark a page read-only.

The complete kernel, user programs and [Makefile](Makefile) live at the repository root. Each lab folder explains the changes and links to the code.

| Lab | What to try | Materials |
| --- | --- | --- |
| [Lab 0 · Starting point](Lab0/) | Follow the boot path from the kernel to the first shell prompt. | [MIT source](https://github.com/mit-pdos/xv6-public/tree/eeb7b415dbcb12cc362d0783e41c3d1f44066b17) |
| [Lab 1 · Shell and console](Lab1/) | Edit commands, recall history and compress files with run-length encoding. | [Assignment](Lab1/Assignment.pdf) · [Report](Lab1/Report.pdf) · [Submission](Lab1/Submission.zip) |
| [Lab 2 · System calls](Lab2/) | Trace process ancestry, wait for a specific child, follow symbolic links and change page permissions. | [Assignment](Lab2/Assignment.pdf) · [Report](Lab2/Report.pdf) · [Submission](Lab2/Submission.zip) |

## Run xv6

On Linux, install Make, GCC and binutils with 32-bit x86 support, Perl and QEMU for x86. From the repository root, run `make qemu-nox`. At the xv6 `$` prompt, enter these commands one line at a time.

```text
alias calc=arith_test
calc
!!
```

The Lab 1 shell expands `calc` and repeats it with `!!`. Each run calls the Lab 2 kernel and prints `16`, `-16` and `-21` with an `(ok)` beside each result. To exit QEMU, press **Ctrl+A**, release both keys, then press **X**.

## Review the changes

The two submissions started from the same x86 codebase. This fork puts them in sequence so one kernel runs both labs. The ZIPs preserve the individual submissions, including the original build files, with embedded Git directories removed.

1. [Lab 1 commit](https://github.com/nazihit/Operating-Systems-Lab-Course-Projects-F2026/commit/a22dfc859b68ca993c9f4f28683c101b7e12afcd) adds the console, shell and `rle` utility to [MIT’s version](https://github.com/mit-pdos/xv6-public/tree/eeb7b415dbcb12cc362d0783e41c3d1f44066b17).
2. [Lab 2 changes](https://github.com/nazihit/Operating-Systems-Lab-Course-Projects-F2026/compare/a22dfc859b68ca993c9f4f28683c101b7e12afcd...main) add the system calls and six test programs while keeping `rle` in the filesystem image.

To inspect just the second lab’s kernel and user code, run `git diff a22dfc859 main -- '*.c' '*.h' usys.S Makefile`.

## Credits

The submitted work credits Faeze Mohammadi, Zahra Dodangeh and Fateme Nazariyar. See the original [xv6 notes](README) and [license](LICENSE) for upstream authors and acknowledgments.
