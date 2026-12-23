    .section .text
    .align 2
    .globl switch_context

# void switch_context(struct context *old, struct context *next)
# Save the current thread's callee-saved state, then restore the next one.
switch_context:
    sd ra, 0(a0)
    sd sp, 8(a0)
    sd s0, 16(a0)
    sd s1, 24(a0)
    sd s2, 32(a0)
    sd s3, 40(a0)
    sd s4, 48(a0)
    sd s5, 56(a0)
    sd s6, 64(a0)
    sd s7, 72(a0)
    sd s8, 80(a0)
    sd s9, 88(a0)
    sd s10, 96(a0)
    sd s11, 104(a0)

    ld ra, 0(a1)
    ld sp, 8(a1)
    ld s0, 16(a1)
    ld s1, 24(a1)
    ld s2, 32(a1)
    ld s3, 40(a1)
    ld s4, 48(a1)
    ld s5, 56(a1)
    ld s6, 64(a1)
    ld s7, 72(a1)
    ld s8, 80(a1)
    ld s9, 88(a1)
    ld s10, 96(a1)
    ld s11, 104(a1)
    ret

    .align 2
    .globl thread_trampoline

# First code run by a new thread. s0 holds the entry function and
# s1 holds its argument (loaded by switch_context).
# The scheduler switches with interrupts disabled, so enable them here.
thread_trampoline:
    mv a0, s0
    mv a1, s1
    csrsi sstatus, 2
    call thread_run
1:
    j 1b
