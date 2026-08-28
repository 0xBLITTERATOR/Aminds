# Ports/Potentiometers — Design Document (R0418, Gate 1, rev 2)

Revision 2 (2026-08-29), against ADR-0033 rev 2 and the Gate 0
record rev 2. Revision 1 is superseded: it deferred its binding
spellings to an ADR that had three of them wrong, and shipped no
implementation specification. The spellings now live in
`specs/ports_implementation.md`; this document covers the shape and
the acceptance surface.

## 1. Shape

Nine state members, seven decode rows, three seams, two engine
stages at two granularities (per-CCK quadrature; per-line pots at
the existing `hpos == 0` boundary). No interrupt state, no DMA, no
arbiter surface, no pointer. See ADR-0033 D1-D7 and the spec.

## 2. Acceptance suites — new `tests/machine/test_ports.c`

1. **Registers.** The seven selects decode with the right classes;
   the executed probe sweep of all seven against every existing
   suite is pasted in the release's Gate 3 notes; write-only
   addresses read back the window placeholder.
2. **The discharge window, both profiles.** After POTGO START, no
   count for exactly 7 lines on NTSC and 8 on PAL, counting from the
   line after the write lands (D7's N+1); the first increment on the
   next line. Asserted against `am_machine_profile_a500_ntsc` and
   `_pal` by name, not against a literal.
3. **The per-line machine.** Increment below target; hold at target;
   held across the rest of the frame until the next START; a second
   START re-zeroes and re-arms (node0187).
4. **Full scale and wrap, split per ADR D2.** (a) a legal target
   within the profile's countable-line budget never wraps in-screen,
   both profiles; (b) NTSC full scale: target 255 is reached exactly
   at the last countable line (262 − 7 = 255) and holds — the
   representability the in-band target buys; (c) the OPEN input
   (`pot_open`) wraps in-screen on PAL (304 countable lines), named
   in the test as a disclosed out-of-spec consequence, not a
   violation of node0186.
5. **The I/O port, all three documented configurations** (D4):
   OUT=0 senses the external level; OUT=1/DAT=1 is the pull-up
   idiom and reads **0 when the button is pressed**, 1 when not
   (node018B verbatim in the CHECK message); OUT=1/DAT=0 drives low.
   Plus: POTGOR's OUT bits 15/13/11/9, START bit 0 and ID bits 7-1
   all read 0; setting OUT clears that channel's running bit and
   clearing OUT does not resume it (CC-31).
6. **Figure 8-2 as four direct rows.** (V,VQ) → (D1,D0) = (1,0),
   (0,1), (1,1), (0,0), asserted as the truth table it is.
7. **Quadrature stepping.** A full Case-1 pin sequence increments
   four times; Case 2 decrements four times; the direction
   convention bound to node010A by name (right/down increment,
   left/up decrement); wrap in both directions (node0181); Table
   8-2's four worked examples as decode vectors; the illegal
   transition leaves the count unchanged (CC-35).
8. **Table 8-3 decodes and the idle read.** Idle JOYxDAT = $0000
   (not $0303); Right = bit1, Left = bit9, Back = 1⊕0, Forward =
   9⊕8, each asserted by pulling the right pin; the paddle-button
   reading of the same pins named in a comment (F-PT7).
9. **JOYTEST.** Writes bits 7-2 of all four counters at once; the
   low two bits survive and still track the pins afterwards.
10. **Determinism and the null posture.** Two machines, all engines,
    equal by `machine_state_equal` over a frame; with no seam calls
    at all the model runs the absent postures (all pots open, pins
    idle high) and stays deterministic.
11. **No interrupt surface.** A full frame of port activity —
    START, crossings, quadrature steps, JOYTEST — leaves INTREQ and
    INTENA bit-identical (D6).
12. **The N+1 contract.** A POTGO START landing exactly at a line
    boundary is first seen on the following line, asserted as the
    stated contract rather than discovered (D7).

## 3. The one amendment to a frozen suite

`tests/machine/test_serial_uart.c:513` asserts $034 decodes
CLASS_NONE (R0417's no-mirrors evidence). $034 is POTGO. The
assertion is re-pointed at an offset still unclaimed after R0418,
with a comment naming R0418 as the claimant and preserving R0417's
original point. §7.7 justification recorded in the Release Document.
