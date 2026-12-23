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
    call kernel_main

    # Stay here if kernel_main ever returns.
3:
    wfi
    j 3b
