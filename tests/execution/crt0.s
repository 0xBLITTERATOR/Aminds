| R0359 - guest startup for the C suite (GNU as, m68k).
| Installs the TRAP #15 vector (real 68000 stores through the ratified
| map), calls main, halts with the historical STOP. The hoststub is
| the micro-ABI's fixed RTE at $FFC (see specs/execution_semantics.md).

    .section .hoststub,"ax"
    .global _hoststub
_hoststub:
    rte

    .section .text.start,"ax"
    .global _start
_start:
    move.l  #_hoststub, 0xBC        | vector 47 = TRAP #15 -> the stub
    jsr     main
    stop    #0x2700                 | exit: the runner watches cpu.stopped
1:  bra     1b                      | unreachable belt-and-braces
