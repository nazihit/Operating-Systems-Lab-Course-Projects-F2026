# Operating Systems Laboratory · xv6 on x86

**University of Tehran** · Fall 2026 (پاییز ۱۴۰۵)

We extended [MIT’s x86 version of xv6](https://github.com/mit-pdos/xv6-public) with an editable console, shell history, a file compressor and five system calls. Both labs run on the same kernel.

**[Browse the complete source](Source/)** · [Build instructions](#run-xv6) · [Original xv6 notes](Source/README) · [License](LICENSE)

## Labs

| Guide | What we did | Course materials |
| --- | --- | --- |
| [Lab 0 · Starting point](Lab0/) | Trace the boot sequence from the first disk sector to the shell. | [Original MIT tree](https://github.com/mit-pdos/xv6-public/tree/eeb7b415dbcb12cc362d0783e41c3d1f44066b17) |
| [Lab 1 · Console, shell and compression](Lab1/) | Edit and replay commands, implement run-length encoding and inspect the kernel with GDB. | [Description](Lab1/Description.pdf) · [Report](Lab1/Report.pdf) · [ZIP](Lab1/Submission.zip) |
| [Lab 2 · System calls](Lab2/) | Pass arguments in registers, change page permissions, wait for a child, follow symbolic links and trace process ancestry. | [Description](Lab2/Description.pdf) · [Report](Lab2/Report.pdf) · [ZIP](Lab2/Submission.zip) |

Each guide lists the report pages for the code it discusses. The two submissions include the original build files, with embedded Git directories removed.

## Run xv6

On Linux, use Make, GCC and binutils with 32-bit x86 support, Perl and QEMU for x86. Start the text console from the repository root.

```sh
make -C Source qemu-nox
```

At the xv6 `$` prompt, try both labs together.

```text
alias calc=arith_test
calc
!!
```

The Lab 1 shell resolves `calc` and repeats it with `!!`. Each run invokes the Lab 2 arithmetic call and prints `16`, `-16` and `-21` with `(ok)`. To quit QEMU, press **Ctrl+A**, release both keys, then press **X**.

For the graphical console, run `make -C Source qemu`. To build the two disk images without starting QEMU, run `make -C Source xv6.img fs.img`.

## Review the implementation

The two submissions started from the same MIT codebase. The [Lab 1 commit](https://github.com/nazihit/Operating-Systems-Lab-Course-Projects-F2026/commit/a22dfc859b68ca993c9f4f28683c101b7e12afcd) adds the shell, console and `rle` changes. The [Lab 2 commit](https://github.com/nazihit/Operating-Systems-Lab-Course-Projects-F2026/commit/666b158725c8244a7b71da58e35de254f9854fc0) adds the system calls and six test programs, keeping Lab 1 available. These links show the code changes before the files moved into [`Source/`](Source/).

**Team** · Faeze Mohammadi, Zahra Dodangeh and Fateme Nazariyar
