# ADR-0042 — The Denise quiescence gate: writing the idle pipeline's constants instead of computing them

- **Status:** **Proposed** (Gate 1 draft, 2026-09-04). Blind Gate 2
  review queued behind R0432's. **Model, read from the settings files:**
  project `.claude/settings.json` — `permissions` only; user file —
  `"model": "opus"` (Gates 0/1 on Opus: rule-13 deviation, recorded
  under rule 14; Gate 0 escalates Gates 2 and 3 to Opus in their own
  right). Release document:
  `releases/R0433_Denise_Quiescence_Gate/R0433_Denise_Quiescence_Gate.md`.
- **Date:** 2026-09-04.
- **Release:** R0433 (RTF-3's second release). Gate 0 record:
  `releases/R0433_Denise_Quiescence_Gate/docs/research_gate0.md` —
  F-DQ1–F-DQ5 are defined there; F-DNn/C-DNn are R0427's, F-DSn/C-DSn
  R0428's, F-CXn/C-CXn R0429's.
- **Design owner:** the Denise ADRs. This ADR changes WHEN the pipeline
  is computed, never WHAT it computes; its Gate 2 is the Denise owner's
  review (Prompt 2, rule 4; Prompt 3 §3.1's equivalence obligation).
- **Amends, in place and dated (at Gate 3):** **ADR-0037** D3 (the
  pixel engine gains a gated path whose outputs are D3's own constants
  under F-DQ2's predicate) and D5 (the publication contract is
  restated as satisfied by both paths); **ADR-0038** D3/D5 (the sprite
  pipeline and the presence buffer, same); **ADR-0039** D3 (the
  per-period collision evaluation reduces, under the predicate, to a
  per-clock OR of a CLXCON constant — C-CX3's granularity unchanged).
  No convention of theirs changes; C-DN8's registered trigger
  ("measured Core 0 per-line video cost on the Pi 4 exceeding the
  Platform Output milestone's line budget — owner: the Platform Output
  ADR") is noted as the row this work touches without discharging.
- **Ground truth:** the R0427–R0429 records (node0068, node0067,
  node0025, node00BE via F-DN17, F-DN4, F-CX2, F-DS8); the model's own
  ratified engine as the object of the equivalence. Emu68/WinUAE not
  consulted.

## Context

`den_tick` runs four hires periods every colour clock regardless of
what BPLCON0, the serializers or the sprite converters hold; each
period costs six serializer taps, a colour selection, eight converter
steps, a merge and a fifteen-bit collision test. On the host proxy the
idle Denise engine is 42.19 of 62.77 ns/CCK — two thirds of the
machine's per-clock cost with the R0362 guest, whose display window is
open (reset values) but whose serializers, histories and converters
are all empty (`research/RealTime_Fidelity_Recovery/attribution.md`
§4). Under §4.5.1/§17.7 that is a fidelity deficit. The Gate 0 record
derives, from the ratified engine itself, a predicate under which
every output of a colour clock is a constant of COLOR00, CLXCON, the
window registers and the beam (F-DQ2), the two write sites that can
falsify it (F-DQ3), and an equivalence that holds at every instant
(F-DQ4). This ADR decides how the model carries that predicate and
proves the equivalence. It gives back nothing on a live display: its
return is the idle case — text screens, boot before the display opens,
any program with BPU = 0 — and it is recorded as such.

## Decisions

### D1 — State: two derived flags and one cached constant

`am_chipset_t` gains:

- `uint8_t den_pf_quiet` — 1 iff `den_sr_left == 0 && den_out == 0 &&
  den_hist[0..5] == 0` (the playfield half of F-DQ2's predicate).
- `uint8_t den_spr_quiet` — 1 iff `spr_armed[0..7] == 0 &&
  spr_sr_left[0..7] == 0` (the sprite half).
- `uint16_t den_hits_idle` — the collision bits one in-window period
  contributes when `code = 0` and `present = 0`: `PF1_PF2` iff every
  CLXCON-enabled odd plane's MVBP bit is 0 AND every enabled even
  plane's is 0 (vacuously true with none enabled — C-CX8's own
  reading), else 0. Never any sprite bit.

All three are caches of pure functions of other machine state (the
same placement argument as R0432's D1 and the derived per-CCK scalars
since R0410): recomputable at any time, invisible to every register
read, compared by the determinism suites as part of the struct, and
asserted equal to their definitions at every colour clock of the
acceptance suite's scenarios. Reset: `den_pf_quiet = 1`,
`den_spr_quiet = 1` (every serializer, history, converter and arm flag
is 0 at reset — ADR-0037 C-DN6, ADR-0038 D1), `den_hits_idle = PF1_PF2`
(CLXCON = 0 at reset, C-CX4 — which is exactly why an unprogrammed
machine reads CLXDAT = $0001, ADR-0039's standing fact).

### D2 — Invalidation and re-derivation

- **BPL1DAT write** (the case that calls `den_load`, whatever the
  writer — CPU, Copper or the fetch engine's delivery): `den_pf_quiet =
  0`. The only site that loads a serializer (F-DQ3).
- **SPRxPOS / SPRxCTL / SPRxDATA / SPRxDATB writes** (thirty-two
  offsets, one case, whatever the writer — sprite DMA delivers through
  it, ADR-0038 D2/D3; Gate 2 verifies `spr_deliver`'s route): `den_spr_quiet
  = 0`. Only DATA arms and only CTL disarms, but the rule "any sprite
  register write clears the flag" is the one a reader can verify
  against the one case; the cost is one ungated clock per write.
- **CLXCON write**: recompute `den_hits_idle`. It does not touch the
  flags (F-DQ3).
- **COLOR00 write**: nothing — the gated clock reads `den_color[0]` on
  every clock, which is exactly C-DN1's "takes effect from the first
  period emitted after it lands" (the write lands between ticks; the
  next tick's four periods use it in both models).
- **Every UNGATED clock ends by re-deriving both flags** from their
  definitions (six u64 compares and one u8 for the playfield; sixteen
  u8 for the sprites) — the only place a flag is SET; the moment a
  serializer drains, the history clears and the last converter
  finishes, the next clock is gated. While gated, nothing but the two
  write sites can change the inputs, so no per-clock re-derivation is
  needed.
- **Not invalidated, with the reason (F-DQ2/F-DQ3):** BPLCON0
  (BPU, HIRES, HOMOD, DBLPF), BPLCON1 (scroll), BPLCON2 (priority),
  DIWSTRT/DIWSTOP (read per clock by both paths), COLOR01–31 (never
  selected under the predicate), CLXDAT reads (the OR re-applies at
  the next in-window clock — C-CX3), BPLxDAT for x ≠ 1 (they load
  `bpl_dat`, consumed only by the BPL1DAT load).

### D3 — The gated clock

At the top of `den_tick`, after the `hpos == 0` line publication
(untouched):

```c
if (chipset->den_pf_quiet && chipset->den_spr_quiet) {
    uint16_t rgb = chipset->den_color[0];
    int any_in_window = vertical_open && (window overlaps periods p0..p0+3);
    for (q = 0; q < 4; q++) {           /* the four buffer entries */
        if (den_units < AM_CHIPSET_DEN_LINE_PERIODS) {
            den_line[cur][units] = rgb; den_code[cur][units] = 0;
            den_spr[cur][units] = 0; units++;
        }
    }
    if (any_in_window) { clxdat |= den_hits_idle; }
    chipset->den_hold = rgb;
    return;
}
```

The window test is the ungated path's own (`vertical_open` from
`bpl_vertical_open`; `p = 2·hpos + (q ≥ 2)`; `p ≥ HSTART && p < HSTOP`),
evaluated as the overlap of `[2·hpos, 2·hpos + 1]` — the two lores
positions of the clock, each covering two periods — with `[HSTART,
HSTOP)`; **the ungated path's `in_window` differs per period only at
the window's edges, and the OR is idempotent, so "any period in the
window" is the exact condition for the clock's contribution.** Outside
the window and inside it the colour is `COLOR00` alike (F-DQ2), so the
buffer entries need no per-period window distinction. `den_hold` ends
the clock at `rgb` in both models (the ungated one assigns it four
times).

### D4 — The proof: equivalence at every instant, and the Denise-state golden

**The argument** is F-DQ2–F-DQ4: under the predicate every per-period
output is a constant, the gated clock writes those constants, the
state the gated clock does not touch is state the ungated clock would
not have changed, and every reader lands between ticks. No convention
is added and no granularity is disclosed beyond C-CX3's existing one.

**The instrument — the Denise-state golden**, the same shape as R0432's
audio golden and `rulez68k.golden`: for each scenario, per colour
clock, `clxdat`, `den_hold`, `den_units`, `den_out`, `den_sr_left`, the
eight `spr_out`; per line (at the publication instant) the three
buffers over `den_done_units` entries plus `den_done_vpos`. Generated
by a test from main BEFORE the edit and committed under
`tests/machine/golden/denise_state_<scenario>.golden`; reproduced byte
for byte after. Scenarios: the R0427, R0428 and R0429 suites' scenario
drivers; node02CC lores_playfield, node02CD hires_playfield (both LOF
arms since R0431), node02D1 HAM_playfield, node02D3 sprite_move; this
release's own: (i) 100 idle PAL frames; (ii) COLOR00 written mid-line
while idle, by the CPU and by the Copper; (iii) BPU raised mid-line
after idle stretches of 20 and 200 periods (histories non-zero and
zero), then BPL1DAT written; (iv) a sprite armed mid-line while the
playfield is idle, and left to finish its sixteen bits; (v) CLXCON
changed and CLXDAT read at every colour clock of one line while idle,
with the window open; (vi) the window closed and reopened mid-line by
DIWSTRT/DIWSTOP writes; (vii) BPLEN off with BPU ≠ 0 after a display
(C-DN5's run-dry, then quiescence); (viii) an NTSC long line and a
313-line PAL field (R0431's).

### D5 — Gate 3 bounds and Gate 4 obligations

**Files:** `include/aminds/am_chipset.h` (three fields; the engine's
description), `src/machine/am_chipset.c` (`den_tick`'s gated path and
the end-of-clock re-derivation; the BPL1DAT, SPRx and CLXCON write
cases; reset), `src/hal/rpi4/main.c` and `mmu.h` (the `sizeof`
figure, measured), a new `tests/machine/test_denise_quiescence.c`,
the goldens, `CMakeLists.txt`, the release folder, the state file at
Gate 5, the three Denise ADRs' annotations. **No other file.** No
frozen suite changes (verified by the sweep: `den_tick`, `den_pf_quiet`,
`den_spr_quiet`, `den_hits_idle`, `four hires periods`, `every colour
clock`, `per period`, `continuous`).

**Obligations:**
1. Goldens generated from main before the edit; reproduced byte for
   byte after; the generator deterministic (two generations identical).
2. The invariant: both flags and the constant equal their definitions
   at every colour clock of every scenario.
3. The R0427 (playfield), R0428 (sprites), R0429 (collisions) and R0431
   suites unchanged and green; the full `verify` green.
4. CLXDAT reads $0001 from reset and re-sets on the clock after each
   read while the window is open (ADR-0039's standing fact and C-CX3).
5. Resume: after an idle stretch longer than 64 periods, BPL1DAT
   written mid-line produces the same first pixel, at the same period,
   as the ungated golden (C-DN10's tap from a zero history).
6. A sprite armed mid-line while idle displays identically (C-DS1,
   C-DS2) and the presence buffer records it identically (C-DS4).
7. The host figure: `timed68k` Release before and after, same host and
   session; expected saving most of 42 ns/CCK; labelled as the proxy.
8. The target figure: owed to RTF-3's shared campaign (Francesco's).
9. **Mutations Gate 3 must catch:** the BPL1DAT invalidation removed
   (data written, never displayed); the SPRx invalidation removed (a
   sprite armed, never displayed); the `den_out == 0` term dropped from
   the playfield predicate (a stale `den_out` bit shifted into a history
   one period late on resume); the `den_hist == 0` term dropped (BPU
   raised within 64 periods of the last data reads a zero where the
   ungated model reads a 1 — scenario iii's short stretch); the OR made
   per line instead of per in-window clock (a CLXDAT read mid-line
   returns 0 on the next clock where the ungated model returns $0001 —
   scenario v); `den_hold` not updated (a HAM line after an idle line
   starts from the wrong hold — C-DN2); `den_hits_idle` not recomputed
   at CLXCON writes (scenario v); the flags re-derived at the START of
   the ungated clock instead of its end (one clock of stale gating);
   reset leaving a flag 0 (no saving — the invariant, not a golden).

## Alternatives considered and rejected

- **(A) Gate on BPU = 0 (the register) instead of on the serializers'
  and histories' state.** Rejected: with BPU = 0 the serializers and
  histories still shift (F-DQ1 a–b) and are read the moment BPU is
  raised (scenario iii); a register-keyed gate would freeze them and
  change the first pixels after the raise — a divergence the golden
  would catch and that a real display would show.
- **(B) Gate on "window closed" as well, to skip the buffer writes.**
  Rejected: the buffers are written outside the window too (border
  colour, code 0) and the publication contract needs every entry
  (ADR-0037 D5); the writes are the cheap part.
- **(C) Fill the whole line's buffers at `hpos == 0` when idle.**
  Rejected: a COLOR00 write mid-line takes effect from the next period
  (C-DN1); a prefilled line would carry the old colour past the write.
  Per-clock writes reproduce C-DN1 exactly.
- **(D) OR `den_hits_idle` once per line at the first in-window clock.**
  Rejected: a CLXDAT read between two in-window clocks would then
  leave bit 0 clear until the next line, where the ungated model
  re-sets it on the next clock (obligation 4, mutation list).
- **(E) One flag for both halves.** Rejected: a sprite crossing an
  idle playfield is the common case (a pointer over a blank screen);
  two flags let the playfield half stay gated in a future refinement
  that runs only the sprite half — not done here (Smallest Correct
  Change), recorded so the split is not read as accidental.
- **(F) Do nothing until the target session.** Rejected by Francesco's
  decision of 2026-09-04 (as R0432's F).

## Consequences

- An idle Denise costs a window test, twelve stores, one OR and one
  hold store per colour clock instead of four full periods; a live
  display costs exactly what it did.
- The Display Representation, CLXDAT, the HAM hold and the resume
  behaviour are byte-identical to the pre-change model on every
  scenario the golden covers — the golden becomes a frozen instrument
  the Platform Output work inherits (its consumer reads the same
  lines).
- Three fields; the HAL assertion moves.
- ADR-0037 D3/D5, ADR-0038 D3/D5, ADR-0039 D3 annotated in place; no
  convention changes; the C-DN8 trigger row stays with its owner.
- The ungated-engine pattern loses its largest instance; serial
  remains (its own release, below the noise on the host).
- Live-register rows at the freeze: none new; the RTF-3 campaign row
  gains "R0433 — target figure owed".

## Future implications

- The sprite-only refinement (alternative E) if a measured display
  workload shows a pointer over a blank screen matters.
- Next-event scheduling (E1) would consume these flags as "Denise has
  no next event", exactly as R0432's mask.
- The Platform Output work's per-line consumer meets the idle line as a
  uniform line and may exploit it on its own side (the C-DN8 trigger's
  remedy, "banding/scheduling on the presentation side").
