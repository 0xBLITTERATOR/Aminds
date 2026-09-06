# R0439 — Implementation specification: the Denise out-of-window fast path

**Authority (§11.1):** ADR-0047 D2 (ratified) > ADR-0042 D3' (pending
Gate 2) > this spec > the tests > the code. This spec transcribes; it
decides nothing the two ADRs have not.

## 1. The change, in `den_tick` (`src/machine/am_chipset.c`), and nowhere else in the engine

### 1.1 A helper carrying the one spelling of the window compare

Immediately before `den_tick`:

```c
/*
 * R0439 (ADR-0042 D3', ADR-0047 D2) - THE WINDOW COMPARE, SPELLED ONCE
 * IN THE MODEL CODE. The per-period test den_tick's step 4 has always
 * made, moved into a helper so the out-of-window fast predicate can ask
 * the same question for the colour clock's two lores positions without
 * a second spelling (ADR-0037 D8's discipline; structural check 16 -
 * counted over the model code, as check 6 is: the research-only
 * classifier am_ep_den_class under #ifdef AM_ENGINE_PROFILE carries its
 * own copy of the horizontal compare, the recorded test-layer
 * exclusion). Called from two statements in den_tick - the predicate
 * (two call expressions, one per lores position) and step 4's
 * per-period test: three call expressions, no caller elsewhere.
 *
 * PLACED BESIDE den_tick, NOT BESIDE bpl_vertical_open, and D8's own
 * clause for a horizontal twin ("if a horizontal twin is written it
 * lives beside it") is answered rather than skipped: this is Denise's
 * COMPOSITE test (vertical AND horizontal), not the fetch engine's; it
 * takes vertical_open as an ARGUMENT precisely so it adds no
 * bpl_vertical_open caller (check 6 stays at 2 and the V8 = /V7
 * complement keeps its one spelling); and bpl_tick does not share it.
 * Plain `static`, as every local helper in this file is.
 */
static int den_in_window(int vertical_open, uint16_t p,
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
             * would produce - see the predicate's comment. in_window is
             * kept as step 4's documented constant, though no kept step
             * reads it (step 6 reads merged/code/present, the hold rgb). */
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
touched** — not re-indented, not moved. **The else branch re-indents
the ~70 lines of steps 4, 5b and 5c, three large comment blocks
included** — unavoidable under the decided shape; Gate 4's bounds
audit reads that hunk as indentation plus the one changed line (the
step-4 test becoming a call), nothing else. `p` is computed only in the
else branch (it is used only there).

### 1.4 What must be byte-for-byte identical afterwards

The comment texts of steps 1-3, 5b, 5c and 6 stay; step 4's comment
gains one sentence pointing at 1.1; **the D3 playfield-skip banner
inside the loop** ("R0433 (ADR-0042 D3) - THE PLAYFIELD SKIP …") gains
one sentence naming D3' — that is the one banner the ADR's D5 addendum
lists. The function banner of `den_tick` ("a scan line is not an event
in Denise") is not touched. No other
function changes. `sizeof(am_machine_t)` is unchanged (asserted by the
existing `_Static_assert` in `src/hal/rpi4/main.c` through
`check_rpi4_driver_syntax.sh` inside `verify`).

## 2. The proof artefacts (Gate 3, in this order)

1. **Commit 1 — goldens from the unmodified engine.** Add scenarios
   (ix)–(xiii) of ADR-0042 D5's R0439 addendum to
   `tests/machine/test_denise_quiescence.c`'s `k_scenarios[]`; run the
   generator; commit the five new goldens under `tests/machine/frozen/`
   with the parent hash and sha256s recorded in the Gate 3 notes. The
   twenty-four existing goldens are not regenerated.
2. **Commit 2 — the engine change** (§1) and the sixteenth check. All
   twenty-nine goldens reproduce byte for byte (the suite's header
   comment, which still says "Twenty-three deterministic scenarios"
   against the twenty-four on disk, is corrected to twenty-nine in
   commit 1); the R0362 and busy
   frozen guests reproduce (the R0375 golden and the busy golden);
   `verify` green.
3. **Mutations** (ADR-0042 D5 addendum) applied one at a time on a
   scratch branch, each caught by the named artefact, recorded in the
   Gate 3 notes; the two "no golden fails" cases recorded as such.

### 2.1 Scenario definitions

- **(ix) busy display, the guest's window — a MODE_REGISTER
  reconstruction, not the guest binary** (the suite has no driver for
  a 68000 image and its MODE_PROGRAM records once per line; the guest
  binary's own bit-identity is the frozen busy golden of step 2), built
  on the suite's `setup_dmawake` stage (`test_denise_quiescence.c:905`),
  which already writes DIWSTRT `$2C81`, DIWSTOP `$2CC1`, DDF `$38`/`$D0`,
  BPU 1 and the plane pattern; (ix) differs in BPL1MOD (the guest's 0,
  the stage's −40), DMA on from the start, the Copper list, and a
  full-frame length.
  DIWSTRT `$2C81`, DIWSTOP `$2CC1` (HSTART 129 odd, HSTOP 449 odd —
  **one split colour clock at each edge of every open line: hpos 64,
  p0 = 128 out / p1 = 129 in; hpos 224, p0 = 448 in / p1 = 449 out** —
  the edge witness), DDFSTRT `$38`, DDFSTOP `$D0`, BPLCON0 `$1200`, one
  bitplane at a fixed pattern, BPL1MOD 0, a Copper list moving COLOR00 at
  hpos 0 of lines `$40`, `$50`, … `$F0` (the busy guest's list), DMACON
  DMAEN|BPLEN|COPEN (no audio: it changes nothing in the Denise record);
  one PAL frame after the frame in which the display opens.
- **(x) busy display, second window — both horizontal edges on
  colour-clock boundaries.** As (ix) with DIWSTRT `$3C70` (VSTART 60,
  HSTART 112 — even) and DIWSTOP `$1CB0` (VSTOP 284; HSTOP = `$B0` + 256
  = 432 — even, ON the 454-position line, an ~11-colour-clock right
  border). No colour clock is split by either edge: the control that the
  predicate fires on exactly the right clock and not one early or late,
  and the second DIWSTRT setting ADR-0047 D2's per-line comparison
  requires. (The first draft's DIWSTOP `$1CD1` gave HSTOP 465, past the
  line's last position 453 — no right border at all; corrected at Gate 2
  attempt 1, B-3.)
- **(xi) COLOR00 in the border and in blanking.** As (ix) with two added
  WAIT/MOVE pairs, **in this list order** (the Copper restarts from
  COP1LC each vertical blank and a WAIT for a line already passed is
  never satisfied): first WAIT (line `$20`, hpos `$40` — vertical window
  closed) then MOVE COLOR00; then the existing `$40`, `$50` pairs; then —
  **replacing the guest's own line-`$60`/hpos-0 pair** — WAIT (line
  `$60`, hpos `$E2` = 226, **a border clock — hpos `$E0` = 224 is the
  split clock, not the border**) then MOVE COLOR00; then `$70` … `$F0`;
  then the wait-forever pair. The datum is the LANDING
  clock, not the WAIT clock. `cop_tick`'s sequence (**ADR-0027 Decision 3's
  even-slot class and Decision 4's WAIT semantics** — "on satisfy: one
  WAKEUP slot claim … the wake-up claims the FIRST eligible slot
  at-or-after satisfaction", F-CP1; ADR-0036 D8 adds only the blitter's
  BFD gate, which this scenario does not exercise): the satisfied WAIT
  turns WAITING into WAKEUP and, in the
  same tick if the slot is CPU-eligible and unclaimed (hpos 226 is even
  and in the border — it is), the **wake consumes that slot** and the
  state becomes FETCH1; the two words are then fetched on the **next two
  eligible unclaimed even slots** — hpos 0 and hpos 2 of line `$61` (no
  bitplane claim there: DDF opens at `$38`) — and `cop_execute` runs at
  the end of `cop_tick` on the FETCH2 clock. Because `am_chipset_tick`
  calls `cop_tick` **before** `den_tick` within a colour clock (ADR-0015
  D4 — the order F-OW4 rests on), the new COLOR00 is read by **the first
  of that clock's four periods**, hpos 2 of line `$61` — exactly the
  per-colour-clock granularity this scenario witnesses. The golden
  records the clock; the derivation above is checked against it, not
  the other way round.
- **(xii) a sprite in the border, playfield quiet.** DIWSTRT/DIWSTOP as
  (ix); DMACON DMAEN|COPEN — **sprite DMA off**: the sprite is armed
  manually (node00C7's manual mode, as scenario (iv) does —
  `setup_spridle`, `test_denise_quiescence.c:952`, writes no DMACON, and
  `script_sprarm`, `:976`, arms by register with `arm_sprite`; with SPREN
  on and SPR0PT unset the
  DMA-fetched control pair would rewrite SPRxPOS/SPRxCTL and disarm the
  channel — F-DS1); **BPLEN off and BPU 0** — the playfield
  flag stays 1 **because `den_load` never runs** (no BPL1DAT write; no
  plane-1 landing — with BPLEN off `bpl_tick`'s gate is shut, and BPU 0
  would shut it too), so nothing clears it from its reset value
  (ADR-0042 D1/D2, check (15)); node0068's F-DN17 is a display
  statement, not the ground. Sprite 0 armed by SPRxDATA with SPRxPOS
  HSTART = lores 40 (outside `[129, 449)`) on a line inside the vertical
  window, data `$FFFF/$0000`; run the line. Expected in both builds:
  `den_spr` bit 0 set in **thirty-two consecutive `den_spr` entries**
  (the buffer is per hires period: sixteen lores positions from 40, two
  periods each), `den_line` unchanged (COLOR00 — clipped, F-DS7),
  `clxdat` unchanged (out of window, C-CX1); `den_spr_quiet` = 0 **from
  the arming write to the end of that line** (before the write it is 1
  and the fast path fires on the line's earlier out-of-window clocks,
  correctly — the golden shows exactly that), so on the sprite's clocks
  the fast path does not fire.
- **(xiii) the split-clock witness.** `setup_idle`'s stage
  (`test_denise_quiescence.c:811` — no bitplane, no sprite: both
  quiescence flags 1 for the whole line) plus DIWSTRT `$2C81` / DIWSTOP
  `$2CC1`, **CLXCON left at its reset value 0** (`am_chipset_reset`,
  C-CX4 — the operand the whole expectation rests on: the closed form
  writes `PF1_PF2` on every in-window period iff `((CLXCON >> 6) &
  CLXCON & $3F) == 0`), and CLXDAT **read at every colour clock** of one
  line inside the vertical window — (xiii) borrows **only**
  `script_clxidle`'s per-clock `chip_clx(m)` read (`:1082`), **not** its
  CLXCON walk (that script rewrites CLXCON every clock; copying it would
  not produce the record below). The read-clears rule makes the
  per-clock collision write observable, and the MODE_REGISTER driver's
  order (script, `elapse1`, sample) gives each recorded `clxdat` exactly
  one colour clock.
  Expected in the unmutated build: the per-clock `clxdat` record reads
  `$0001` on hpos 64 through 224 and `$0000` outside. hpos 64 (p0 = 128
  out, p1 = 129 in) and hpos 224 (p0 = 448 in, p1 = 449 out) are the two
  clocks the window edge splits, and here — unlike (ix), where CLXDAT is
  never read (it saturates at `$0001`, so a missing set is invisible)
  and where, with BPL1MOD 0, the fetched data is zero from the fifth open
  line and `den_pf_quiet` oscillates back to 1 between landings (Gate 3
  F-1/F-2, measured on (ix) as specified) — the predicate's flags hold
  and CLXDAT is observed per clock, so a position-drop mutation fires
  the fast path on a split clock and the golden's `$0001` becomes
  `$0000`. This is the ONLY witness the two position mutations and the
  window-half mutation have (colour, code and presence cannot diverge
  under them — F-OW1's else branch and `den_pf_quiet` shortcut, F-OW2's
  quiet return; CLXDAT is F-OW3's); Gate 2 attempts 2 and 3 measured it
  with probes.

## 3. The sixteenth structural check (`tests/check_denise_structure.sh`)

Added after (15), in the file's form, with its reason stated as the
header states every check's: the violation it guards against — a
second spelling of the window compare, or a predicate evaluated per
period — is silent, plausible and wrong. Counts are **occurrence
counts** (`grep -oE … | wc -l`), not line counts, and are taken over
**`model_code`** — check (6)'s own `awk` exclusion of the `#ifdef
AM_ENGINE_PROFILE` blocks — so the check and the claim mean the same
thing:

- `p >= hstart && p < hstop` occurs exactly **once** in `model_code`,
  and that occurrence is inside `den_in_window`'s body — the range
  `sed -n '/^static int den_in_window/,/^}/p'` (check (12)'s idiom) —
  whose body is written on one line, and the check says so;
- `[^a-zA-Z_]den_in_window\(` occurs exactly **four** times in
  `model_code` — the definition, the two call expressions of the
  predicate's single statement, and step 4's per-period call — and the
  awk function-attribution idiom (with `den_in_window` added to the
  `sed` alternation, so the definition line resolves to its own name)
  yields the attribution set **`"den_in_window den_tick "`** exactly —
  the definition to itself, the three calls to `den_tick`, nothing
  else (spelled out so Gate 3 does not write check (10)'s
  `"den_tick "` comparison and fail on correct code);
- `fast = ` occurs exactly **once** in `model_code`, inside `den_tick`
  (attributed by the same idiom), its line number **smaller** than that
  of `for (q = 0u; q < 4u; q++)` within `den_tick`'s body
  (`sed -n '/^static void den_tick/,/^}/p'` — check (12)'s range — then
  `grep -n`); and the assignment's statement — the line and the next
  **four** (`grep -A4`; the statement is five lines as §1.2 spells it —
  the idiom checks (4) and (8) use with `-A2`/`-A4`) — contains
  `den_pf_quiet`, `den_spr_quiet` and `den_in_window` and none of
  `chipset->diwstrt`, `chipset->diwstop`, `bpl_vertical_open(`.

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
