# rvos

A small educational operating system kernel for 64-bit RISC-V (`rv64`)
running on the QEMU `virt` machine. It is written in C and a little assembly,
with no external libraries.

## Status

Step 8 (shell commands) is complete. A shell thread reads lines from the
interrupt-fed input buffer and supports `help`, `ps`, `uptime`, and `halt`.
`ps` prints a snapshot of the thread table, `uptime` reports seconds and
timer ticks since boot, and `halt` stops QEMU through its test finisher
device. Machine mode delegates supervisor external interrupts, the PLIC
routes UART0 (source 10) to supervisor context 1, and the trap handler
drains received bytes into a 64-byte ring buffer. Timer preemption stays
active. Unexpected traps print their cause and `sepc`, then idle.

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
receive interrupt, then runs the shell thread. To use it interactively:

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
  halt    stop QEMU
rvos> uptime
uptime: 3.2s (32 ticks)
rvos> ps
ID  NAME            STATE
0   main            runnable
1   shell           running
rvos> halt
rvos: halting
```

`halt` writes the QEMU test-finisher pass value and exits QEMU cleanly, so
the timeout wrapper is not needed for a normal shutdown. For a scripted
test, pipe commands in after boot:

```sh
(sleep 0.4; printf 'help\n'; sleep 0.3; printf 'uptime\n'; sleep 0.3; \
 printf 'ps\n'; sleep 0.3; printf 'bogus\n'; sleep 0.3; printf 'halt\n'; \
 sleep 0.2) | make run TIMEOUT=6
```

That prints the startup lines, the shell prompt, each command and its
output, and then exits when `halt` runs. An unknown command prints a hint
to type `help`. QEMU is started with `-cpu rv64,sstc=on` so the timer
compare register is available to supervisor mode.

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
| `src/thread.c`, `src/thread.h` | Round-robin scheduler, `yield`, `schedule`, thread snapshot |
| `src/shell.c`, `src/shell.h` | Line input, `help`, `ps`, `uptime` and `halt` commands |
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
- [ ] 9. Priority scheduling
