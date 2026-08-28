# Serial UART — Design Document (R0417, Gate 1)

**Status:** design for ADR-0032 **revision 2** (rev 1 FAILED Gate
2 on four blockers — report archived). The ADR's decisions are the
binding spellings; this design carries the state table, the map
delta and the acceptance shape.

## 1. State (ELEVEN scalars — ADR D1's closed table; `ser_rxd`
and `ser_tsr` reset NONZERO per the sources' own idle pictures)

Per ADR D1's table verbatim. Derived, never stored: SERDATR's composition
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
2. TX end-to-end at SERPER=371 (the manual's own 9600 figure,
   its truncation noted) — including **the $00 byte ($0100, ten
   bit times — B-2's rescued case)**, $01AB (10), the two-stop
   $03AB (11), and the degenerate $0001 (2 bit times,
   terminates — the check-before order's own proof):
   one start bit + LSB-first data + stop, each bit exactly 372
   CCK on TXD (sampled per CCK); TBE's edge at the buffer→shifter
   move; TSRE's only-the-final-1 idle rule (a word with TWO stop
   bits ends at the right bit — "any number of stop bits" per
   node01A4); an all-zeros write starts nothing; back-to-back
   words (write during shift → continuous stream, TBE per move).
3. UARTBRK: TXD forced 0 mid-word while set; released state
   resumes the shifter's level; the bit is ADKCON's (SET/CLR).
4. RX end-to-end: a fed bit stream (start+8 data+stop at N+1
   cadence, CC-28's phase) lands in SERDATR **per SRC-9 (node01A3's
   Table 8-9 — NOT node003D, whose bit-8 gloss lost at Gate 2)**:
   LONG=0 STP at 8; LONG=1 DB8 at 8, STP at 9; unused bits read 0;
   RBF raised; RXD's direct bit test live at any instant; the stop
   bit sampled-stored-never-checked asserted.
5. OVRUN (the M-5 inference, asserted as decided): a second
   character COMPLETING with INTREQ.RBF still set → OVRUN=1 AND
   `ser_datr` OVERWRITTEN (asserted); back-to-back cadence (gap=0)
   pinned for the boundary case; clearing INTREQ bit 11 (and ONLY
   that) clears OVRUN — an INTENA/ADKCON write through the same
   tail does not (m-14e).
6. Interrupts: TBE level 1 (bit 0), RBF level 5 (bit 11) through
   the backbone's derived IPL; edges not levels (a full buffer
   does not re-raise).
7. Timing precision: PAL vs NTSC bit intervals both exact at
   N+1 CCK (the constants differ only in the CCK's real duration
   — machine time is CCK-denominated, asserted).
8. Determinism: two machines, one frame, all engines live; the
   seam's NULL posture (no rx calls → RXD reads 1, MARK idle —
   B-3a); reset postures asserted (TSRE reads 1 at reset —
   DiagROM's own polling posture, B-3b); a sustained break fed
   back yields ONE character then silence (edge-hunting, B-4).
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
| RX sampling phase | **CONVENTION CC-28** — the corpus gives the interval, never the phase (M-6, executed absence) | floor(3·(RATE+1)/2) after the edge; row |
| SRC-8 | reconciliation recorded | level vs edge |
| 371-vs-373 | tolerance note, no model impact | row |
