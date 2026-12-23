# rvos

A small educational operating system kernel for 64-bit RISC-V (`rv64`)
running on the QEMU `virt` machine. It is written in C and a little assembly,
with no external libraries.

## Status

Step 5 (kernel threads and yielding) is complete. Each thread has a
control block, a private 8 KiB stack, and a saved register context.
`switch_context` saves and restores `ra`, `sp`, and `s0`-`s11`; `yield`
asks the scheduler to pick the next runnable thread in round-robin order.
Two demo threads print numbered `A` and `B` lines and yield after every
line. Timer interrupts continue counting ticks silently in the background.
Unexpected traps print their cause and `sepc`, then idle.

## Requirements

- GNU RISC-V toolchain (`riscv64-unknown-elf-gcc` and `riscv64-unknown-elf-ld`)
- GNU Make
- QEMU (`qemu-system-riscv64`)
- `timeout` from GNU coreutils

On Ubuntu these are provided by:

```sh
sudo apt install gcc-riscv64-unknown-elf binutils-riscv64-unknown-elf \
    make qemu-system-riscv coreutils
```

## Build and run

```sh
make            # build build/kernel.elf
make run        # boot in QEMU for 5 seconds, then stop it
make run TIMEOUT=2
make clean
```

The kernel is loaded directly by QEMU with no firmware. It starts in machine
mode at `0x80000000`, opens all memory to supervisor mode through PMP, and
switches mode. Supervisor mode starts the timer and scheduler, creates two
worker threads, and yields to them. `make run TIMEOUT=2` prints the two
startup messages followed by alternating worker output:

```text
hello from machine mode
hello from supervisor mode
A 1
B 1
A 2
B 2
A 3
B 3
A 4
B 4
A 5
B 5
[rvos] QEMU stopped after 2s
```

The workers exit after five lines each and the main thread idles until the
timeout stops QEMU. The timer interrupt still fires about every 0.1 seconds,
but its tick messages were removed so the thread demo output stays clear.
QEMU is started with `-cpu rv64,sstc=on` so the timer compare register is
available to supervisor mode.

## Layout

| Path | Purpose |
| --- | --- |
| `Makefile` | Build rules, QEMU launch and timeout handling |
| `kernel.ld` | Places the kernel at `0x80000000`; separates RX and RW segments |
| `src/start.S` | Entry code, `.bss` clearing, machine setup and `mret` |
| `src/trap.S` | Trap entry: saves registers, calls handler, restores, `sret` |
| `src/trap.c`, `src/trap.h` | `stvec` setup, timer interrupt and tick counter |
| `src/switch.S` | Context switch and first-run trampoline for new threads |
| `src/thread.c`, `src/thread.h` | Thread control blocks, scheduler and `yield` |
| `src/kernel.c` | Enters supervisor mode, creates workers, yields |
| `src/uart.c`, `src/uart.h` | Polled output on the QEMU `virt` UART0 |
| `.gitignore` | Keeps build output out of version control |

## Roadmap

- [x] 1. Project setup
- [x] 2. Boot and UART hello
- [x] 3. Machine mode to supervisor mode
- [x] 4. Traps and timer ticks
- [x] 5. Kernel threads and yielding
- [ ] 6. Preemptive round-robin scheduling
- [ ] 7. Interrupt-driven keyboard input
- [ ] 8. Shell commands
- [ ] 9. Priority scheduling
