# R0417 — Serial UART Implementation Specification (binding)

Authority (§11.1): ADR-0032 (Accepted subject to ratification,
rev 3 + condition pass) + the design rev 3. Where they name a
decision or value, do not re-decide it. Three Gate 2 reports are
the record.

## S-1 Chipset state
ADR D1's ELEVEN-scalar table verbatim, including the three NONZERO
resets (`ser_tsr` $0001 — Figure 8-12's idle picture; `ser_rxd` 1
and `ser_rx_prev` 1 — MARK idle). Field-by-field reset lines (the
CIA $FFFF precedent). The THIRTEEN machine_state_equal definitions
need no edit — verify; test_serial_uart's is the fourteenth.

## S-2 Registers — 3 rows in the ONE table
SERDAT $030 W (the machine event: nonzero load, zero = no-op with
NO TBE edge); SERDATR $018 R (PLAIN read — ADR Alt D; composition
per D4: 15=ser_ovrun, 14=INTREQ bit 11 mirror, 13=the LEVEL
ser_dat==0, 12=the TSRE predicate, 11=ser_rxd live, 9-0 per SRC-9
per-mode; unused positions read 0, conventional); SERPER $032 W.
ADKCON bit 11 consumed (TXD mask). The select sweep is DONE
(attempt 1's probe: zero hits) — inherited.

## S-3 The engine (`ser_tick`, with aud/dsk before `derive_ipl`)
D2/D3 verbatim: the move on `ser_tsr == $0001` ALONE, at the bit
boundary, the load REPLACING the shift (`ser_tsr := ser_dat << 1`),
restart-from-stopped on the write; TBE edge (INTREQ bit 0) at the
move; shifting LSB-first per (RATE+1) CCK; TSRE = the FULL
predicate `(ser_tsr == $0001) && (ser_dat == 0)`, check-BEFORE;
UARTBRK as a TXD mask. RX: per-CCK edge-hunt on ser_rx_prev;
CC-28's first sample at floor(3·(RATE+1)/2) after the edge, then
per (RATE+1); 8/9 bits (LONG) + the stop, sampled-stored-never-
checked; SRC-9's per-mode landing; RBF (bit 11) at completion;
OVRUN at a completion with INTREQ.RBF pending, the new word
LOADING (CC-29), cleared ONLY by the bit-11 INTREQ clear; the
seam raises nothing (no new derivation point). Ordering per D6.

## S-4 The seam and observables
`am_chipset_serial_rx(chipset, level)` (sets ser_rxd; nothing
else); `am_chipset_serial_tx(chipset)` (the live TXD level —
polled once per CCK after the tick, stable per bit). Byte decode
is tools-side, SERPER-derived rate.

## S-5 Acceptance — new `tests/machine/test_serial_uart.c`
Design §4's nine groups verbatim, including: the four TX anchors
($01AB=10, $0100=10 — the rescued $00 byte, $03AB=11, $0001=2);
the byte-read of $DFF018's high lane with bit 5 = TBE (m-25 —
DiagROM's actual poll); the reset postures (TSRE=1, TBE=1 via the
level, RXD=1); OVRUN with gap=0 pinned + the overwrite + the
bit-11-only clear; break-loopback one-character-then-silence;
determinism with all engines. Register in CMakeLists under verify.

## S-6 The DiagROM instrument (tools-side, NOT in verify)
`tools/fetch_diagrom.sh` (official binary → gitignored path, the
fetch_vectors.sh shape) + `tools/run_diagrom.py` (or .sh):
am_memory_load_rom + reset + N frames of am_bus_elapse + TX
bit-stream decode at the MODELED SERPER rate; prints the captured
early-start serial dump. Run when available; its findings are
REPORTED, never auto-fixed; any DiagROM-side defect is
FRANCESCO'S to report personally. The in-suite smoke test uses a
hand-rolled minimal ROM only.

## S-7 Regression discipline
`verify`: 27,017/0 before; after — every prior suite unchanged,
plus test_serial_uart fully passing; four discipline checks green
(the UART touches no storage — check (4) unaffected). Smallest
Correct Change; C99 house style with node/F-SR citations.
