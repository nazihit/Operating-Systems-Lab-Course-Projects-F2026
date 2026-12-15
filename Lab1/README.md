# Lab 1 · Editing commands and compressing files

[Operating Systems Laboratory](../) · University of Tehran · Fall 2026

[Assignment](Assignment.pdf) · [Team report](Report.pdf) · [Submission ZIP](Submission.zip)

In [stock xv6](../Lab0/), the console hands a completed line to the shell. We changed both sides of that boundary. The driver edits the line while it is being typed. The shell remembers the commands after Enter.

## What changed

| File | Change |
| --- | --- |
| [`main.c`](../main.c) | Print the team banner after initializing the console and serial port. |
| [`console.c`](../console.c) | Track the cursor and selection separately from the end of the input buffer. Inserting or replacing text shifts the remaining characters and redraws the line. |
| [`sh.c`](../sh.c) | Keep the last ten commands in a circular buffer with increasing event numbers. Expand `!!`, `!2` or a prefix such as `!gre`, then resolve the first word against up to ten aliases. |
| [`rle.c`](../rle.c) | Encode runs as a character and a decimal count. Keep the pending run across 512-byte reads. The decoder checks each count and writes repeated bytes in chunks. |
| [`Makefile`](../Makefile) | Include `_rle` in the filesystem image and allow compiler warnings during the x86 build. |

## Try the shell

Run `make qemu-nox` from the [root](../). In a fresh xv6 shell, enter each line separately.

```text
alias greet=echo
greet hello
!!
history
!2
!gre
```

The history shows `greet hello` for entries 2 and 3. Both `!2` and `!gre` recall the greeting. Type `alias` on its own to list the current definitions.

For editing, run `make qemu` and focus the graphical console. Use **Left** and **Right** to move one character, or **Ctrl+Q** and **Ctrl+E** to jump to the start and end. Press **Ctrl+I**, move the cursor and press **Ctrl+I** again to select text. **Ctrl+C** copies the selection and **Ctrl+V** pastes it.

## Check the round trip

```text
echo aaaaa > data
rle encode data
cat encoded.txt
rle decode encoded.txt
cat decoded.txt
```

The first run is `a,5;`. The newline added by `echo` forms a second run. Decoding prints `aaaaa` followed by that newline. Encoding replaces `encoded.txt` and decoding replaces `decoded.txt`.

The [sample input](../input.txt) lives on the host. The [submission ZIP](Submission.zip) contains `Makefile.bin` and a nested `xv6-complete.zip` with the build plan, team backup and compiled files. The active build uses the root Makefile.
