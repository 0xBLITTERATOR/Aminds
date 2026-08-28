# Serial UART — Design Document (R0417, Gate 1)

**Status:** design for ADR-0032. The ADR's decisions are the
binding spellings; this design carries the state table, the map
delta and the acceptance shape.

## 1. State (twelve scalars, all reset 0, lines explicit)

Per ADR D1. Derived, never stored: SERDATR's composition
(OVRUN|RBF-level|TBE-level|TSRE|RXD|word); the bit interval =
(ser_per & $7FFF) + 1 CCK.

## 2. Register map delta

SERDAT $030 W — the machine event (nonzero load; zero = no-op,
sourced); SERDATR $018 R — plain read, composed live (no side
effect, ADR Alt D); SERPER $032 W — store. ADKCON bit 11 consumed
(TXD forced low while set).

## 3. The engine (`ser_tick`, with aud/dsk before `derive_ipl`)

Per ADR D2-D4: the TX move-when-idle with TBE's edge at the move;
LSB-first shifting at (RATE+1) CCK; TSRE = only-the-final-1; the
RX start-edge watch, mid-bit sampling, LONG, RBF at completion,
OVRUN at the next completion with RBF still pending. The seam:
`am_chipset_serial_rx(chipset, level)` / `am_chipset_serial_tx()`.

## 4. Acceptance suites (Gate 3 shape) — new `tests/machine/test_serial_uart.c`

1. Registers: the three selects; W/R-only placeholders; the select
   sweep of $018/$030/$032 across existing suites (reads AND
   writes — the B-5 lesson) shown.
2. TX end-to-end at SERPER=371 (the manual's own 9600 figure):
   one start bit + LSB-first data + stop, each bit exactly 372
   CCK on TXD (sampled per CCK); TBE's edge at the buffer→shifter
   move; TSRE's only-the-final-1 idle rule (a word with TWO stop
   bits ends at the right bit — "any number of stop bits" per
   node01A4); an all-zeros write starts nothing; back-to-back
   words (write during shift → continuous stream, TBE per move).
3. UARTBRK: TXD forced 0 mid-word while set; released state
   resumes the shifter's level; the bit is ADKCON's (SET/CLR).
4. RX end-to-end: a fed bit stream (start+8 data+stop at N+1
   cadence) lands in SERDATR with STP/DB bits placed per
   node003D; RBF raised; LONG=1 collects 9 bits (STP-DB8);
   RXD's direct bit test reads the live pin at any instant.
5. OVRUN: a second character completing with INTREQ.RBF still
   set → OVRUN=1; clearing INTREQ bit 11 clears OVRUN; the
   one-character window asserted at the boundary (clear on the
   last bit → no overrun; one bit later → overrun).
6. Interrupts: TBE level 1 (bit 0), RBF level 5 (bit 11) through
   the backbone's derived IPL; edges not levels (a full buffer
   does not re-raise).
7. Timing precision: PAL vs NTSC bit intervals both exact at
   N+1 CCK (the constants differ only in the CCK's real duration
   — machine time is CCK-denominated, asserted).
8. Determinism: two machines, one frame, UART + all engines live;
   the seam's NULL posture (no rx calls → idle line, no state).
9. The DiagROM instrument (documented, NOT in verify): the
   harness script exists, the fetch script exists (gitignored
   target), and a smoke assertion that `am_memory_load_rom` +
   reset executes ROM code that reaches a SERDAT write (a
   minimal hand-rolled ROM in the test, NOT DiagROM itself —
   DiagROM runs only via the tools harness, per its license
   shape).

## 5. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Bit timing | cycle-accurate in machine time | (RATE+1) CCK per bit, the manual's own formula |
| TX idle rule | behaviorally sourced | TSRE's only-the-final-1 |
| RX sampling | behaviorally sourced (mid-bit) | start-edge watch |
| SRC-8 | reconciliation recorded | level vs edge |
| 371-vs-373 | tolerance note, no model impact | row |
