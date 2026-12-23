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
    csrw medeleg, zero      # Keep traps in machine mode for now.
    csrw mideleg, zero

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
