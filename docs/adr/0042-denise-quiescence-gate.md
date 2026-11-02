# ADR-0042 — The Denise quiescence gate: skipping the pipeline's work, inside its own loop, when its outputs are constants

- **Status:** **RATIFIED by Francesco, 2026-09-04** ("i ratificate, go
  ahed", on the summary that presented ADR-0041, the ADR-0029 D7
  amendment and this ADR as three decisions), **implemented and FROZEN
  with R0433 the same day** (verify 28,462 / 0; twenty-four Denise-state
  goldens generated from the unmodified engine and reproduced byte for
  byte; the fifteenth structural check added). This is the clean
  ratified text produced at Gate 5; the two Gate 2 attempts (the Denise
  owner's review), the ratification and the Gate 3 annotations are
  recorded with their dates in
  `releases/R0433_Denise_Quiescence_Gate/docs/adr_history.md` and in the
  release folder's `gate2_review_attempt{1,2}.md` and
  `gate3_implementation_notes.md`. Nothing decided there is absent here.
- **Model:** Gates 0–3 configured on Opus (the user-level settings file
  pins `"model": "opus"`; the project file carries no pin) — a rule-13
  deviation for Gates 0 and 1, recorded under rule 14; Gate 0 escalates
  Gates 2 and 3 to Opus in their own right.
- **Date:** 2026-09-04.
- **Release:** R0433 (RTF-3's second release). Gate 0 record:
  `releases/R0433_Denise_Quiescence_Gate/docs/research_gate0.md` —
  F-DQ1–F-DQ5; F-DNn/C-DNn are R0427's, F-DSn/C-DSn R0428's,
  F-CXn/C-CXn R0429's.
- **Design owner:** the Denise ADRs. This ADR changes WHEN parts of the
  pipeline are computed, never WHAT they compute; its Gate 2 is the
  Denise owner's review (Prompt 2, rule 4; Prompt 3 §3.1's equivalence
  obligation).
- **Amends, in place and dated (at Gate 3):** **ADR-0037** D3 (the
  pixel engine's per-period steps gain two skip paths whose outputs are
  D3's own constants under F-DQ2's predicate; **and D3's rendering
  "a scan line is not an event in Denise" — `den_tick`'s banner — is
  amended: nothing about the PIXEL PIPELINE happens
  at the boundary, and the one thing that now does is the re-derivation
  of the sprite quiescence flag, which no pixel depends on**), D5 (the publication
  contract, restated as satisfied unchanged), **D6** (`den_load`'s two-site rule gains one line inside `den_load` itself,
  so both callers clear the playfield flag; no third call site);
  **ADR-0038** D3 (the sprite phase gains a skip path inside
  `den_sprites`), D5 (presence unchanged); **ADR-0039** D3 (the
  per-period collision evaluation gains, inside `den_collide`, the
  closed form of the `code = 0, present = 0` case — the SAME result the
  full evaluation gives, computed in three operations) and **D4's
  live-register row "No early-out on the continuous collision path"**
  (disposed: the bit is still set on every
  in-window period; what is removed is the six-plane loop that
  computes an answer the closed form gives, not the write; the code
  comment "recorded here so nobody later 'improves' it" is updated in
  place to say exactly that). No convention of theirs changes; C-DN8's
  registered trigger (Core 0 per-line video cost vs the Platform Output
  line budget — owner: the Platform Output ADR) is touched, not
  discharged.
- **Ground truth:** the R0427–R0429 records (node0068, node0067,
  node0025, node00BE, node00C7 via F-DN17, F-DN4, F-CX2, F-DS8); the
  model's own ratified engine as the object of the equivalence.
  Emu68/WinUAE not consulted.
- **R0439 (2026-09-06) proposed, implemented and WITHDREW an amendment
  D3' — the out-of-window fast path (ADR-0047 D2).** Drafted in place,
  blind-reviewed three times, implemented on
  `release/r0439-denise-out-of-window-fast-path` (goldens from the
  unmodified engine, every mutation caught, verify green), and **measured
  on the reference target: the whole busy run ~5% SLOWER** (the classes
  it fires on saved 5-7 cycles per colour clock; the in-window class —
  where it does not fire — cost 24 more; every engine's run slower). Not
  shipped; recorded as alternative (J) below. The full amendment text
  (D3', the D5 addendum, the D2 row and D3 sentence as amended) is in
  `releases/R0439_Denise_Out_Of_Window_Fast_Path/docs/adr_history.md`;
  the ratified text below is D1–D5 exactly as R0433 froze them.

> **Annotation, 2026-11-02 (ADR-0037 Amendment A1, R0551, RATIFIED 2026-11-02; in place).** D1's predicate loses its history term with the history (ADR-0037 D7-A1): `den_pf_quiet` is 1 exactly when no word is pending, `den_sr_left` is 0 (both parities dry; it is written as the larger of the two counts) and `den_out` is 0. D2's single clearing site (`den_load_words`) and D3's skip are unchanged; a pending entry keeps the flag 0, so the quiet run of ADR-0054 D2 is never taken across one.

## Context

`den_tick` runs four hires periods every colour clock regardless of
what the serializers, histories and sprite converters hold; each period
costs six serializer taps, a colour selection, eight converter steps, a
merge and a fifteen-bit collision test. On the host proxy the idle
Denise engine is 42.19 of 62.77 ns/CCK — two thirds of the machine's
per-clock cost with the R0362 guest, whose display window is open
(reset values) but whose serializers, histories and converters are all
empty (`research/RealTime_Fidelity_Recovery/attribution.md` §4). Under
§4.5.1/§17.7 that is a fidelity deficit. The Gate 0 record derives,
from the ratified engine itself, a predicate under which every output
of a period is a constant of COLOR00, CLXCON, the window registers and
the beam (F-DQ2), the write sites that can falsify it (F-DQ3, corrected
by this revision), and an equivalence that holds at every instant
(F-DQ4). This ADR decides how the model carries that predicate and
proves the equivalence. Its return is the idle case — text screens,
boot before the display opens, any program with no data flowing and no
sprite armed — and, stated plainly: **any program
that arms a sprite and never disarms it — a mouse pointer, i.e.
Kickstart from the moment Intuition runs — keeps the sprite half
ungated for good; the playfield half still gates whenever no bitplane
data flows.** The two halves are independent for exactly that reason.

## Decisions

### D1 — State: two derived flags, no cached constant

`am_chipset_t` gains, **declared after `den_hist`** (`test_timing_master_clock.c` and `test_denise_collisions.c` memcmp the
prefix up to `offsetof(am_chipset_t, den_hist)`, the placement rule
ADR-0039 D1 recorded):

- `uint8_t den_pf_quiet` — 1 iff `den_sr_left == 0 && den_out == 0 &&
  den_hist[0..5] == 0`. Two implications complete the predicate for
  state (*C-3*): `den_sr_left == 0` ⟹ `den_sr[i] == 0` (a load sets the
  counter to 16 and sixteen left shifts of a `uint16_t` leave 0), and
  `den_hist[0..5] == 0` ⟹ `den_out == 0` at every inter-tick instant
  (the history's bit 0 IS the last `den_out` bit), so the `den_out`
  term is redundant defence kept under §7.2 for the reader who does not
  carry the implication (*C-4*).
- `uint8_t den_spr_quiet` — 1 iff `spr_armed[0..7] == 0 &&
  spr_sr_left[0..7] == 0 && spr_out[0..7] == 0`. The third term is
  needed because the sixteenth shift latches the last bit pair into
  `spr_out` AND zeroes the counter in the same period, and `spr_out` is
  cleared only at the next even q — reachable through C-DS10 (a CTL
  write mid-word) and C-DS7 — so without it the gated model would
  carry a stale `spr_out` the ungated model clears one period later.
  `spr_sr_left[n] == 0` ⟹ `spr_sr_a[n] == spr_sr_b[n] == 0` (*C-3*),
  same argument.

**No cached collision constant** (*C-6*): the bits one in-window period
contributes when `code = 0` and `present = 0` are `PF1_PF2` iff
`((clxcon >> 6) & clxcon & 0x3F) == 0` — no CLXCON-enabled plane
(bits 6–11) has its MVBP bit (bits 0–5) set — else 0, and never a sprite
bit; three operations, no field, no invalidation, no reset line, no
golden field. §7.3 ranks Maintainability above Performance.

The two flags differ in kind:
- `den_pf_quiet` IS a pure function of current state — re-derived at
  every ungated clock (D2), it equals its predicate at every inter-tick
  instant; the ratified precedent is the derived per-CCK scalars of
  R0410–R0426 (`bpl_claimed`, `cop_claimed`, `blt_claimed`,
  `dma_slot_taken`) and it carries.
- `den_spr_quiet` is a deterministic function of the machine's
  TRAJECTORY, not of its current state: between quiescence reached
  mid-line and the next line boundary the predicate is true and the flag
  is 0. It is placed in the struct because it is machine state (two
  machines fed identical inputs from reset carry identical flags at
  every instant, so every cross-instance memcmp holds), not because it
  is recomputable anywhere — it must not be re-derived elsewhere.
Both are invisible to every register read.
**Invariant, per flag:** SAFETY, at every inter-tick instant, for both
— `flag = 1 ⟹ predicate` (the gate never skips work that would change
state); LIVENESS — `predicate ⟹ flag = 1` — at every inter-tick instant
for `den_pf_quiet`, and for `den_spr_quiet` at the inter-tick instant
following the END of the `hpos == 0` tick (D2),
late by at most one line. Reset: both 1 (every serializer, history, converter, arm flag and
`spr_out` is 0 at reset — ADR-0037 C-DN6, ADR-0038 D1 — and the
predicate holds).

### D2 — Invalidation and re-derivation

- **`den_load` itself**: its first line becomes
  `den_pf_quiet = 0`. `den_load` has exactly two callers by ADR-0037
  D6's rule — the BPL1DAT register case and `bpl_tick`'s plane-1
  landing (`check_denise_structure.sh` check 3 counts them) — and both
  must clear the flag; putting the clear inside the callee is what
  keeps the count at two and adds no third cross-engine call (the
  reviewer's O-10). The draft placed it in the register case alone and
  would have gated a DMA-fed display; the golden's plane-1 DMA scenario
  (D4) is the witness.
- **The SPRx register case** (POS/CTL/DATA/DATB, thirty-two offsets,
  one case; sprite DMA delivers through it — `spr_deliver` →
  `am_chipset_custom_write`, verified at Gate 2):
  `den_spr_quiet = 0`. Only DATA arms and only CTL disarms; the rule
  "any sprite register write clears the flag" is the one a reader can
  verify against the one case.
- **Re-derivation, split by half.** The
  PLAYFIELD flag, while 0, is re-derived at the END of every tick from
  its definition — eight operations: `den_sr_left == 0`, `den_out ==
  0`, and the OR of the six history words — so it equals its predicate
  at every inter-tick instant; the cost, on a busy display, is eight
  operations against a clock that already spends four periods on six
  serializer taps, a colour selection, eight converter steps, a merge
  and a fifteen-bit test — about one per cent — and it is the half that
  gates under Intuition, so exactness here is where it pays. The SPRITE
  flag, while 0, is re-derived at the END of the `hpos == 0` tick only
  (twenty-four compares per line: eight `spr_armed`, eight
  `spr_sr_left`, eight `spr_out`), placed at the end so the tick's own
  q = 0 has already cleared any `spr_out` the previous clock's
  sixteenth shift left (the B-2 order), and so the flag is exact at the
  inter-tick instant the golden samples; the price is at most one line
  of ungated sprite work after the last converter finishes. While a
  flag is 1 nothing but the two write sites can change its inputs, so
  no check is needed; while it is 0 the ungated path runs, always safe.
- **Not invalidated, with the reason (F-DQ2/F-DQ3):** BPLCON0 (BPU,
  HIRES, HOMOD, DBLPF), BPLCON1 (scroll), BPLCON2 (priority),
  DIWSTRT/DIWSTOP (read per period by both paths), COLORxx (the
  playfield skip path reads `den_color[0]` per period — C-DN1's timing
  exactly), CLXCON (read per period by `den_collide`'s closed form),
  CLXDAT reads (the OR re-applies at the next in-window period —
  C-CX3), BPLxDAT for x ≠ 1 (they load `bpl_dat`, consumed only by
  `den_load`).

### D3 — The gate, inside the loop and its helpers

> **Amended in place 2026-09-09 by ADR-0053 (R0445, ratified) —
> IMPLEMENTATION ONLY.** The sentence "Nothing moves above the loop" now
> reads: *nothing of the per-period TAIL moves above the loop.* Steps 1–3
> (serialisers, history, tap) and their `den_pf_quiet` guard are computed
> once per colour clock, above the loop, in `den_shift_cck`; the window
> test, the colour selection and its guard, `den_sprites`, `den_collide`,
> the three buffer writes and the hold stay per period, inside the loop,
> so every single-site check this decision names (6, 8, 10, 11, 12, 14)
> is unchanged and alternative (G) stays rejected. The illustrative
> "Per period q" sketch below is therefore STALE in two respects: its
> "step 1-2" block no longer runs per period, and `den_colour` now takes
> `(chipset, b, cpath, pf2_in_front, …)` (ADR-0053 D2). D1's predicate
> and D2's invalidation rules are untouched. See ADR-0053 D1.
>
> **Amended again in place 2026-09-09 by ADR-0054 (R0446, ratified) —
> FOR THE QUIET CASE ONLY.** When BOTH quiescence flags are set and no
> plane-1 landing falls inside a pending run, that run's clocks are
> emitted by `den_quiet_run` instead of one `den_tick` each: the window
> computed once (through `den_window`), one interval overlap to decide
> whether ANY period is inside, 4·cnt emits through `den_emit`, and at
> most one `den_collide`. That IS alternative (G)'s collapsed loop,
> ADOPTED here — but only where the two flags already say every period
> is the same period, and with each of (G)'s five objections ANSWERED
> rather than accepted: the second window spelling becomes `den_window`
> (check 6 unchanged), the fourth `den_spr` assignment becomes `den_emit`
> (check 8 unchanged), the second `den_hold` site becomes `den_emit`
> (check 11 unchanged), the third `clxdat` writer becomes none — the OR
> goes through `den_collide` (check 14 unchanged) — and the second
> producer of presence is licensed by the shared predicate (ADR-0038 D6
> annotated), with check 12 re-decided to two NAMED sites. The
> UNGATED path in this decision's own sketch is untouched: it still runs
> per period, inside the loop. See ADR-0054 D2/D3.

Nothing moves above the loop; `hstart`, `hstop`, `vertical_open` and
the four locals are computed as today, and the window test stays the
per-period one (no second spelling of node0071's rule, no third caller
of `bpl_vertical_open` — check 6). Per period q:

```c
/* step 1-2: serializers, history, tap */
if (!chipset->den_pf_quiet) {
    ... the existing shift / history / tap block, unchanged ...
} /* else: b stays 0 — every history is 0, so every tap reads 0 */

/* step 3-4: window and colour */
p = ...; in_window = ...;                      /* unchanged */
if (in_window) {
    rgb = chipset->den_pf_quiet ? chipset->den_color[0]
                                : den_colour(chipset, b, &code, &pf1, &pf2);
} else { code = 0; rgb = chipset->den_color[0]; }   /* unchanged */

/* step 5: sprites — the ONE call site (check 10), with a skip INSIDE */
merged = den_sprites(chipset, q, p, in_window, rgb, code, pf1, pf2, &present);
/* step 6: collisions — the ONE call site (check 12), closed form INSIDE */
den_collide(chipset, code, present, in_window);
/* steps 7-8: the three buffer writes under the one guard (check 8),
   den_hold from the playfield colour at its one site (check 11) — unchanged */
```

Inside `den_sprites`, first statement: `if (chipset->den_spr_quiet) {
*out_present = 0u; return rgb; }` — by D1's predicate no converter can
reload (none armed), shift (none loaded) or hold a stale `spr_out`, so
presence is 0 and the merge returns the playfield colour; the eight
`spr_out` stay 0, which is what the ungated loop would have written.

Inside `den_collide`, after the `in_window` test (the named constants, never a second
spelling of 6 and 0x3F):

```c
if (code == 0u && present == 0u) {
    hits = (((clxcon >> AM_CHIPSET_CLXCON_ENBP_SHIFT) & clxcon
             & AM_CHIPSET_CLXCON_MVBP_MASK) == 0u) ? AM_CHIPSET_CLXDAT_PF1_PF2 : 0u;
}
```

else the existing evaluation — one `hits`, the ONE
store `clxdat |= hits` at the end (check 14: still two writers in two
functions). This closed form is exact for every period with `code = 0`
and `present = 0`, gated or not; it is not a gate but a simplification
of the same function, and the golden covers it on every scenario.

Idle cost per period after the change: the window test, one colour
load, the `den_sprites` and `den_collide` entries, the three stores and
the hold — against six serializer taps, the colour selection, eight
converter steps, the merge and the fifteen-bit test. Every skipped step
is one whose output under the predicate is a constant the kept steps
write.

### D4 — The proof: equivalence at every instant, and the Denise-state golden

**The argument** is F-DQ2–F-DQ4 with D1's completed predicate: under
it every skipped step's output is a constant the kept steps produce,
the state the skipped steps would have written is state they would
have left unchanged (histories 0 → 0; converters 0 → 0; `spr_out` 0 →
0; `den_out` 0 → 0), and every reader lands between ticks. No
convention is added; C-CX3's granularity is the existing one.

**The instrument — the Denise-state golden**, an artifact
(`tests/machine/frozen/denise_state_<scenario>.golden`, text): per
colour clock — `cck`, `clxdat`, `den_hold`, `den_units`, `den_out`,
`den_sr_left`, the eight `spr_out`, the eight `spr_sr_left`; per line,
at the publication instant — `den_done_vpos`, `den_done_units`, and the
three published buffers over `den_done_units` entries. Driver: the new
suite's scenario functions on a freshly reset machine; length bound:
two PAL frames per scenario, the 100-frame idle sampled per line.
**Two-commit shape (*C-7*):** commit 1 — the generator and the goldens,
against the UNMODIFIED engine (its parent is the last pre-edit commit,
hash and sha256s recorded in the Gate 3 notes); commit 2 — the gate.
Scenarios: the R0427, R0428 and R0429 suites' drivers; node02CC
lores_playfield, node02CD hires_playfield (both LOF arms), node02D1
HAM_playfield, node02D3 sprite_move; and this release's own (*C-8*):
(i) 100 idle PAL frames; (ii) COLOR00 written mid-line while idle, by
the CPU and by the Copper; (iii) BPU raised mid-line after idle
stretches of 20 and 200 periods, then BPL1DAT written by the CPU;
(iii-b) **a plane-1 DMA landing waking an idle engine mid-line** (the
B-1 witness: BPLEN on, DDF open, BPU 1, pointer into data); (iv) a
sprite armed by SPRxDATA mid-line while the playfield is idle, run to
the end of its sixteen bits, then **disarmed by SPRxCTL** so sprite
quiescence is re-entered (the draft's (iv) never disarmed); (iv-b)
**SPRxCTL written while a converter is mid-word at an even lores start
position, run to the sixteenth shift** (the B-2 witness: `spr_out`
non-zero with both counters 0 for one period); (v) CLXCON changed and
CLXDAT read at every colour clock of one line while idle, window open;
(vi) the window closed and reopened mid-line; (vii) BPLEN off with BPU
≠ 0 after a display (C-DN5's run-dry, then quiescence at the next
line boundary); (viii) an NTSC long line and a 313-line PAL field.

### D5 — Gate 3 bounds and Gate 4 obligations

> **Amended in place 2026-09-09 by ADR-0054 (R0446, ratified).** Check 15
> is amended in two places, not one: `den_pf_quiet`'s clear moved with
> the load body into `den_load_words`, so the check's want-list AND its
> sed function whitelist name the callee. The REASON the clear sits in a
> callee grows stronger rather than weaker — that callee is now shared by
> the two wrapper call sites AND the deferral's replay. The two flags'
> own reset lines, their one-clear-site rule and `den_tick`'s
> setter-only discipline are unchanged, and the twenty-four per-clock
> goldens D4 produced are NOT regenerated: they are the oracle precisely
> because they came from the per-clock engine, and ADR-0054 D4's
> `am_chipset_denise_sync` is what lets the harness observe at the same
> instants. See ADR-0054 D3/D4.

**Files:** `include/aminds/am_chipset.h` (two fields after `den_hist`;
the engine's description), `src/machine/am_chipset.c` (`den_tick`'s
loop, `den_sprites`' first statement, `den_collide`'s closed form,
`den_load`'s first line, the SPRx write case, reset, the line-boundary
re-derivation, the "nobody later improves it" comment updated),
the `den_tick` banner's "a scan line is not an event in Denise"
sentence (*C-5*); **`src/hal/rpi4/main.c` and `src/hal/rpi4/mmu.h` ONLY
IF the measured figure changes at Gate 3 — it is not expected to
(`am_chipset_t` is 8,056 bytes with seven bytes of
tail padding; the reviewer measured `sizeof(am_machine_t)` unchanged at
1,319,000 with all three new flags, R0432's included), and erratum 3b's
registered trigger ("the next release that touches `src/hal/rpi4/`")
therefore does NOT fire — stated, not silent; the in-`verify` static
assertion is the safety net if the measurement surprises;** a new
`tests/machine/test_denise_quiescence.c` with its generator mode, the
goldens under `tests/machine/frozen/` (R0432's convention),
`CMakeLists.txt`, **`tests/check_denise_structure.sh` — a FIFTEENTH
check is ADDED (justified as R0428's (9) and R0429's (13) were, and
because the first Gate 2 pass found exactly the class the
script's header names — a placement whose violation is silent,
plausible and wrong): `den_pf_quiet` is cleared in exactly one function
(`den_load`), `den_spr_quiet` in exactly one (`am_chipset_custom_write`),
each is set in exactly two (`am_chipset_reset`, `den_tick`), and both
have their own reset lines; the fourteen existing checks pass
unchanged**, the release folder, the three Denise ADRs' annotations, and the live register
(`CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d — interim, as R0432's D5
states, *C-11*: the RTF milestone is approved but not yet in the
Roadmap document; a live-register row carries that fact with owner
Francesco / the Roadmap revision and trigger "the next Roadmap edit").
**No other file.** No frozen suite changes — verified by the sweep with
prose terms (`den_tick`, `den_pf_quiet`, `den_spr_quiet`, `four hires
periods`, `every colour clock`, `per period`, `continuous`, `no
early-out`) AND code patterns (*C-9*): `chipset->den_spr[`,
`chipset->den_hold`, `chipset->clxdat`, `bpl_vertical_open(chipset`,
`den_load(chipset)`, `offsetof(am_chipset_t`.

**Obligations:**
1. Goldens: commit 1 from the unmodified engine; reproduced byte for
   byte by commit 2; the generator deterministic (two generations
   identical).
2. The invariant of D1, per flag (*C-3, C-4*): `flag ⟹ predicate` for
   both at every inter-tick instant of every scenario; `predicate ⟹
   flag` for `den_pf_quiet` at every inter-tick instant, and for
   `den_spr_quiet` at the inter-tick instant after each `hpos == 0`
   tick — AND, the placement's own contract: after the last converter
   finishes mid-line (scenario iv-b), `den_spr_quiet` stays 0 for every
   remaining clock of that line and reads 1 after the next `hpos == 0`
   tick.
3. `check_denise_structure.sh`: fourteen unchanged and passing, plus
   the fifteenth (*C-7*); the R0427, R0428, R0429 and R0431 suites
   unchanged and green; full `verify` green; **after `am_machine_reset`
   both flags read 1 — asserted directly (*C-7b*: safety never sees a
   flag wrongly 0, and reset's twenty clocks contain no line boundary,
   so nothing else would).**
4. CLXDAT reads $0001 from reset and re-sets on the period after each
   read while the window is open (ADR-0039's standing fact and C-CX3);
   the "no early-out" row's intent — the bit set on EVERY in-window
   period — holds by the closed form.
5. Resume from DMA: scenario (iii-b) — the first pixel of the landing
   at the same period as the ungated golden.
6. Resume from the CPU: scenario (iii) — identical after both idle
   stretches (histories non-zero and zero).
7. Sprites: scenarios (iv) and (iv-b) identical, presence buffer
   included (C-DS4).
8. The host figure: `timed68k` Release before and after, same host and
   session — **measured, reported and recorded; no expectation is a
   pass criterion**: the in-loop shape keeps four
   iterations, four window tests, eight helper entries, twelve stores
   and four hold stores per gated clock, so a shortfall against the
   `NO_DENISE` variant's 42 ns/CCK is a FINDING for RTF-3 (the obvious
   follow-on being a per-clock window test — F-DQ4's two lores
   positions), not a Gate 4 failure. **The R0362 guest writes no custom
   register at all** (verified from the listing), so its
   figure is the fully-gated best case with the reset-value open
   window, the right instrument for this release and the wrong one to
   generalise from.
9. The target figure: owed to RTF-3's shared campaign (Francesco's).
10. **Mutations Gate 3 must catch:** the `den_load` clear removed
    (scenario iii-b: DMA data never displayed); the SPRx clear removed
    (iv: a sprite armed, never displayed); the `spr_out == 0` term
    dropped (iv-b: a stale `spr_out` in the golden's per-clock record);
    the `den_hist == 0` term dropped (iii, short stretch: BPU raised
    within 64 periods reads a zero where the ungated model reads a 1);
    the closed form's operands wrong (the MVBP mask dropped, or the ENBP
    shift replaced by MVBP's — scenario v's CLXCON sweep, *C-10*); `den_hold` not written on
    the skip path (a HAM line after an idle line — C-DN2); the
    sprite re-derivation placed at every clock instead of the line
    boundary (no golden fails — caught by obligation 2's placement
    contract: the flag must stay 0 until the boundary, *C-4*); the
    sprite re-derivation placed at the TOP of the `hpos == 0` tick
    (obligation 2's liveness instant fails when the sixteenth shift
    landed on the previous clock, *C-3*); reset leaving a flag 0
    (caught by obligation 3's direct post-reset assertion, *C-7b* —
    neither invariant sees it); the
    `den_sprites` skip returning `merged` from a stale `sprite_rgb`
    instead of `rgb` (a sprite colour over an idle line).

## Alternatives considered and rejected

- **(A) Gate on BPU = 0 (the register) instead of on the serializers'
  and histories' state.** Rejected: with BPU = 0 the serializers and
  histories still shift and are read the moment BPU is raised
  (scenario iii); a register-keyed gate would freeze them and change
  the first pixels after the raise. (The dossier's own A1 sketch —
  "BPU = 0 and no sprite armed, publish by fill" — walks into exactly
  this; the ADR improves on its input.)
- **(B) Gate on "window closed" as well, to skip the buffer writes.**
  Rejected: the buffers are written outside the window too (border,
  code 0) and the publication contract needs every entry (ADR-0037 D5).
- **(C) Fill the whole line's buffers at `hpos == 0` when idle.**
  Rejected: a COLOR00 write mid-line takes effect from the next period
  (C-DN1); a prefilled line would carry the old colour past the write.
- **(D) OR the collision constant once per line.** Rejected: a CLXDAT
  read between two in-window periods would leave bit 0 clear until the
  next line, where the ungated model re-sets it on the next period.
- **(E) One flag for both halves.** Rejected: a pointer over a blank
  screen is the common case; the split lets the playfield half gate
  under Intuition (Context).
- **(F) Do nothing until the target session.** Rejected by Francesco's
  decision of 2026-09-04.
- **(G) A single gated clock ABOVE the loop (the Gate 1 draft).**
  Rejected (*B-3*): it needs its own window arithmetic (a second
  spelling of node0071's rule, a third `bpl_vertical_open` caller —
  check 6), a fourth `den_spr` assignment (check 8), a second
  `den_hold` site (check 11) and a third `clxdat` writer (check 14),
  and it makes `den_tick` a second producer of presence and collision
  bits against ADR-0038 D6 and ADR-0039 D3. The in-loop shape keeps
  every single-site guard and every producer, and gates the two halves
  independently.

  > **Amended in place 2026-09-09 by ADR-0054 (R0446, ratified) —
  > ADOPTED FOR THE QUIET CASE, with every objection above answered one
  > by one.** What made (G) unaffordable at R0433 was not the collapsed
  > loop but its five structural prices; ADR-0054 D3 pays none of them
  > (`den_window`, `den_emit`, the OR through `den_collide`, the licensed
  > second producer, check 12 re-decided to two named sites). What made
  > it *worth* paying for was not available at R0433 either: the run's
  > EXTENT, which only the deferral knows. R0439 tried the same saving
  > per CLOCK and lost 5 % on the A72 because its predicate taxed the
  > in-window periods; one predicate per RUN taxes nothing. The rejection
  > above stands for the PER-CLOCK ungated path, which is unchanged.
- **(H) A cached collision constant `den_hits_idle`.** Rejected (*C-6*):
  three operations compute it; a field would need an invalidation
  site, a reset line, a golden field and a mutation for nothing.
- **(I) Re-derive BOTH flags at every ungated clock.** Rejected in
  its sprite half, adopted in its playfield half:
  the playfield's eight operations per clock are about one per cent of
  an ungated clock and buy exactness and purity for the half that
  gates under Intuition; the sprites' twenty-four compares buy one line
  of gating for a half that, under a live pointer, never gates — so
  they sit on the line boundary, and what is given up there is stated:
  liveness late by one line, never safety.

- **(J) — R0439's out-of-window fast path (ADR-0047 D2): D3's guard
  extended to steps 4, 5 and 5c on colour clocks with no period inside
  the window and both flags set — proposed 2026-09-06, implemented,
  measured, WITHDRAWN.** Equivalent by construction (twenty-nine goldens,
  every mutation caught), and a regression when measured on the Pi 4 with
  the per-class PMU instrument: `den:vclosed` 70.1 → 65.1 and
  `den:border` 73.6 → 67.1 cycles/CCK, but `den:window` 194.0 → 218.2 and
  every engine's run ~5% slower (`cal` 49.6e9 → 52.1e9 cycles). The work
  the fast path skips per period — one compare, two immediately-returning
  calls, one load — is a small part of the out-of-window cost, most of
  which is the KEPT per-period work (three stores, the bound test, the
  hold, the loop); the added per-tick predicate and per-period branch,
  under `-O3 -flto -mcpu=cortex-a72`, cost the in-window periods more than
  the skip saved elsewhere. A shape that actually removes the kept work
  is the collapsed loop of alternative (G) — the structural trade
  (checks (8) and (11), C-DS9's guard) ADR-0047 A8 records — and belongs
  to Q-DN-COST's design, not to a gate. Record: R0439's release folder.

## Consequences

- An idle Denise costs, per period, the window test, one load, two
  helper entries, three stores and the hold; a live display costs what
  it did plus eight operations per clock (the playfield flag) and
  twenty-four compares per line (the sprite flag).
- The Display Representation, CLXDAT, the HAM hold and every resume
  path are byte-identical to the pre-change model on every scenario the
  golden covers; the golden becomes a frozen instrument the Platform
  Output work inherits.
- Two fields, absorbed by the struct's tail padding; the HAL figure is
  expected unchanged and is not edited unless Gate 3's measurement
  says otherwise.
- ADR-0037 D3/D5/D6, ADR-0038 D3/D5, ADR-0039 D3/D4 annotated in place;
  no convention changes; the "no early-out" row is disposed (the write
  survives; the loop that computed a constant does not); the C-DN8
  trigger row stays with its owner.
- The gate never engages its sprite half under a live mouse pointer;
  its playfield half does whenever no bitplane data flows.
- The ungated-engine pattern loses its largest instance; serial
  remains.
- Live-register rows at the freeze: the RTF-milestone naming row
  (the RTF milestone is not yet in the Roadmap document); "R0433 — target figure owed" on the RTF-3
  campaign row; **and ADR-0039's "No early-out on the continuous
  collision path (… ~908 evaluations per line accepted under §7.3)" row
  annotated in place: the write survives on every
  in-window period; the six-plane loop that computed a constant is
  replaced by a closed form exact for those operands, gated or
  ungated.**

## Future implications

- A sprite-only refinement is already the design (two halves); a
  further per-channel refinement (eight flags) if a measured workload
  shows the pointer case matters.
- Next-event scheduling (E1) would consume these flags as "Denise has
  no next event", exactly as R0432's mask.
- The Platform Output work's per-line consumer meets the idle line as a
  uniform line and may exploit it on its own side (C-DN8's remedy,
  "banding/scheduling on the presentation side").
