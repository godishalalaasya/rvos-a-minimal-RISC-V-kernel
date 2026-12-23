# rvos

A small educational operating system kernel for 64-bit RISC-V (`rv64`)
running on the QEMU `virt` machine. It is written in C and a little assembly,
with no external libraries.

## Status

All nine roadmap steps are complete. Each thread has a priority from 1 to
8, and higher values run first. The scheduler picks the highest-priority
runnable thread and rotates round-robin among threads tied at that
priority. Strict priorities let a runnable high-priority thread hold the
CPU, so the `prio` demo lets its high-priority worker exit before the
low-priority worker runs. The shell supports `help`, `ps`, `uptime`, `prio`,
and `halt`. `ps` shows each thread's priority, and `prio` compares equal
priorities (two workers share the CPU in alternating bursts) with unequal
priorities (a priority-2 worker runs to completion before a priority-1
worker starts). Input is interrupt-driven through UART0 and the PLIC, timer
preemption stays active, and `halt` stops QEMU through its test finisher
device. Unexpected traps print their cause and `sepc`, then idle.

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
switches mode. Supervisor mode starts the timer, scheduler, PLIC, and UART
receive interrupt, then runs the shell thread at the default priority 1.
To use it interactively:

```sh
make run TIMEOUT=60
```

Type a command and press Enter:

```text
rvos> help
Commands:
  help    show this help
  ps      list threads
  uptime  show time since boot
  prio    run priority comparison
  halt    stop QEMU
rvos> uptime
uptime: 3.2s (32 ticks)
rvos> ps
ID  NAME            PRIO STATE
0   main            1    runnable
1   shell           1    running
rvos> halt
rvos: halting
```

`prio` runs a two-phase comparison. All four demo workers are CPU-bound and
never call `yield()`:

```text
rvos> prio
priority demo: equal priorities (round-robin)
B 1
B 2
A 1
A 2
A 3
B 3
B 4
A 4
priority demo: high (2) over low (1)
H 1
H 2
H 3
H 4
L 1
L 2
L 3
L 4
priority demo: done
```

In the equal-priority phase, `A` and `B` both have priority 1, so timer
preemption rotates between them and their lines arrive in alternating
bursts. Exact burst boundaries vary with timing. In the second phase, `H`
has priority 2 and `L` has priority 1, so the scheduler keeps choosing `H`
even when a timer interrupt preempts it. `L` prints only after `H` exits.
Because scheduling is strictly priority-based, a high-priority thread that
never blocks could starve lower-priority threads; the demo avoids
permanent starvation by letting `H` finish after four lines.

`halt` writes the QEMU test-finisher pass value and exits QEMU cleanly, so
the timeout wrapper is not needed for a normal shutdown. For a scripted
test, pipe commands in after boot:

```sh
(sleep 0.4; printf 'prio\n'; sleep 1.5; printf 'ps\n'; sleep 0.3; \
 printf 'halt\n'; sleep 0.2) | make run TIMEOUT=6
```

That prints the comparison demo, the thread table, and then exits when
`halt` runs. QEMU is started with `-cpu rv64,sstc=on` so the timer compare
register is available to supervisor mode.

## Layout

| Path | Purpose |
| --- | --- |
| `Makefile` | Build rules, QEMU launch and timeout handling |
| `kernel.ld` | Places the kernel at `0x80000000`; separates RX and RW segments |
| `src/start.S` | Entry code, `.bss` clearing, machine setup and `mret` |
| `src/trap.S` | Trap entry: saves registers, calls handler, restores, `sret` |
| `src/trap.c`, `src/trap.h` | Trap setup, timer preemption, external IRQ dispatch |
| `src/plic.c`, `src/plic.h` | PLIC setup, claim and complete for UART0 |
| `src/input.c`, `src/input.h` | Receive ring buffer, IRQ producer, blocking `input_getc` |
| `src/switch.S` | Context switch and first-run trampoline for new threads |
| `src/thread.c`, `src/thread.h` | Priority round-robin scheduler, `yield`, snapshot |
| `src/shell.c`, `src/shell.h` | Shell commands and priority comparison demo |
| `src/kernel.c` | Supervisor entry and shell thread creation |
| `src/uart.c`, `src/uart.h` | UART0 transmit output and receive interrupt helpers |
| `.gitignore` | Keeps build output out of version control |

## Roadmap

- [x] 1. Project setup
- [x] 2. Boot and UART hello
- [x] 3. Machine mode to supervisor mode
- [x] 4. Traps and timer ticks
- [x] 5. Kernel threads and yielding
- [x] 6. Preemptive round-robin scheduling
- [x] 7. Interrupt-driven keyboard input
- [x] 8. Shell commands
- [x] 9. Priority scheduling
