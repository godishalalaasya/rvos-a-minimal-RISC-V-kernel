    .section .text.boot
    .globl _start

_start:
    la sp, __stack_top

    # Clear .bss one 64-bit word at a time.
    la t0, __bss_start
    la t1, __bss_end
1:
    bgeu t0, t1, 2f
    sd zero, 0(t0)
    addi t0, t0, 8
    j 1b
2:
    call machine_main

    # Stay here if machine_main ever returns.
3:
    wfi
    j 3b

    .section .text
    .align 2
    .globl enter_supervisor

# void enter_supervisor(void (*entry)(void))
# Finish machine-mode setup, then drop into supervisor mode at entry.
enter_supervisor:
    csrci mstatus, 8        # Disable interrupts while configuring mode.
    csrw mie, zero
    csrw satp, zero         # No virtual memory yet.

    # Enable supervisor timer compare (Sstc): menvcfg.STCE (bit 63).
    li t0, 1
    slli t0, t0, 63
    csrs 0x30a, t0

    # Allow supervisor mode to read the cycle, time and instret counters.
    li t0, 0x7
    csrw 0x306, t0          # mcounteren

    # Delegate supervisor timer (bit 5) and external (bit 9) interrupts.
    li t0, 0x220
    csrw 0x303, t0          # mideleg

    # Delegate S-mode exceptions, except environment calls, to S-mode.
    li t0, 0xb1ff
    csrw 0x302, t0          # medeleg

    # PMP entry 0: TOR region covering the full physical address space.
    li t0, 0x3fffffffffffff
    csrw pmpaddr0, t0
    li t0, 0x0f             # A=TOR, X=1, W=1, R=1.
    csrw pmpcfg0, t0

    # Set mstatus.MPP to supervisor mode (01).
    csrr t0, mstatus
    li t1, 0x1800
    not t1, t1
    and t0, t0, t1
    li t1, 0x0800           # MPP = 01 in bits 12:11.
    or t0, t0, t1
    csrw mstatus, t0

    csrw mepc, a0           # mret will jump to entry.
    la sp, __stack_top      # Start supervisor code with a fresh stack.
    mret
