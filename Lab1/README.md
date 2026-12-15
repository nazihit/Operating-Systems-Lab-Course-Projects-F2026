# Lab 1 · Console, shell and file compression

[Operating Systems Laboratory](../) · University of Tehran · Fall 2026

[Description · 17 pages](Description.pdf) · [Team report · 35 pages](Report.pdf) · [Submission ZIP](Submission.zip) · [Lab 1 commit](https://github.com/nazihit/Operating-Systems-Lab-Course-Projects-F2026/commit/a22dfc859b68ca993c9f4f28683c101b7e12afcd)

## What we built

We made it possible to edit a line before pressing Enter and recall the command afterwards. We also wrote a user program that compresses files a block at a time. To understand how xv6 runs these programs, we inspected the boot loader and traced console input in GDB.

| Component | Implementation | Report pages |
| --- | --- | --- |
| Kernel and boot message | We studied process states, pipes, `fork` and `exec`, inspected the build commands and added a team banner after console and UART initialization in [`main.c`](../Source/main.c). | 2–5 |
| Line editing | [`console.c`](../Source/console.c) tracks the cursor, a selection and a copy buffer. Replacing text shifts the suffix, checks the available space and redraws the line. | 5–7 |
| Aliases and history | [`sh.c`](../Source/sh.c) keeps ten aliases and the last ten commands. Event numbers increase even when the history buffer wraps. The shell expands history before looking up an alias. | 7–10 |
| File compression | [`rle.c`](../Source/rle.c) encodes and decodes runs across 512-byte reads. We added `_rle` to `UPROGS` in the [Makefile](../Source/Makefile) to put it in the xv6 filesystem. | 10–17 |
| Boot sequence | We examined the boot signature, compared [`bootasm.S`](../Source/bootasm.S) with its disassembly and followed [`bootmain.c`](../Source/bootmain.c) as it loaded the kernel. | 18–24 |
| Debugging | We used GDB breakpoints, register inspection and backtraces to follow system calls and observe the console buffer as characters arrived. | 25–35 |

## Try the shell

Run `make -C Source qemu-nox` from the repository root. In a fresh xv6 session, enter each command on its own line.

```text
alias greet=echo
greet hello
!!
history
!2
!gre
```

The history lists `greet hello` as both the second and third commands. `!2` recalls it by number and `!gre` recalls the most recent command beginning with `gre`. Type `alias` to list all definitions.

For selection and highlighting, start `make -C Source qemu` and focus the graphical console.

| Action | Keys |
| --- | --- |
| Move within the line | **Left** or **Right** |
| Jump to the beginning or end | **Ctrl+Q** or **Ctrl+E** |
| Select a range | Press **Ctrl+I**, move the cursor, then press **Ctrl+I** again |
| Copy or paste | **Ctrl+C** or **Ctrl+V** |
| Delete selected text or the previous character | **Backspace** |

## Check the compressor

The encoder keeps the last character and its count between reads, so a run crossing a block boundary stays intact. The decoder reads the character, comma and decimal count in sequence. It writes long runs in small chunks and rejects malformed counts.

```text
echo aaaaabcccccccccc > multi
rle encode multi
cat encoded.txt
rle decode encoded.txt
cat decoded.txt
```

The encoded output starts with `a,5;b,1;c,10;`. The newline from `echo` becomes a fourth run. The last command prints the original line. Each invocation replaces its output file, either `encoded.txt` or `decoded.txt`.

The [sample input](../Source/input.txt) lives on the host. The commands above create a file inside xv6. For the version submitted in class, the [ZIP](Submission.zip) includes the team report, the changed files and a nested `xv6-complete.zip` with the full lab build.

[Read the boot guide](../Lab0/) · [Continue to system calls](../Lab2/)
