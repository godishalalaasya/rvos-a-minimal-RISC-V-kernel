# rvos

A small educational operating system kernel for 64-bit RISC-V (`rv64`)
running on the QEMU `virt` machine. It is written in C and a little assembly,
with no external libraries.

## Status

Step 1 (project setup) is complete. The build produces an ELF kernel and QEMU
loads it at `0x80000000`. The current entry stub only parks the hart; UART
output arrives in the next step.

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

The build is quiet on success. `make run` loads the kernel directly on the
QEMU `virt` machine with no firmware. After the timeout it prints:

```text
[rvos] QEMU stopped after 5s
```

No serial output is expected yet.

## Layout

| Path | Purpose |
| --- | --- |
| `Makefile` | Build rules, QEMU launch and timeout handling |
| `kernel.ld` | Places the kernel at `0x80000000` in 128 MiB of RAM |
| `src/start.S` | Temporary entry stub that halts the hart in a loop |
| `.gitignore` | Keeps build output out of version control |

## Roadmap

1. Project setup
2. Boot and UART hello
3. Machine mode to supervisor mode
4. Traps and timer ticks
5. Kernel threads and yielding
6. Preemptive round-robin scheduling
7. Interrupt-driven keyboard input
8. Shell commands
9. Priority scheduling
