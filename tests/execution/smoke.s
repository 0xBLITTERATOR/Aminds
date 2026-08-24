| R0359 - program 1, the I/O smoke test: prints one string through the
| TRAP #15 hostcall and halts. Self-contained (no crt0): installs its
| own vector and carries its own hoststub, so the FIRST real 68000
| binary the machine executes is fully visible in one page of asm.

    .section .hoststub,"ax"
_hoststub:
    rte

    .section .text.start,"ax"
    .global _start
_start:
    move.l  #_hoststub, 0xBC        | vector 47 = TRAP #15 -> the stub
    lea     msg, %a0
putloop:
    move.b  (%a0)+, %d0             | MOVE sets Z on the byte moved
    beq     halt
    trap    #15                     | hostcall: emit D0.B
    bra     putloop
halt:
    stop    #0x2700
1:  bra     1b

    .section .rodata
msg:
    .asciz  "AMINDS 68000 OK\n"
