# R0439 — Implementation specification: the Denise out-of-window fast path

**Authority (§11.1):** ADR-0047 D2 (ratified) > ADR-0042 D3' (pending
Gate 2) > this spec > the tests > the code. This spec transcribes; it
decides nothing the two ADRs have not.

## 1. The change, in `den_tick` (`src/machine/am_chipset.c`), and nowhere else in the engine

### 1.1 A helper carrying the one spelling of the window compare

Immediately before `den_tick`:

```c
/*
 * R0439 (ADR-0042 D3', ADR-0047 D2) - THE WINDOW COMPARE, SPELLED ONCE.
 * The per-period test den_tick's step 4 has always made, moved into a
 * helper so the out-of-window fast predicate can ask the same question
 * for the colour clock's two lores positions without a second spelling
 * (ADR-0037 D8's discipline; structural check 16). Two callers, both in
 * den_tick. vertical_open is bpl_vertical_open's answer, passed in - no
 * third caller of that helper (check 6).
 */
static inline int den_in_window(int vertical_open, uint16_t p,
                                uint16_t hstart, uint16_t hstop)
{
    return vertical_open && p >= hstart && p < hstop;
}
```

### 1.2 The predicate, once per tick, above the loop

After `vertical_open = bpl_vertical_open(chipset, timing->vpos);` and
before `for (q = 0u; q < 4u; q++)`:

```c
    /*
     * R0439 (ADR-0042 D3', ADR-0047 D2) - THE OUT-OF-WINDOW FAST
     * PREDICATE, the ONE thing computed above the loop (D3's sentence,
     * amended in place): no hires period of this colour clock is inside
     * the display window - neither lores position 2*hpos (periods 0,1)
     * nor 2*hpos+1 (periods 2,3) - and both quiescence flags hold. Under
     * it steps 4, 5b and 5c produce constants (F-OW1..F-OW3): the
     * border colour, no sprite, no collision bit - the last because
     * den_collide returns on !in_window (C-CX1), NOT because code and
     * presence are 0 (ADR-0042 D1's C-6). Both halves are load-bearing
     * on their own: drop the sprite half and converter state and
     * presence bits move in the border (C-DS4, F-OW2); drop the window
     * half and the collision closed form fires (F-OW3). den_pf_quiet is
     * conservative, not necessary (F-OW9): kept as ratified.
     */
    fast = chipset->den_pf_quiet != 0u && chipset->den_spr_quiet != 0u
           && !den_in_window(vertical_open, (uint16_t)(2u * timing->hpos),
                             hstart, hstop)
           && !den_in_window(vertical_open, (uint16_t)(2u * timing->hpos + 1u),
                             hstart, hstop);
```

`int fast;` joins the function's locals. No field is added to
`am_chipset_t`.

### 1.3 The loop: steps 4-5c behind the branch; everything else as today

The existing step-4 line `in_window = (vertical_open && p >= hstart &&
p < hstop);` becomes `in_window = den_in_window(vertical_open, p,
hstart, hstop);` — the same operands, the same result. The block from
step 4's `p = ...` through step 5c's `den_collide(...)` is enclosed in
the else branch of:

```c
        if (fast) {
            /* R0439 (ADR-0042 D3'): the constants steps 4, 5b and 5c
             * would produce - see the predicate's comment. */
            in_window = 0;
            code = 0u;
            rgb = chipset->den_color[0];
            merged = rgb;
            present = 0u;
        } else {
            /* steps 4, 5b, 5c - unchanged text */
        }
```

Step 6 (the one guarded store block), `den_hold = rgb;`, the `hpos ==
0` publication block and the two end-of-tick re-derivations are **not
touched** — not re-indented, not moved. `p` is computed only in the
else branch (it is used only there).

### 1.4 What must be byte-for-byte identical afterwards

The comment texts of steps 1-3, 5b, 5c and 6 stay; step 4's comment
gains one sentence pointing at 1.1. The D3 banner comment of `den_tick`
("a scan line is not an event in Denise") is not touched. No other
function changes. `sizeof(am_machine_t)` is unchanged (asserted by the
existing `_Static_assert` in `src/hal/rpi4/main.c` through
`check_rpi4_driver_syntax.sh` inside `verify`).

## 2. The proof artefacts (Gate 3, in this order)

