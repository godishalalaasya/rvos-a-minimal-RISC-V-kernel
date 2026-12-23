# rvos

A small educational operating system kernel for 64-bit RISC-V (`rv64`)
running on the QEMU `virt` machine. It is written in C and a little assembly,
with no external libraries.

## Status

Step 2 (boot and UART hello) is complete. The boot code sets up a stack,
clears `.bss`, and calls `kernel_main`. The kernel initializes the
16550-compatible UART0 and prints `hello`; it then parks the hart in an idle
loop.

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

The kernel runs directly in machine mode on QEMU's `virt` machine with no
firmware. `make run TIMEOUT=2` should print `hello`, followed by the timeout
message from the Makefile:

```text
hello
[rvos] QEMU stopped after 2s
```

The kernel does not shut QEMU down yet, so the timeout is expected.

## Layout

| Path | Purpose |
| --- | --- |
| `Makefile` | Build rules, QEMU launch and timeout handling |
| `kernel.ld` | Places the kernel at `0x80000000` in 128 MiB of RAM |
| `src/start.S` | Entry code: stack, `.bss` clearing, call into C |
| `src/kernel.c` | Kernel entry: prints `hello` and idles |
| `src/uart.c`, `src/uart.h` | Polled output on the QEMU `virt` UART0 |
| `.gitignore` | Keeps build output out of version control |

## Roadmap

- [x] 1. Project setup
- [x] 2. Boot and UART hello
- [ ] 3. Machine mode to supervisor mode
- [ ] 4. Traps and timer ticks
- [ ] 5. Kernel threads and yielding
- [ ] 6. Preemptive round-robin scheduling
- [ ] 7. Interrupt-driven keyboard input
- [ ] 8. Shell commands
- [ ] 9. Priority scheduling
