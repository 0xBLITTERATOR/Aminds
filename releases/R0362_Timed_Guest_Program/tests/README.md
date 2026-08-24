# R0362 — Test Strategy

One target, `timed68k`, guarded on the cross toolchain and
deliberately outside `verify` (81 seconds of wall clock).

It builds `rulez.c` into a 68000 binary and runs it under
`am68k_timed_check`, which asserts the line count, the exact text of
every line, and every one of the nineteen line-to-line intervals
against two seconds of PAL colour clocks with a tolerance of one part
in ten thousand. The guest must halt through STOP.

Measured at freeze: 20/20 lines correct, worst interval error 8 CCK in
7,093,790, total 38.000 s of Amiga time in 134,782,605 colour clocks
and 26,916,013 instructions.

`verify` is untouched and remains at 119/119 with zero warnings.
