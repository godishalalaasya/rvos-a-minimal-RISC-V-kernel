# rvos

A small educational operating system kernel for 64-bit RISC-V (`rv64`)
running on the QEMU `virt` machine. It is written in C and a little assembly,
with no external libraries.

## Status

Step 3 (machine mode to supervisor mode) is complete. The boot code starts
in machine mode, configures a PMP entry that allows supervisor access to all
physical memory, and uses `mret` to enter supervisor mode at `kernel_main`.
The two mode messages are printed over UART before the hart idles.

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
through PMP, and switches mode. `make run TIMEOUT=2` should print both
messages, followed by the timeout message from the Makefile:

```text
hello from machine mode
hello from supervisor mode
[rvos] QEMU stopped after 2s
```

The kernel does not shut QEMU down yet, so the timeout is expected.

## Layout

| Path | Purpose |
| --- | --- |
| `Makefile` | Build rules, QEMU launch and timeout handling |
| `kernel.ld` | Places the kernel at `0x80000000` in 128 MiB of RAM |
| `src/start.S` | Entry code, `.bss` clearing, machine setup and `mret` |
| `src/kernel.c` | Machine-mode setup, then supervisor-mode entry |
| `src/uart.c`, `src/uart.h` | Polled output on the QEMU `virt` UART0 |
| `.gitignore` | Keeps build output out of version control |

## Roadmap

- [x] 1. Project setup
- [x] 2. Boot and UART hello
- [x] 3. Machine mode to supervisor mode
- [ ] 4. Traps and timer ticks
- [ ] 5. Kernel threads and yielding
- [ ] 6. Preemptive round-robin scheduling
- [ ] 7. Interrupt-driven keyboard input
- [ ] 8. Shell commands
- [ ] 9. Priority scheduling
