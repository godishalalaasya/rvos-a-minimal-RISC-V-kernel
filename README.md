# rvos

A small educational operating system kernel for 64-bit RISC-V (`rv64`)
running on the QEMU `virt` machine. It is written in C and a little assembly,
with no external libraries.

## Status

Step 7 (interrupt-driven keyboard input) is complete. Machine-mode boot
code delegates supervisor external interrupts, the PLIC enables UART0
(source 10) for supervisor context 1, and UART0 raises a receive interrupt
when a byte arrives. The external-interrupt trap handler claims the IRQ,
drains received bytes into a 64-byte ring buffer, and completes the IRQ.
An echo thread blocks in `input_getc()` and prints bytes as they arrive.
Timer preemption stays active. Unexpected traps print their cause and
`sepc`, then idle.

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
receive interrupt, then runs the echo thread. Without input, `make run`
prints the startup lines and waits until the timeout. To type to it:

```sh
make run TIMEOUT=15
```

Typed characters are echoed as they arrive, and Enter (`CR` or `LF`) starts
a new line. For a non-interactive test, pipe input in after boot:

```sh
(sleep 0.5; printf 'hello\n'; sleep 2) | make run TIMEOUT=2
```

That prints:

```text
hello from machine mode
hello from supervisor mode
keyboard echo ready
hello
[rvos] QEMU stopped after 2s
```

`hello` is echoed only because UART0 raised an interrupt, the PLIC delivered
it to supervisor mode, and the trap handler buffered the bytes. QEMU is
started with `-cpu rv64,sstc=on` so the timer compare register is available
to supervisor mode.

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
| `src/thread.c`, `src/thread.h` | Round-robin scheduler, `yield` and `schedule` |
| `src/kernel.c` | Supervisor entry and keyboard echo thread |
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
- [ ] 8. Shell commands
- [ ] 9. Priority scheduling
