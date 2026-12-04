/* fx-CG50 short key wait. Call only from the OS world. */
    .text
    .balign 4
    .global _cg42_os_keywait_step
_cg42_os_keywait_step:
    mov.l .Ldispatcher, r2
    mov.l .Lsyscall, r0
    jmp @r2
    nop
    .balign 4
.Ldispatcher:
    .long 0x80020070
.Lsyscall:
    .long 0x1834
