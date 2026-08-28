# Ports/Potentiometers — Design Document (R0418, Gate 1)

**Status:** design for ADR-0033. The ADR's decisions are the
binding spellings.

## 1. State — ADR D1's list (Gate 2 verifies closure)

Eleven fields per ADR D1. Resets all 0 except the transcribed
idle-high postures (`joy_pins`/`joy_prev` $FF, `pot_pin` $0F —
pull-up idle, the R0417 MARK shape) and `pot_target` $FF×4 (the
sentinel: F-PT6's absent posture — never crosses, wrap). Three
seams: `am_chipset_pot_target(chipset, pot, count)`,
`am_chipset_pot_pins(chipset, levels)` (digital, bits 3-0),
`am_chipset_joy_pins(chipset, port, x, xq, y, yq)`.

## 2. Register map delta

Seven rows per ADR D5. POTGOR's composition per Figure 8-6's own
picture (DAT/pins at 14/12/10/8, zeros elsewhere incl. the
Paula-ID 7-1).

## 3. The engine

Per ADR D2-D4: per-CCK quadrature stepping; per-line pot
comparisons after CC-30's 8-line reset window; wrap at 255;
OUT-disconnect; held-until-START.

## 4. Acceptance suites — new `tests/machine/test_ports.c`

1. Registers: the seven selects; the executed probe sweep of all
   seven against every suite (reads AND writes) shown; W/R
   placeholders.
2. POTGO/START: counters zeroed, running; the 8-line reset window
   (no increment for exactly 8 lines — CC-30 asserted as the
   convention it is); per-line increment thereafter; target
   reached → held until next START; target 255 → wraps past 255
   within multiple frames but NEVER within one screen (node0186's
   own guarantee, asserted against PAL and NTSC line counts).
3. The I/O port: OUT/DAT drive and readback at 14/12/10/8; OUT
   disconnects the counter (running bit clears); all-zeros
   input-sensing; bits 7-1 read 0 (the Paula-ID row).
4. JOY quadrature: a Gray sequence on the seam steps the counter
   ±1 correctly both directions; bits 1-0 read the live pins;
   JOYTEST writes 7-2 of all four, low two untouched by it.
5. POTxDAT/JOYxDAT compositions (Y hi/X lo) per the App A tables.
6. Determinism: two machines, all engines; the seams' NULL
   posture (no calls → pots wrap faithfully, JOY pins read open).
7. No-interrupt assertion: a full frame of port activity leaves
   INTREQ untouched (the first engine with zero interrupt
   surface).

## 5. §17.6

| mechanism | class | note |
|---|---|---|
| Pot per-line machine | behaviorally sourced (node0186) | the target seam renders the comparison |
| CC-30 reset window = 8 lines | convention ("seven or eight") | row |
| Paula ID bits 7-1 = 0 | sourced ("presently 0" + Fig 8-6's zeros) + the I-8 row shape | row |
| 300 µs settle | recorded, not modeled (analog) | row |
| Quadrature decode | behaviorally sourced (node0038) | Gray stepping |
