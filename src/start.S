    .section .text.boot
    .globl _start

# Temporary entry point used to verify the build and QEMU launch.
_start:
    la sp, __stack_top
1:
    wfi
    j 1b
