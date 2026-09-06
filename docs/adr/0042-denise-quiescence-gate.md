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
- **Amended by R0439 (ADR-0047 D2, ratified 2026-09-06) — D3' below,
  drafted 2026-09-06, PENDING R0439's Gate 2 (blind Opus, the Denise
  owner's review) and its Gate 3; the D3 sentence "nothing moves above
  the loop" and D2's DIWSTRT/DIWSTOP row are amended in place and dated.
  Gate 0 record: `releases/R0439_Denise_Out_Of_Window_Fast_Path/docs/
  research_gate0.md` — F-OW1–F-OW9, E-1.** Until R0439 freezes, the
  ratified text is D1–D5 as they stand; D3' is a proposal inside them.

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
  DIWSTRT/DIWSTOP (read per period by both paths — *amended by R0439,
  D3': read once per colour clock into `hstart`/`hstop` by both paths,
  as they always were, and now also GATING the out-of-window fast path
  through the same two locals; no invalidation is needed because the
  predicate is evaluated at exactly the resolution the window compare
  already has*), COLORxx (the
  playfield skip path reads `den_color[0]` per period — C-DN1's timing
  exactly), CLXCON (read per period by `den_collide`'s closed form),
  CLXDAT reads (the OR re-applies at the next in-window period —
  C-CX3), BPLxDAT for x ≠ 1 (they load `bpl_dat`, consumed only by
  `den_load`).

### D3 — The gate, inside the loop and its helpers

Nothing moves above the loop; `hstart`, `hstop`, `vertical_open` and
the four locals are computed as today, and the window test stays the
per-period one (no second spelling of node0071's rule, no third caller
of `bpl_vertical_open` — check 6). *Amended by R0439 (D3'): ONE thing
is now computed above the loop — the out-of-window fast predicate,
from those same three locals and the two quiescence flags, nothing
else; the per-period window test stays exactly where it is, in the
loop's full branch, and the window compare keeps ONE spelling by moving
into a two-caller helper (D3').* Per period q:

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

### D3' — R0439 (ADR-0047 D2): the out-of-window fast path — D3's guard extended to steps 4, 5 and 5c

*Drafted 2026-09-06; pending R0439's Gate 2 and Gate 3. The decision's
substance is ADR-0047 D2 (ratified); this section is its transcription
into this ADR, with the Gate 0 grounds of R0439 (F-OW1–F-OW9).*

**What is measured (the reason, in one line).** On the busy guest
Denise costs 70 net cycles per colour clock with the vertical window
closed and 74 in the horizontal border — 9.0% of the run on colour
clocks where steps 4, 5 and 5c produce constants — against 194 inside
the window (`research/Platform_Output_Cost/pmu_profile.md`, session 2).

**The predicate**, evaluated once per tick, after `hstart`, `hstop`
and `vertical_open` are computed and before the loop:

```c
/* R0439 (ADR-0042 D3', ADR-0047 D2): no hires period of this colour
 * clock is inside the display window, and both quiescence flags hold. */
fast = chipset->den_pf_quiet != 0u && chipset->den_spr_quiet != 0u
       && !den_in_window(vertical_open, (uint16_t)(2u * timing->hpos), hstart, hstop)
       && !den_in_window(vertical_open, (uint16_t)(2u * timing->hpos + 1u), hstart, hstop);
```

`den_in_window(vertical_open, p, hstart, hstop)` is a new plain
`static` helper (as every local helper in the file is) carrying THE
window compare — `vertical_open && p >= hstart && p < hstop` — spelled
ONCE **in the model code** (the research-only per-class PMU classifier
`am_ep_den_class`, under `#ifdef AM_ENGINE_PROFILE`, carries its own
copy of the horizontal compare — the same recorded test-layer exclusion
structural check (6) already applies, and check (16) counts over the
same `model_code`). It is called from exactly **two statements** inside
`den_tick` — the predicate (two call expressions, one per lores
position) and step 4's per-period test (which becomes a call, same
operands, same result) — i.e. **three call expressions**, and from
nowhere else. This is how D3's "no second spelling" rule survives a
second reader of the same rule: the rule moves, it is not copied
(ADR-0037 D8's discipline; structural check (16) pins it — D5
addendum). **D8's own clause for this case is answered, not skipped:**
"if a horizontal twin is written it lives beside it, and every existing
suite stays byte-identical" (ADR-0037 D8, Gate 3 bounds). The helper is
placed beside `den_tick`, not beside `bpl_vertical_open`, because it is
Denise's COMPOSITE test (vertical and horizontal), not the fetch
engine's; it takes `vertical_open` as an argument precisely so it adds
no `bpl_vertical_open` caller (check (6) stays at two; the V8 = /V7
complement keeps its one spelling); and `bpl_tick` does not share it —
every existing suite stays byte-identical, which is the clause's
substance. **ADR-0047 D2's "no new call, no second spelling"** is read
as its own objection 1 spells it out — no new `bpl_vertical_open`
caller ("check (6) safe") — and that is what holds; the helper's three
call expressions are new calls to a new function, which D2 did not
forbid and check (16) now governs.

**The shape — D3's own, extended.** The loop keeps its four
iterations, the single guarded three-store block and the single
`den_hold = rgb;` site. Per period q:

```c
/* steps 1-3: unchanged - D3's den_pf_quiet guard */
if (fast) {
    /* R0439: steps 4, 5 and 5c produce constants here - F-OW1..F-OW3 */
    in_window = 0;
    code = 0u;
    rgb = chipset->den_color[0];
    merged = rgb;
    present = 0u;
} else {
    /* steps 4, 5b, 5c exactly as today: */
    p = ...; in_window = den_in_window(vertical_open, p, hstart, hstop);
    if (in_window) { rgb = den_pf_quiet ? den_color[0] : den_colour(...); }
    else           { code = 0u; rgb = den_color[0]; }
    merged = den_sprites(chipset, q, p, in_window, rgb, code, pf1, pf2, &present);
    den_collide(chipset, code, present, in_window);
}
/* step 6 and den_hold: unchanged - the ONE guarded store block (check 8),
   den_hold = rgb at its ONE site (check 11) */
```

`den_sprites` and `den_collide` keep their single call sites, in the
same textual order, inside the full branch (checks (10), (12)). Nothing
in the `hpos == 0` publication block changes. The two end-of-tick
re-derivations are untouched and are provable no-ops under the
predicate (both flags are 1 and `den_tick` only ever sets them —
D2, check (15)).

**Why each skipped step's output is the constant written (the proof,
in D4's form; the grounds are R0439's F-OW1–F-OW5):**

- *Step 4.* `in_window` is 0 for every period by the predicate's
  window half; the full path's else branch gives `code = 0, rgb =
  den_color[0]` — F-DN4/F-OW1 (node0067, node004C, node0095/0096).
  `den_colour` is not reached, so HAM, EHB, dual-playfield priority and
  transparency cannot participate; `pf1`, `pf2` stay 0.
- *Step 5b.* Under `den_spr_quiet` `den_sprites` returns as its first
  statement with `present = 0` and `rgb` unchanged (D3 above), reading
  no sprite state. **The sprite half of the predicate is load-bearing on
  its own** (F-OW2): without it the converters would shift and the
  presence byte would be recorded "window or not" (C-DS4) — sprites are
  not *displayed* outside the window (F-DS7: node006F, node00B4,
  node01CD), but their state and presence move there.
- *Step 5c.* `den_collide` returns before its closed form because it is
  confined to in-window periods — C-CX1 (ADR-0039 D3) — and every period
  is out-of-window. **NOT because `code` and `present` are 0**: D1's C-6
  records that the closed form sets CLXDAT `PF1_PF2` on every in-window
  period of the default machine. **The window half of the predicate is
  load-bearing on its own** (F-OW3), and may not be relaxed while the
  quiescence half is kept.
- *Step 6 and the hold.* Written by the same code as today:
  `(COLOR00, 0, 0)` and `den_hold = COLOR00` — which is what the full
  path holds in the border (node008F's hold across the border, C-DN2 as
  refined by C-DS9).
- *One COLOR00 for the four periods — read per period, inside the loop,
  as today (C-DN1's timing, kept structurally; nothing is hoisted).*
  What follows is why per-COLOUR-CLOCK granularity is exact and per-LINE
  is not, i.e. why A3 fails and D2 holds. `den_color[]` has exactly two
  writers — `am_chipset_reset` and `am_chipset_custom_write`, the one
  path a CPU write and a Copper MOVE (`cop_execute` →
  `am_chipset_custom_write_offset`) both take — and ADR-0015 D4's
  per-CCK order runs every in-tick writer before `den_tick` and the
  CPU's granted access after it (F-OW4). No writer lands between two
  periods of one tick; the granularity is per colour clock, exactly
  C-DN1's per-period timing at the resolution a colour clock has. A
  per-*line* sweep would not be equivalent (ADR-0047 A3, with E-1's
  correction) and is not what this decides.
- *`den_pf_quiet` in the predicate is conservative, not necessary*
  (F-OW9): steps 4-5c's constants do not depend on it — steps 1-3 are
  D3's guard's business and keep running when it is 0. It is kept
  because ADR-0047 D2 ratified it so; widening the predicate to
  `den_spr_quiet && out-of-window` is a recorded follow-on (owner: the
  RTF track; trigger: R0439's Gate 4 border figure short of the class),
  equivalence-preserving by the same proof, and NOT a mutation any
  golden can catch — Gate 3 must not list it as one.

**Bound and expectation.** ≤ 9.0% of the busy run (the two classes'
whole cost); projection ~5.5% (the loop kept: four iterations of
constant assignments, three stores, the hold, the bound test — 25-30
cycles per colour clock against 70-74). Not a pass criterion (D5's
obligation 8, unchanged in spirit): the target figure is measured with
the per-class PMU image and recorded.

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

**R0439 addendum to D5 (D3' — pending Gate 2/3):**

*Files:* `src/machine/am_chipset.c` only for the engine — the
`den_in_window` helper (new, plain `static`, beside `den_tick`), step
4's per-period test becoming a call, the predicate above the loop, the
`fast` branch in the loop, the D3 **playfield-skip banner inside the
loop** amended to name D3' (the function banner — "a scan line is not
an event in Denise" — is not touched); **no new
field** in `am_chipset_t` (the predicate is a local) — `sizeof
(am_machine_t)` unchanged, the `src/hal/rpi4` figure not touched,
stated not assumed; `tests/machine/test_denise_quiescence.c` (new
scenarios below, generator mode unchanged); `tests/machine/frozen/`
(the new scenarios' goldens, commit 1 from the unmodified engine);
`tests/check_denise_structure.sh` — **a SIXTEENTH check**: `p >=
hstart && p < hstop` (the window compare) is spelled exactly once in
the **model code**, inside `den_in_window` (the research-only
`am_ep_den_class` carries its own `p0`/`p1` copy under `#ifdef
AM_ENGINE_PROFILE` — check (6)'s recorded exclusion, which check (16)
reuses); `[^a-zA-Z_]den_in_window(` occurs exactly **four** times in the model
code — the definition, the two call expressions of the predicate's
single statement, and step 4's per-period call — every occurrence but
the definition attributed to `den_tick`; `fast =` is assigned exactly
once in `den_tick`, textually above the loop, and its statement names
`den_pf_quiet`, `den_spr_quiet` and `den_in_window` and no register;
counts are occurrence counts over check (6)'s `model_code` (the spec
§3 carries the idioms); the fifteen existing checks pass
unchanged (check (6)'s research-block exclusion included); this ADR,
ADR-0047's header (cleaned at Gate 5), the release folder, the live
register. **No other file.**

*Scenarios added to D4's list (goldens from the unmodified engine):*
(ix) a **MODE_REGISTER reconstruction of the busy guest's display**,
built on the suite's own `setup_dmawake` stage (which already writes the
guest's DIWSTRT/DIWSTOP/DDF/BPU-1 registers; (ix) differs in BPL1MOD —
the guest's 0 against the stage's −40 — DMA on from the start, the
Copper list, and a full-frame length) — the guest's own DIWSTRT `$2C81`,
DIWSTOP `$2CC1` (HSTART 129 and HSTOP
449, both ODD: one SPLIT colour clock at each edge of every open line —
hpos 64, p0 = 128 out / p1 = 129 in; hpos 224, p0 = 448 in / p1 = 449
out — the edge witness), DDFSTRT `$38`, DDFSTOP `$D0`, BPLCON0 `$1200`,
BPL1MOD 0, its Copper list, DMACON DMAEN|BPLEN|COPEN, no audio (it
changes nothing in the Denise record) — **not** the guest binary, which
the suite has no driver for (its MODE_PROGRAM records once per line);
the binary's own bit-identity is the frozen busy golden; run one PAL
frame after the display opens; (x) the same display at a second window
with **both horizontal edges on colour-clock boundaries** — DIWSTRT
`$3C70` (VSTART 60, HSTART 112, even), DIWSTOP `$1CB0` (VSTOP 284, HSTOP
`$B0` + 256 = 432, even, ON the 454-position line) — so no colour clock
is split by either edge: the control that the predicate fires on exactly
the right clock and not one early or late, and the second DIWSTRT
setting ADR-0047 D2's per-line comparison requires (the split-clock
cases at both edges are (ix)'s); (xi) a Copper
MOVE to COLOR00 landing at a colour clock in the horizontal border and
one in a vertically-closed line — the granularity witness (F-OW4): the
MOVE executes inside `cop_tick`, which precedes `den_tick` within the
colour clock, so the new COLOR00 is read by **the first of that clock's
four periods** in both builds (the spec derives the landing clock); (xii) a
sprite live in the border with the playfield quiet — armed, matched
at an HSTART outside the window, run through its sixteen bits: the fast
path must NOT fire (`den_spr_quiet` = 0), the presence bits appear in
`den_spr` in the border in both builds (C-DS4), no colour changes
(F-DS7); (xiii) **the split-clock witness** — an idle Denise (no
bitplane, no sprite: both quiescence flags 1 for the whole line —
`setup_idle`'s stage) at the guest's window, DIWSTRT `$2C81` / DIWSTOP
`$2CC1`, **CLXCON left at its reset value 0** (`am_chipset_reset`,
C-CX4 — the operand the expectation rests on: the closed form writes
`PF1_PF2` on every in-window period iff `((CLXCON >> 6) & CLXCON & $3F)
== 0`), with CLXDAT **read at every colour clock** — borrowing ONLY
`script_clxidle`'s per-clock `chip_clx` read, not its CLXCON walk — so
the read-clears rule makes the collision write observable per clock,
one line inside the vertical window: in the
unmutated build the per-clock `clxdat` record reads `$0001` on hpos 64
through 224 and `$0000` outside — hpos 64 (p0 = 128 out, p1 = 129 in)
and hpos 224 (p0 = 448 in, p1 = 449 out) are the two clocks the window
edge splits, and on this line the predicate's flags hold, which in a
DMA-fed display they do not (below). Gate 2 attempt 2 measured both
facts with probes against the built model. D4's per-line publication record already carries the Display
Representation of every line; over scenarios (ix) and (x) it IS the
dossier's "per-line memcmp of the Display Representation between gated
and ungated builds over one PAL frame at two DIWSTRT settings".
*Artifact weight, stated so Gate 3 is not surprised:* the per-line
records are run-length encoded and compress to nothing on a LIVE line
(908 distinct entries × three arrays), and one PAL frame per scenario is
~71,000 per-clock records plus 313 line records — (ix) and (x) together
plausibly add several MB to `tests/machine/frozen/` (24 MB today);
within D4's length bound (two PAL frames per scenario), new in kind.

*Obligations added:* (11) the **five** new goldens reproduced byte for
byte (twenty-nine in all; the suite header corrected accordingly), and
D4's twenty-four unchanged; (12) obligation 2's invariants
re-run on (ix)–(xiii) unchanged; (13) the sixteenth check; (14) the
host figure before/after on the busy guest (`busy68k`, `timed68k`
Release), recorded, not a criterion; (15) the target figure: the
per-class PMU image (`build-rpi4-pmu`), `den:vclosed` and `den:border`
before/after, plus the `none` busy ratio — Francesco's session, ONE
boot, and ADR-0047 D5's re-measure step.

*Mutations Gate 3 must catch:* the sprite half dropped from the
predicate (xii: presence bits lost in the border); the window half
dropped — **(xiii)**, every in-window clock: the mutated predicate fires
with both flags 1, `den_collide`'s closed form never runs and the
per-clock `clxdat` reads `$0000` where the golden reads `$0001`
(ADR-0042 D1's C-6). **Colour, code and presence do NOT diverge** under
any window-half mutation — with both flags set the in-window full path
already writes `COLOR00`, `code = 0`, `present = 0`; **CLXDAT is the
only observable the window half protects** (F-OW3); the `2·hpos+1`
position dropped — **(xiii)**, hpos 64 (p0 = 128 out, p1 = 129 in):
`clxdat` `$0000` against the golden's `$0001`; the `2·hpos` position
dropped — **(xiii)**, hpos 224 (p0 = 448 in, p1 = 449 out), the mirror
case. **In (ix) neither position mutation has a witness**, and the
reason is recorded — **corrected at Gate 3 (F-1/F-2), measured on (ix)
as specified**: in (ix) CLXDAT is never read, so it saturates at `$0001`
and a missing set is invisible — CLXDAT being the only observable a
position mutation changes; and (ix)'s flags do not help either way,
because with BPL1MOD 0 the bitplane pointer is never rewound (the busy
guest's own behaviour, F-2), the fetched data is zero from the fifth
open line, and `den_pf_quiet` is 1 on hpos 0-62, on each of hpos 70,
78 … 214 between landings, and on hpos 222-226 — so at hpos 64 the flag
is 0 (no firing) and at hpos 224 it is 1 but the divergence is
unobservable. (Gate 2's probes had measured `setup_dmawake`'s BPL1MOD −40
variant, which (ix) is defined to differ from; on that variant the flag
is 0 from hpos ≈ 62 to the line's end.) The conclusion stands and Gate 3
proved it by running both mutations: (ix) catches neither; under (x)'s aligned window neither has a witness either, which
is what makes (x) the boundary control. A *dropped-conjunct* spelling
of either position mutation is additionally caught by check (16)'s
occurrence count (four → three); an *argument-substitution* spelling
(`2u * timing->hpos` written twice) is not — which is why (xiii) is
owed regardless; `den_hold`
not written on the fast branch (a HAM line after a border — C-DN2); the
predicate evaluated per period from `p` (no golden fails — caught by
check (16)'s "assigned once, above the loop" and by the host figure);
the store block or the hold duplicated in the fast branch (checks (8),
(11)); the two calls `den_sprites`/`den_collide` **moved OUT of the else
branch**, so they run on the fast path too (one call site each — checks
(10) and (12) still pass; no golden fails; the host figure regresses — a
performance-only mutation, caught by obligation 14's before/after); the
two calls **duplicated INTO the fast branch** (two call sites — caught by
checks (10) and (12)).
**Not a mutation:** `den_pf_quiet` dropped from the predicate (F-OW9 —
equivalent by proof; no golden can or should catch it).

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
