# Ports/Potentiometers — Design Document (R0418, Gate 1, rev 3)

Revision 4 (2026-08-29), against ADR-0033 rev 4 and
`specs/ports_implementation.md` rev 3. Revision 2's suite list is
superseded: suite 7 asked for acceptance vectors the manual's own
arithmetic cannot supply, suite 12 could have been written in a way
that tested nothing, and six surfaces the project's own standing
discipline requires were missing.

## 1. Shape

Nine state members, seven decode rows, three seams returning
`am_status_t`, **one** in-tick stage (the per-line pot machine at
the existing `hpos == 0` boundary) — the quadrature step lives in
`am_chipset_joy_pins`, because the seam call *is* the pin-change
event. No interrupt state, no DMA, no arbiter surface, no pointer.

## 2. Acceptance suites — new `tests/machine/test_ports.c` (fifteen)

1. **Registers.** The seven selects decode with the right classes;
   the executed probe sweep of all seven against every existing
   suite pasted in the Gate 3 notes; write-only addresses read back
   the window placeholder; **wrong-direction access** — a write to
   each of the five read rows vanishes without disturbing state
   (the assertion `test_serial_uart.c` makes for its own read row).
2. **Reset and init enumeration.** Every one of the nine fields
   asserted after `am_chipset_reset` — the standing discipline
   `am_chipset.c` states in its own reset comment ("a field left
   out here is a field that keeps its pre-reset value"). Then the
   same nine after `am_chipset_init` **without** a reset, which
   `am_machine_init` reaches: the three nonzero fields must already
   hold $0F/$0F/$FF, and `joy_cnt & 3` must agree with the phase
   `joy_pins` decodes to.
3. **The discharge window, both profiles.** After a CPU POTGO
   START, no count for exactly 7 line boundaries on NTSC and 8 on
   PAL, counted from the boundary after the write lands; the first
   increment on the next. Asserted against
   `am_machine_profile_a500_ntsc` and `_pal` by name.
4. **The per-line machine.** Increment below target; hold at
   target; held for the rest of the frame until the next START; a
   second START re-zeroes and re-arms (node0187); target 0 stops on
   the first countable line.
5. **Full scale and wrap.** (a) a legal target within the profile's
   countable budget never wraps in-screen, both profiles; (b) NTSC:
   target 255 is reached exactly 262 line boundaries after the
   write — one frame later, the instant node0187 says the guest
   reads — and holds; (c) the OPEN input wraps in-screen on PAL
   (8 + 256 = 264 < 312) and does not on NTSC (7 + 256 = 263 > 262), named in
   the test as the out-of-spec consequence it is, not as a
   violation of node0186.
6. **The I/O port, all three documented configurations.** OUT=0
   senses the external level; OUT=1/DAT=1 is the pull-up idiom and
   reads **0 when the button is pressed**, 1 when not (node018B
   verbatim in the CHECK message); OUT=1/DAT=0 drives low. Plus:
   POTGOR's OUT bits 15/13/11/9, START bit 0 and ID bits 7-1 all
   read 0; setting OUT clears that channel's running bit and
   clearing OUT does not resume it (CC-31); **CC-33 witnessed** — a
   pot-connected pin sensed with OUT clear reads its `pot_pin`
   level unchanged throughout charge and discharge, which is the
   convention, asserted as such.
7. **The phase invariant, asserted as a standing property.**
   `joy_cnt[i] & 3 == decode(pin pair i)` re-checked after EVERY
   mutation in suites 8, 9 and 10 — each stepping branch, each
   diagonal, and after JOYTEST — not only at init. It is the
   invariant D3's whole design rests on, and revision 2's blocking
   defect was precisely one branch that broke it.
8. **Figure 8-2 as four direct rows.** (V,VQ) → (D1,D0) = (1,0),
   (0,1), (1,1), (0,0) — the truth table, asserted as a table.
9. **Quadrature stepping.** A full Case-1 pin sequence increments
   four times; Case 2 decrements four times; the direction
   convention bound to node010A by name; wrap in both directions
   (node0181 — sourced from its sentence, **not** from Table 8-2,
   whose worked examples use the manual's own modulo-255 arithmetic
   and would assert a one-count error against a real 8-bit
   counter).
10. **Table 8-3 decodes, including the diagonals.** Idle JOYxDAT =
   $0000; Right = bit1, Left = bit9, Back = 1⊕0, Forward = 9⊕8,
   each by pulling the documented pin; **and the two same-pair
   diagonals** — forward+left and back+right, pressed AND released
   — which change both pins of a pair at once and are where
   revision 2's defect lived. The paddle-button reading of the same
   pins named in a comment (F-PT7).
11. **JOYTEST.** Writes bits 7-2 of all four counters at once; the
    low two survive; a pin transition immediately afterwards still
    decodes correctly against the written value.
12. **The three seams' contracts.** NULL chipset; uninitialised
    chipset; `i > 3`; `port > 1`; `levels > $0F`; a `count` that is
    neither 0…255 nor `AM_CHIPSET_POT_OPEN` — each returning the
    documented status and leaving state untouched. Plus the
    canonicalisation: setting a channel open zeroes its target, so
    two machines that differ only in a stale target compare equal.
    **And the level normalisation**: `am_chipset_joy_pins(c, 0, 2,
    0, 0, 0)` stores 1, not 2, and does not disturb the adjacent
    pin — the `am_chipset_serial_rx` "any nonzero stores 1"
    convention, asserted rather than assumed.
13. **Determinism, driven.** Two machines fed an IDENTICAL script —
    POTGO START, a pot target set and crossed, OUT toggled, a
    quadrature sequence through both seams, JOYTEST — equal by
    `machine_state_equal` at every step, so all nine fields are
    non-zero and varying while the comparison runs. (Revision 3's
    version drove nothing: with `pot_open` = $0F and no START,
    `pot_running` stays 0 and not one new field ever changes, so the
    memcmp proved only that zero equals zero.) Separately: the null
    posture — no seam calls at all — runs the absent postures and
    stays deterministic.
14. **No interrupt surface.** A full frame of port activity —
    START, crossings, quadrature steps, JOYTEST — leaves INTREQ and
    INTENA bit-identical (D6).
15. **The N+1 contract, by difference — with the right
    discriminator.** A CPU write settles *after* `am_chipset_tick`
    for its colour clock, so a START at the `hpos == 0` clock and
    one mid-line on the same line both meet the SAME next boundary
    and are indistinguishable. The pair that does differ by exactly
    one boundary is **the boundary clock versus the last clock of
    the previous line**: the earlier write is seen at the boundary
    it precedes, the later one only at the next. Two identical
    machines, those two placements, asserted as the difference.
    **Written as a CPU write, never a Copper MOVE** —
    `cop_move_allowed` suppresses every offset below $040, so a
    MOVE-based test would pass while testing nothing (node0060's
    `*`). (Revision 3 named a pair that a correct implementation
    makes identical; the suite would have failed against correct
    code.)

## 3. The one amendment to a frozen suite

`tests/machine/test_serial_uart.c:513` asserts $034 decodes
CLASS_NONE (R0417's no-mirrors evidence). $034 is POTGO. The
assertion is re-pointed at **$DFF1F8**, a permanently unlisted
offset (node0060 lists nothing between $1E4 and $1FE), with a
comment naming R0418 as the claimant. §7.7 justification in the
Release Document.
