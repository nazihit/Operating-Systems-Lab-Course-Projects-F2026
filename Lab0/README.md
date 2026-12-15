# Lab 0 · The x86 starting point

[Operating Systems Laboratory](../) · University of Tehran · Fall 2026

This is a guide to the unmodified [MIT xv6-public tree at `eeb7b41`](https://github.com/mit-pdos/xv6-public/tree/eeb7b415dbcb12cc362d0783e41c3d1f44066b17). The first submitted exercise is [Lab 1](../Lab1/). There is no separate Lab 0 submission.

## From boot to the first command

1. [`main.c`](https://github.com/mit-pdos/xv6-public/blob/eeb7b415dbcb12cc362d0783e41c3d1f44066b17/main.c) initializes the console, memory and devices. It calls `userinit()` in [`proc.c`](https://github.com/mit-pdos/xv6-public/blob/eeb7b415dbcb12cc362d0783e41c3d1f44066b17/proc.c) to create the first user process.
2. [`initcode.S`](https://github.com/mit-pdos/xv6-public/blob/eeb7b415dbcb12cc362d0783e41c3d1f44066b17/initcode.S) starts [`init`](https://github.com/mit-pdos/xv6-public/blob/eeb7b415dbcb12cc362d0783e41c3d1f44066b17/init.c), which opens the console, forks and runs the shell.
3. [`sh.c`](https://github.com/mit-pdos/xv6-public/blob/eeb7b415dbcb12cc362d0783e41c3d1f44066b17/sh.c) reads a line and parses it into a command. The input arrives through [`console.c`](https://github.com/mit-pdos/xv6-public/blob/eeb7b415dbcb12cc362d0783e41c3d1f44066b17/console.c), which is where Lab 1 adds editing.

## Inspect the baseline

From a local clone of this fork, use Git to read the original files without switching branches.

```sh
git show eeb7b415d:sh.c
git diff eeb7b415d HEAD -- sh.c console.c main.c
```

Run `make qemu-nox` from the [repository root](../) to boot the course version. The first visible change is the team banner before the shell starts. For the graphical console and its selection highlighting, use `make qemu`.
