# Lab 0 · From power-on to the shell

[Operating Systems Laboratory](../) · University of Tehran · Fall 2026

This guide introduces the [unmodified MIT x86 kernel](https://github.com/mit-pdos/xv6-public/tree/eeb7b415dbcb12cc362d0783e41c3d1f44066b17) used for both labs. The course materials cover booting and debugging in Lab 1. Lab 0 has no separate submission.

[Lab 1 description](../Lab1/Description.pdf) · [Team report](../Lab1/Report.pdf) · [Complete source](../Source/)

## Follow the boot sequence

| Stage | Where to look | What happens |
| --- | --- | --- |
| Boot sector | [`bootasm.S`](../Source/bootasm.S) | The BIOS loads the boot sector at `0x7c00`. The assembly code switches the processor into 32-bit protected mode. |
| Kernel loading | [`bootmain.c`](../Source/bootmain.c) · [`entry.S`](../Source/entry.S) | The loader reads the ELF header, copies the kernel segments into memory and jumps to the entry point. |
| First process | [`main.c`](../Source/main.c) · [`proc.c`](../Source/proc.c) | The kernel initializes memory and devices. `userinit()` creates the first user process. The team banner in `main.c` is the first visible Lab 1 change. |
| First command | [`initcode.S`](../Source/initcode.S) · [`init.c`](../Source/init.c) · [`sh.c`](../Source/sh.c) | The first process runs `init`, which opens the console and starts a shell. The shell displays `$` and waits for a command. |

## Inspect the build

Run these commands from the repository root.

```sh
make -C Source xv6.img fs.img
wc -c Source/bootblock
od -An -tx1 -j510 -N2 Source/bootblock
make -C Source qemu-nox
```

The boot block is 512 bytes long. The final two bytes are `55 aa`. Once the shell starts, run `ls` to see the programs installed in `fs.img` by the [Makefile](../Source/Makefile). Exit QEMU with **Ctrl+A**, then **X**.

## Compare the versions

In a Git clone, `git show eeb7b415d:sh.c` prints the original MIT shell. Run `git diff eeb7b415d a22dfc859 -- sh.c console.c main.c` to isolate the first lab’s changes before the directory move.

For the team’s boot-block inspection and disassembly, see pages **18–23** of the [Lab 1 report](../Lab1/Report.pdf). Pages **25–35** follow a GDB session from the BIOS to the kernel. Continue to [Lab 1](../Lab1/) to see how the console and shell share the work of editing a command.
