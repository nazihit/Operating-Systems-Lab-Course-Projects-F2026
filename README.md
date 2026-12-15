# Operating Systems Laboratory · xv6 on x86

**University of Tehran** · Fall 2026 (پاییز ۱۴۰۵)

We extended the x86 edition of MIT’s xv6 with an editable console, a shell that remembers commands and a file compressor that works one block at a time.

The complete kernel, user programs and [Makefile](Makefile) live at the repository root. Each lab folder explains the changes and links to the code.

| Lab | What to try | Materials |
| --- | --- | --- |
| [Lab 0 · Starting point](Lab0/) | Follow the boot path from the kernel to the first shell prompt. | [MIT source](https://github.com/mit-pdos/xv6-public/tree/eeb7b415dbcb12cc362d0783e41c3d1f44066b17) |
| [Lab 1 · Shell and console](Lab1/) | Edit a command, recall it from history and compress a file inside xv6. | [Assignment](Lab1/Assignment.pdf) · [Report](Lab1/Report.pdf) · [Submission](Lab1/Submission.zip) |

## Run xv6

On Linux, install Make, GCC and binutils with 32-bit x86 support, Perl and QEMU for x86. From the repository root, run `make qemu-nox`. At the xv6 `$` prompt, enter these commands one line at a time.

```text
alias greet=echo
greet hello
!!
history
```

The shell prints `hello` twice. The history lists the expanded command both times. To exit QEMU, press **Ctrl+A**, release both keys, then press **X**.


## Credits

The submitted work credits Faeze Mohammadi, Zahra Dodangeh and Fateme Nazariyar. See the original [xv6 notes](README) and [license](LICENSE) for upstream authors and acknowledgments.
