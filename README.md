# rvos

A small educational operating system kernel for 64-bit RISC-V (`rv64`)
running on the QEMU `virt` machine. It is written in C and a little assembly,
with no external libraries.

## Status

Step 6 (preemptive round-robin scheduling) is complete. Every timer
interrupt rearms the timer, counts a tick, and calls `schedule()` to
preempt the running thread. Scheduler state updates and context switches
run with supervisor interrupts disabled. Two CPU-bound demo workers print
progress and **never call `yield()`**; they alternate only because timer
interrupts switch between them. The main thread yields to start and wrap
the workers. Unexpected traps print their cause and `sepc`, then idle.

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
busy workers, and yields to them. `make run TIMEOUT=2` prints the two
startup messages followed by alternating bursts from the two workers:

```text
hello from machine mode
hello from supervisor mode
A 1
A 2
B 1
B 2
A 3
A 4
B 3
...
[rvos] QEMU stopped after 2s
```

Each worker busy-loops reading the time counter and prints a line every
50 ms, so the output stays readable; neither worker ever calls `yield()`.
The timer preempts the running worker every 100 ms (0.1 seconds), and the
scheduler picks the next runnable thread in round-robin order. Exact burst
sizes vary slightly with timer and UART timing, but both workers keep
making progress and lines are never split. The timeout is expected because
the demo runs until stopped. QEMU is started with `-cpu rv64,sstc=on` so
the timer compare register is available to supervisor mode.

## Layout

| Path | Purpose |
| --- | --- |
| `Makefile` | Build rules, QEMU launch and timeout handling |
| `kernel.ld` | Places the kernel at `0x80000000`; separates RX and RW segments |
| `src/start.S` | Entry code, `.bss` clearing, machine setup and `mret` |
| `src/trap.S` | Trap entry: saves registers, calls handler, restores, `sret` |
| `src/trap.c`, `src/trap.h` | Trap setup, timer interrupt and preemption |
| `src/switch.S` | Context switch and first-run trampoline for new threads |
| `src/thread.c`, `src/thread.h` | Round-robin scheduler, `yield` and `schedule` |
| `src/kernel.c` | Supervisor entry and two non-yielding demo workers |
| `src/uart.c`, `src/uart.h` | Polled output on the QEMU `virt` UART0 |
| `.gitignore` | Keeps build output out of version control |

## Roadmap

- [x] 1. Project setup
- [x] 2. Boot and UART hello
- [x] 3. Machine mode to supervisor mode
- [x] 4. Traps and timer ticks
- [x] 5. Kernel threads and yielding
- [x] 6. Preemptive round-robin scheduling
- [ ] 7. Interrupt-driven keyboard input
- [ ] 8. Shell commands
- [ ] 9. Priority scheduling