1. **Commit 1 — goldens from the unmodified engine.** Add scenarios
   (ix)–(xii) of ADR-0042 D5's R0439 addendum to
   `tests/machine/test_denise_quiescence.c`'s `k_scenarios[]`; run the
   generator; commit the four new goldens under `tests/machine/frozen/`
   with the parent hash and sha256s recorded in the Gate 3 notes. The
   twenty-four existing goldens are not regenerated.
2. **Commit 2 — the engine change** (§1) and the sixteenth check. All
   twenty-eight goldens reproduce byte for byte; the R0362 and busy
   frozen guests reproduce (the R0375 golden and the busy golden);
   `verify` green.
3. **Mutations** (ADR-0042 D5 addendum) applied one at a time on a
   scratch branch, each caught by the named artefact, recorded in the
   Gate 3 notes; the two "no golden fails" cases recorded as such.

### 2.1 Scenario definitions

- **(ix) busy display, the guest's window.** DIWSTRT `$2C81`, DIWSTOP
  `$2CC1`, DDFSTRT `$38`, DDFSTOP `$D0`, BPLCON0 `$1200`, one bitplane
  at a fixed pattern, BPL1MOD 0, a Copper list moving COLOR00 at hpos 0
  of lines `$40`, `$50`, … `$F0` (the busy guest's list), DMACON
  DMAEN|BPLEN|COPEN; one PAL frame after the frame in which the display
  opens.
- **(x) busy display, second window.** As (ix) with DIWSTRT `$3C70`
  (VSTART 60, HSTART 112 — even) and DIWSTOP `$1CD1` (VSTOP 284,
  HSTOP $D1+256 = 465 — odd).
- **(xi) COLOR00 in the border and in blanking.** As (ix) with two more
  Copper MOVEs: one WAIT at (line `$60`, hpos `$E0` — past HSTOP/2)
  then MOVE COLOR00; one WAIT at (line `$20`, hpos `$40` — vertical
  window closed) then MOVE COLOR00. The publication record shows the
  colour change at the next period in both builds.
- **(xii) a sprite in the border, playfield quiet.** DIWSTRT/DIWSTOP as
  (ix), BPU 0 (playfield quiet by F-DN17), sprite 0 armed by SPRxDATA
  with SPRxPOS HSTART = lores 40 (outside `[129, 449)`) on a line inside
  the vertical window, data `$FFFF/$0000`; run the line. Expected in
  both builds: `den_spr` bit 0 set for the sixteen lores positions from
  40, `den_line` unchanged (COLOR00 — clipped), `clxdat` unchanged
  (out of window); `den_spr_quiet` = 0 for the line, so the fast path
  does not fire.

## 3. The sixteenth structural check (`tests/check_denise_structure.sh`)

Added after (15), in the file's form:

- `p >= hstart && p < hstop` occurs exactly once in `$code`, and that
  occurrence is inside `den_in_window`'s body;
- `den_in_window(` occurs exactly three times: the definition and two
  calls, both inside `den_tick`;
- `fast = ` (the assignment) occurs exactly once, inside `den_tick`,
  textually before `for (q = 0u; q < 4u; q++)`, and its statement
  contains `den_pf_quiet`, `den_spr_quiet` and `den_in_window` and no
  `chipset->diwstrt` / `chipset->diwstop` / `bpl_vertical_open(`.

PASS text names ADR-0042 D3' and ADR-0037 D8; FAIL text prints the
counts and the wanted values.

## 4. Measurement (Gate 4)

- Host: `busy68k` under `timed68k` Release, before (commit 1) and after
  (commit 2), same host, same session; recorded in
  `tests/host/validation_report.md`. Not a criterion.
- Target (Francesco's session, one boot): `build-rpi4-pmu/kernel8.img`
  rebuilt from commit 2; the `[PMU] den:vclosed` / `den:border` /
  `den:window` rows and the `none` runs' ratio, against session 2's
  70.1 / 73.6 / 194.0 and 125. The ratio is ADR-0047 D5's "busy
  re-measure"; the rule is not read here.

## 5. Out of bounds

Anything in §1 not listed; any change to `den_sprites`, `den_collide`,
`den_colour`, `den_load`, the SPRx/COLORxx write cases, reset, the
publication block, the re-derivations; any widening of the predicate
(F-OW9 is a recorded follow-on, not this release); the collapsed-loop
variant (ADR-0047 A8); the presentation side.
