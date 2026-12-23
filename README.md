# rvos

A small educational operating system kernel for 64-bit RISC-V (`rv64`)
running on the QEMU `virt` machine. It is written in C and a little assembly,
with no external libraries.

## Status

Step 4 (traps and timer ticks) is complete. Machine-mode boot code enables
the supervisor timer facility (Sstc), allows supervisor reads of the time
counter, and delegates supervisor timer interrupts and supervisor exceptions
to supervisor mode. Supervisor mode installs `trap_entry` in `stvec` and
enables timer interrupts. Each timer trap rearms the next compare value,
increments a tick counter, and prints `tick N` about every 0.1 seconds.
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
mode at `0x80000000`, prints a message, opens all memory to supervisor mode
through PMP, and switches mode. Supervisor mode then installs the trap
handler and starts the timer. `make run TIMEOUT=2` prints two startup
messages, tick lines roughly ten times per second, and then the timeout
message (the final tick number varies with timing):

```text
hello from machine mode
hello from supervisor mode
tick 1
tick 2
...
tick 17
[rvos] QEMU stopped after 2s
```

The kernel does not shut QEMU down yet, so the timeout is expected. QEMU is
started with `-cpu rv64,sstc=on` so the timer compare register is available
to supervisor mode.

## Layout

| Path | Purpose |
| --- | --- |
| `Makefile` | Build rules, QEMU launch and timeout handling |
| `kernel.ld` | Places the kernel at `0x80000000`; separates RX and RW segments |
| `src/start.S` | Entry code, `.bss` clearing, machine setup and `mret` |
| `src/trap.S` | Trap entry: saves registers, calls handler, restores, `sret` |
| `src/trap.c`, `src/trap.h` | `stvec` setup, timer interrupt and tick counter |
| `src/kernel.c` | Machine-mode setup, then supervisor-mode entry |
| `src/uart.c`, `src/uart.h` | Polled output on the QEMU `virt` UART0 |
| `.gitignore` | Keeps build output out of version control |

## Roadmap

- [x] 1. Project setup
- [x] 2. Boot and UART hello
- [x] 3. Machine mode to supervisor mode
- [x] 4. Traps and timer ticks
- [ ] 5. Kernel threads and yielding
- [ ] 6. Preemptive round-robin scheduling
- [ ] 7. Interrupt-driven keyboard input
- [ ] 8. Shell commands
- [ ] 9. Priority scheduling
