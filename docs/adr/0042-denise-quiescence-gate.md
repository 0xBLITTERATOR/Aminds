# ADR-0042 — The Denise quiescence gate: skipping the pipeline's work, inside its own loop, when its outputs are constants

- **Status:** **Proposed** (Gate 1 draft, 2026-09-04; **revised the same
  day after Gate 2 attempt 1** — blind Opus, acting as the Denise
  owner's review,
  `releases/R0433_Denise_Quiescence_Gate/docs/gate2_review_attempt1.md`,
  FAIL with bounded remediation: B-1 the BPL1DAT invalidation was at the
  wrong site — `den_load` has TWO callers, the register case and the
  fetch engine's plane-1 landing in `bpl_tick` (ADR-0037 D6's two-site
  rule), so the draft's gate would have blanked every DMA-fed display;
  B-2 the sprite predicate missed `spr_out`, which the sixteenth shift
  leaves non-zero after the counter reaches 0; B-3 the top-of-tick gate
  tripped four structural guards (`check_denise_structure.sh` checks 6,
  8, 11, 14) and made `den_tick` a second producer of presence and
  collision bits — the gate now lives INSIDE the per-period loop and
  its helpers, which the reviewer recommended and which also covers the
  data-flowing-with-BPU-0 case; C-1–C-12 applied; the `den_hits_idle`
  cache dropped for a three-operation closed form; marked "*attempt 1:
  Bn/Cn*"). Second blind attempt pending. **Model, read from the settings
  files:** project `.claude/settings.json` — `permissions` only; user
  file — `"model": "opus"` (Gates 0/1 on Opus: rule-13 deviation,
  recorded under rule 14; Gate 0 escalates Gates 2 and 3 to Opus).
  Release document:
  `releases/R0433_Denise_Quiescence_Gate/R0433_Denise_Quiescence_Gate.md`.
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
  D3's own constants under F-DQ2's predicate), D5 (the publication
  contract, restated as satisfied unchanged), **D6** (*attempt 1: B-1* —
  `den_load`'s two-site rule gains one line inside `den_load` itself,
  so both callers clear the playfield flag; no third call site);
  **ADR-0038** D3 (the sprite phase gains a skip path inside
  `den_sprites`), D5 (presence unchanged); **ADR-0039** D3 (the
  per-period collision evaluation gains, inside `den_collide`, the
  closed form of the `code = 0, present = 0` case — the SAME result the
  full evaluation gives, computed in three operations) and **D4's
  live-register row "No early-out on the continuous collision path"**
  (*attempt 1: C-5* — disposed: the bit is still set on every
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
sprite armed — and, stated plainly (*attempt 1: C-10*): **any program
that arms a sprite and never disarms it — a mouse pointer, i.e.
Kickstart from the moment Intuition runs — keeps the sprite half
ungated for good; the playfield half still gates whenever no bitplane
data flows.** The two halves are independent for exactly that reason.

## Decisions

### D1 — State: two derived flags, no cached constant

`am_chipset_t` gains, **declared after `den_hist`** (*attempt 1: C-2*:
`test_timing_master_clock.c` and `test_denise_collisions.c` memcmp the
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
  *attempt 1's B-2*: the sixteenth shift latches the last bit pair into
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

Both flags are caches of pure functions of other machine state — the
ratified precedent is the derived per-CCK scalars of R0410–R0426
(`bpl_claimed`, `cop_claimed`, `blt_claimed`, `dma_slot_taken`), placed
inside the struct so two machines in the same state carry the same
value under the determinism memcmp, recomputable at any time,
invisible to every register read (*C-12*: that precedent carries the
argument; ADR-0041's identical shape is consistency, not authority).
**Invariant, stated in two directions:** at every inter-tick instant,
`flag = 1 ⟹ predicate` (safety — the gate never skips work that would
change state); and at every line boundary, `predicate ⟹ flag = 1`
(liveness — quiescence reached during a line is recognised at its end,
D2). Reset: both 1 (every serializer, history, converter, arm flag and
`spr_out` is 0 at reset — ADR-0037 C-DN6, ADR-0038 D1 — and the
predicate holds).

### D2 — Invalidation and re-derivation

- **`den_load` itself** (*attempt 1: B-1*): its first line becomes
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
  `am_chipset_custom_write`, verified at Gate 2 attempt 1, O-5):
  `den_spr_quiet = 0`. Only DATA arms and only CTL disarms; the rule
  "any sprite register write clears the flag" is the one a reader can
  verify against the one case.
- **Re-derivation — at the line boundary, not every clock.** At
  `hpos == 0` (the publication instant `den_tick` already handles),
  each flag that is 0 is re-derived from its definition (seven
  compares for the playfield, twenty-four for the sprites). While a
  flag is 1 nothing but the two write sites can change its inputs, so
  no per-clock check is needed; while it is 0 the ungated path runs,
  which is always safe. The price of once-per-line is at most one line
  of ungated clocks after quiescence is actually reached (the last
  line of a picture, then the border) — bounded, and it keeps the
  busy-machine overhead of this release at ~31 compares per LINE
  rather than per clock. (Attempt 1's draft said "at the end of every
  ungated clock"; this is the deliberate weakening, with the two-way
  invariant of D1 as its statement.)
- **Not invalidated, with the reason (F-DQ2/F-DQ3):** BPLCON0 (BPU,
  HIRES, HOMOD, DBLPF), BPLCON1 (scroll), BPLCON2 (priority),
  DIWSTRT/DIWSTOP (read per period by both paths), COLORxx (the
  playfield skip path reads `den_color[0]` per period — C-DN1's timing
  exactly), CLXCON (read per period by `den_collide`'s closed form),
  CLXDAT reads (the OR re-applies at the next in-window period —
  C-CX3), BPLxDAT for x ≠ 1 (they load `bpl_dat`, consumed only by
  `den_load`).

### D3 — The gate, inside the loop and its helpers (*attempt 1: B-3*)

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

Inside `den_collide`, after the `in_window` test: `if (code == 0u &&
present == 0u) { hits = (((clxcon >> 6) & clxcon & 0x3F) == 0) ?
PF1_PF2 : 0; }` else the existing evaluation — one `hits`, the ONE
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
(`tests/machine/golden/denise_state_<scenario>.golden`, text): per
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

**Files:** `include/aminds/am_chipset.h` (two fields after `den_hist`;
the engine's description), `src/machine/am_chipset.c` (`den_tick`'s
loop, `den_sprites`' first statement, `den_collide`'s closed form,
`den_load`'s first line, the SPRx write case, reset, the line-boundary
re-derivation, the "nobody later improves it" comment updated),
`src/hal/rpi4/main.c` (both sites) and `mmu.h` (the `sizeof` figure,
measured), a new `tests/machine/test_denise_quiescence.c` with its
generator mode, the goldens, `CMakeLists.txt`, `tests/check_denise_structure.sh`
**only if a check needs a new reason — none is expected to; the script
is RUN and its fourteen checks must pass unchanged**, the release
folder, the three Denise ADRs' annotations, and the live register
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
2. The two-way invariant of D1: `flag ⟹ predicate` at every colour
   clock of every scenario; `predicate ⟹ flag` at every line boundary.
3. `check_denise_structure.sh`: fourteen of fourteen unchanged and
   passing; the R0427, R0428, R0429 and R0431 suites unchanged and
   green; full `verify` green.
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
   session; expected saving most of 42 ns/CCK; **the R0362 guest's own
   listing writes no sprite register — asserted from the listing's
   register writes, not inferred from SPREN** (*C-10*).
9. The target figure: owed to RTF-3's shared campaign (Francesco's).
10. **Mutations Gate 3 must catch:** the `den_load` clear removed
    (scenario iii-b: DMA data never displayed); the SPRx clear removed
    (iv: a sprite armed, never displayed); the `spr_out == 0` term
    dropped (iv-b: a stale `spr_out` in the golden's per-clock record);
    the `den_hist == 0` term dropped (iii, short stretch: BPU raised
    within 64 periods reads a zero where the ungated model reads a 1);
    the closed form's mask wrong (`& 0x3F` dropped, or the shift 5
    instead of 6 — scenario v's CLXCON sweep); `den_hold` not written on
    the skip path (a HAM line after an idle line — C-DN2); the
    re-derivation placed at every clock instead of the line boundary
    (no golden fails — caught by the cost-bound assertion of the
    structural suite, which counts the compares per line); reset
    leaving a flag 0 (no saving — the invariant, not a golden); the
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
- **(G) A single gated clock ABOVE the loop (attempt 1's draft).**
  Rejected (*B-3*): it needs its own window arithmetic (a second
  spelling of node0071's rule, a third `bpl_vertical_open` caller —
  check 6), a fourth `den_spr` assignment (check 8), a second
  `den_hold` site (check 11) and a third `clxdat` writer (check 14),
  and it makes `den_tick` a second producer of presence and collision
  bits against ADR-0038 D6 and ADR-0039 D3. The in-loop shape keeps
  every single-site guard and every producer, and gates the two halves
  independently.
- **(H) A cached collision constant `den_hits_idle`.** Rejected (*C-6*):
  three operations compute it; a field would need an invalidation
  site, a reset line, a golden field and a mutation for nothing.
- **(I) Re-derive the flags at every ungated clock.** Rejected: ~31
  compares per clock on every busy machine to gain at most one line of
  gating; the line-boundary re-derivation is exact (D1's two-way
  invariant) and bounded.

## Consequences

- An idle Denise costs, per period, the window test, one load, two
  helper entries, three stores and the hold; a live display costs what
  it did plus ~31 compares per line.
- The Display Representation, CLXDAT, the HAM hold and every resume
  path are byte-identical to the pre-change model on every scenario the
  golden covers; the golden becomes a frozen instrument the Platform
  Output work inherits.
- Two fields; the HAL assertion moves.
- ADR-0037 D3/D5/D6, ADR-0038 D3/D5, ADR-0039 D3/D4 annotated in place;
  no convention changes; the "no early-out" row is disposed (the write
  survives; the loop that computed a constant does not); the C-DN8
  trigger row stays with its owner.
- The gate never engages its sprite half under a live mouse pointer;
  its playfield half does whenever no bitplane data flows.
- The ungated-engine pattern loses its largest instance; serial
  remains.
- Live-register rows at the freeze: the RTF-milestone naming row
  (*C-11*); "R0433 — target figure owed" on the RTF-3 campaign row.

## Future implications

- A sprite-only refinement is already the design (two halves); a
  further per-channel refinement (eight flags) if a measured workload
  shows the pointer case matters.
- Next-event scheduling (E1) would consume these flags as "Denise has
  no next event", exactly as R0432's mask.
- The Platform Output work's per-line consumer meets the idle line as a
  uniform line and may exploit it on its own side (C-DN8's remedy,
  "banding/scheduling on the presentation side").
