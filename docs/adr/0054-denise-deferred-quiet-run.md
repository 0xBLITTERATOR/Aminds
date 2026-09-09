# ADR-0054 — The deferred Denise and the quiet run: Denise's work runs at the first observation, never observably late; idle runs emit as one

- **Status:** **PROPOSED** (Gate 1, 2026-09-09) — Gate 2 attempt 1 (blind
  Opus, `releases/R0446_Denise_Deferred_Quiet_Run/docs/gate2_review_attempt1.md`)
  returned FAIL on three accounting defects (the contract's precondition
  violated once in the test tree; the sync sweep's counts; the A72 metric's
  run and derivation) with thirteen conditions and seven minors — the
  exactness argument re-derived independently and found to hold; all
  applied in this text; attempt 2 pending; then Francesco's ratification.
  **Gate 3 is additionally gated on the A72 arm reading (D5): if the spike
  arm shows no model-side gain on the target, this ADR is withdrawn before
  any implementation on the release branch, as R0439 was.** Amends
  **ADR-0037** D3/D6 (when `den_tick`'s per-clock work executes),
  **ADR-0038** D4/D5/D6/D8 and **ADR-0039** D3/D5 (the single-site and
  single-producer invariants — kept by two shared helpers, one check
  re-decided, one producer licensed), **ADR-0042** D3 (its "inside the loop"
  shape, for the quiet case only — alternative (G) adopted there with its
  objections answered one by one) and D4/D5 (how the per-clock goldens
  observe), **ADR-0053** (the quiet run runs where `den_shift_cck` is
  skipped). Every Denise convention (C-DN1…C-DN10, C-DS9, C-CX1…C-CX8) is
  unchanged; every observable value — CLXDAT at every read, the published
  line at every boundary — is bit-identical.
- **Date:** 2026-09-09.
- **Release:** R0446 (Denise deferred + quiet run). Gate 0 record:
  `releases/R0446_Denise_Deferred_Quiet_Run/docs/research_gate0.md`
  (F-DD1…F-DD8); research: `research/Denise_Cost/findings.md` §9–§10 and
  `report.md` (scratch branch `research/denise-s2-defer`, the measured
  prototype).

## Context

RTF-3's criterion is busy + output ≥ 1.15× (Francesco's §4.5.1 decision,
2026-09-08); measured 1.18× (R0442 Boot 1); R0445 shipped ~4 % on the model
side (A72 pending); the governor (R0444) is being read tonight. Denise is
~40 % of the A72 run: `den:window` 204.3 cyc/CCK (30.66 %), `den:border`
94.9 (5.84 %), `den:vclosed` 78.4 (3.63 %) (Boot 3, busy_real). The
Denise-cost research established in cycle 2 that reordering the per-period
work does not pay (−1.4 % / −2.3 % with whole-line batches — the
dispatch/locality half of the structural hypothesis is refuted), and that
the **idle** part of Denise's work — the border and the vertical blank,
37–42 % of the busy guests' clocks, 100 % of an idle display's — is
expensive only because it is done per period: three stores, a bound test,
the hold, two helper entries and the loop, ×4 per clock. R0439 tried to skip
that work per clock and lost on the A72 (`den:window` 194.0 → 218.2
cyc/CCK, the run ~5 % slower) because its predicate taxed the in-window
periods. The quiet run skips it **per run**, which needs to know the run's
extent in advance — which the deferral provides. Measured on the host
(`MEASURED ON QEMU/M1`, `-O3 -flto`, interleaved ×4, exact on every
oracle): **busy_real +7.0 % (7.55× → 8.12×), busy +8.1 %, rulez +43 %**.
Projected busy+output on the A72: 1.18× → **~1.26× (ESTIMATED = 1.18 ×
1.07; A72 TO VERIFY)**.

## Decisions

### D1 — The deferred Denise: `den_tick`'s per-clock work executes at the first observation or input change after its clock, never observably late

`den_tick(chipset, hpos, vpos)` (its signature narrowed to what it reads —
it read nothing else from `timing`) is no longer called at its own colour
clock except at `hpos == 0`. Every other clock is appended to the **pending
run** — `den_defer_hpos0`, `den_defer_n`, `den_defer_vpos`: one contiguous
span inside one line — and the run is **flushed** (replayed in order,
`den_tick` per clock) at the first of:

1. **an input write through `am_chipset_custom_write`** to a select
   `den_tick` or its callees read: BPLCON0/1/2, DIWSTRT/DIWSTOP, COLOR00–31,
   CLXCON, BPL1DAT, SPR0POS…SPR7DATB (`den_input_select`, one predicate);
   CPU, Copper MOVE (`cop_execute`) and sprite DMA (`spr_deliver`) all
   arrive here (F-DD2);
2. **a landing overflow** — see the log below; normally a landing is logged,
   not flushed;
3. **a CLXDAT read** (`am_chipset_custom_read_effect`), the one
   CPU-readable pipeline output (F-DD1) — the flush makes the read see the
   bits "as of the end of the last completed colour clock" exactly as
   ADR-0039 C-CX3 states, because every pending clock IS a completed clock;
   every custom read, byte or word, reaches this path (`am_memory.c`'s
   `custom_read_word`), so no read sees stale `clxdat`;
4. **the line boundary** — at the `hpos == 0` tick the previous line's run
   is flushed and that clock's own `den_tick` runs immediately, so the line
   is published at the instant ADR-0037 D5 fixes and the bus's display hook
   (`am_bus.c:135-147`, after the tick) reads what it reads today;
5. **`am_chipset_denise_sync`** (D4), for observers outside the model.

**The contract, with its scope stated.** *For every Denise input written
through `am_chipset_custom_write`, by the plane-1 landing in `bpl_tick`, or
by reset — which in `src/` is every writer there is (F-DD2's sweep, now
tree-wide) — no input changes between a deferred clock and its replay,
because every such write flushes first.* A program therefore cannot
distinguish this machine from the per-clock one: every value it can read is
produced after the clocks that determine it have all been replayed. **Code
outside the model that assigns a Denise input field directly is outside the
contract and must call `am_chipset_denise_sync` first**; the tree has one
such site today (`tests/machine/test_interlace_timing.c`'s COLOR01 probe
clear — it survives only because that scenario never reads COLOR01; it is
routed through the file's own `chip_write` at Gate 3), and **check 18** (D3)
pins that no file outside `src/machine/am_chipset.c` assigns one. Denise's
internal state between flushes is *not yet computed*; it is invisible to
every register read, and it is machine state in ADR-0042 D1's sense (two
machines fed identical inputs carry identical pending runs at every instant
— the cross-instance memcmp holds; the fields sit after `den_hist`, so
`test_timing_master_clock.c:918`'s prefix memcmp is untouched). Sync is
observationally neutral: replaying `[a,b)` then `[b,c)` is replaying
`[a,c)`, so a flush at an instant the model never flushes changes no later
observable — which is what lets the harness call it freely (D4).

**Reset drops the run, exactly.** `am_chipset_reset` zeroes every field the
discarded clocks would have written — `den_line/den_code/den_spr`,
`den_units`, `den_cur`, `den_done_*`, `den_line_vpos`, `den_sr`,
`den_sr_left`, `den_out`, `den_hist`, `den_hold`, `clxdat`, the converters,
`spr_out` — and sets both flags to 1; the drop is therefore equivalent, and
checks 5/9/13/15 (every Denise field has its own reset line) now guard that
equivalence as well as what they guarded before.

**Two couplings the contract rests on, named (§16.3).** (a) The log's index
semantics below ("the pending clock it precedes") and the same-clock
ordering argument depend on the engine order `bpl_tick` < `cop_tick` <
`spr_tick` < `den`'s slot in `am_chipset_tick` — pinned by
`check_blitter_structure.sh`'s seven-engine order and check 1/2 of the
Denise script. (b) `hpos0 + k` reconstructs each pending clock's hpos only
because `am_chipset_tick` runs exactly once per colour clock in hpos order
(ADR-0015's contract) and a run never crosses hpos 0 (the append is
strictly the `else` of the boundary branch — check 17 pins it). Both are
documented at the new fields' declarations in `am_chipset.h`, as ADR-0042 D1
documented the flags.

**The landing log (D2's precondition).** The plane-1 landing in `bpl_tick`
does not flush: it is **logged** — `den_defer_load_idx[i]` = the pending
clock it precedes (the landing runs before that clock's `den_tick` would,
and the clock's append happens after `bpl_tick` in the same tick),
`den_defer_load_dat[i][6]` = the words `bpl_dat` holds at the landing;
capacity **64**: the model's own fetch window is clamped to DDF $18…$D8
(`AM_CHIPSET_DDF_MIN/MAX`), plane 1 lands once per hires unit of 4 clocks,
so a line carries at most (220 − 24)/4 = **49** landings (lores 25) — 64 is
the next power of two and the constant is not load-bearing: on overflow the
run flushes and the landing loads directly (still exact). Whichever of the
log or the clock append first observes an empty run sets its origin
(`den_defer_hpos0/vpos`); two landings cannot both precede one appended
clock (one plane-1 landing per clock, and any two clocks are separated by an
append unless hpos 0 intervened, which flushes). The flush replays each
logged landing (`den_load_words`, the load body parameterised on its six
words — `den_load` becomes `den_load_words(chipset, chipset->bpl_dat)`)
immediately before the clock it precedes; landings logged after the last
pending clock are applied at the end of the flush, before whatever
triggered it. Each landing stays its own conversion (C-DN7): the log never
merges two, and a same-clock Copper BPL1DAT MOVE — an input write, so a
flush — replays the logged landing before applying its own load, the order
the real clock has (`bpl_tick` before `cop_tick`).

### D2 — The quiet run: a run with both quiescence flags set and no landing inside is emitted as one

Inside a flush, before replaying clock k, if `den_pf_quiet != 0 &&
den_spr_quiet != 0` and the next logged landing is at `next_load > k`,
the clocks `[k, next_load)` are emitted by **`den_quiet_run`** instead of
next_load − k calls of `den_tick`. Under the two flags every period of
those clocks is the same period, by ADR-0042 D3's two skips and ADR-0038's
quiet sprite phase: b = 0 (no serialiser data, so `den_shift_cck` is
skipped), colour COLOR00 in and out of the window, code 0, present 0,
`den_hold` = COLOR00, and the in-window collision `clxdat |= hits(0, 0)` —
an OR that is idempotent and whose operand is constant within the run
(CLXCON writes flush). `den_quiet_run` therefore: computes the window once
(D3's `den_window`), determines whether any of its 4·cnt periods falls
inside (`vertical_open && 2h < hstop && 2(h+cnt) > hstart` — exact for the
contiguous set {2h … 2(h+cnt)−1} that `p = 2·hpos + (q ≥ 2)` produces,
including odd `hstart` and a run ending on the edge; it cannot degenerate,
since `hstart ≤ 255 < 256 ≤ hstop` by construction), emits the 4·cnt periods
through D3's `den_emit` (COLOR00, 0, 0; the bound; `den_hold`), and ORs once
through `den_collide` if any period was in-window. **The flags are constant
across the run:** `den_pf_quiet` is cleared only by the load body (check 15)
and the next load bounds the run; `den_spr_quiet` is cleared only by an SPRx
write (which flushed first) and set only at the end of the `hpos == 0`
tick (never inside a run). A run's clocks may turn quiet mid-flush (the
end-of-tick re-derivation sets `den_pf_quiet` when the history drains): the
flush re-tests before every clock, so the remaining clocks go quiet — which
is exactly what the per-clock engine produces. No serialiser, history,
latch or converter state is touched — under the predicate `den_tick` would
not touch it either. This is R0439's idle path at run granularity (F-DD5):
**one predicate per run, none per period; the in-window periods execute
exactly what they executed before.**

### D3 — Single-site and single-producer invariants: two helpers, one check re-decided, one producer licensed, three checks added

The prototype duplicated four things ADR-0037/0038/0039 pin to one site and
produced one thing ADR-0038 D6 assigns to one producer. This ADR keeps the
sites single-spelled by extraction — ADR-0053's discipline — and decides the
rest explicitly:

- **`den_window(chipset, vpos, &hstart, &hstop, &vertical_open)`** — the one
  spelling of DIWSTRT/DIWSTOP's arithmetic and Denise's ONE caller of
  `bpl_vertical_open` (check 6 stays "defined once, two callers":
  `bpl_tick` and `den_window`; the research profiler's classifier, under
  `AM_ENGINE_PROFILE`, keeps its excluded status). `den_tick` and
  `den_quiet_run` both call it.
- **`den_emit(chipset, merged, code, present, rgb)`** — the one site of the
  three buffer stores under the `den_units` bound (check 8), `den_units++`,
  and `den_hold = rgb` (check 11, ADR-0038 D4/C-DS9: the PLAYFIELD colour,
  never the merged one; the parameter is named `rgb` so the check's grep
  reads it). `den_tick`'s per-period tail and `den_quiet_run`'s loop both
  call it. Gate 4 measures whether the helper form keeps the quiet run's
  gain (D5): per period it re-introduces the bound test and two stores
  through `chipset` into the loop the quiet run exists to collapse, so the
  +5 % floor may be binding; the invariant is not traded for the number
  without Francesco's decision.
- **Check 12 re-decided:** `den_collide` is called from **exactly two named
  sites**, both inside Denise — `den_tick`'s per-period tail, after
  `den_sprites` (the ordering reason: `present` is this period's), and
  `den_quiet_run`, once per run with `present ≡ 0` by construction (no
  sprite phase runs, so the ordering reason is vacuous there). Check 14
  (`clxdat` two writers) is **preserved**: the quiet run ORs through
  `den_collide`, never on its own.
- **ADR-0038 D6's single producer of `present`, licensed:** `den_sprites` is
  the one place that computes a period's presence — even in the quiet case,
  where its first statement writes 0. `den_quiet_run` produces `present ≡ 0`
  without it. The second producer is licensed because its value is derived
  from the very predicate (`den_spr_quiet`) that governs `den_sprites`' own
  early-out — the same fact, read once per run instead of once per period;
  ADR-0038 D6 is annotated in place.
- **Check 15 amended:** the flag clear moves with the load body into
  `den_load_words`; the check's want-list names it. The reason grows
  stronger: the clear now sits in the one callee shared by the two wrapper
  call sites AND the replay.
- **Check 16 (R0445) amended:** `den_load` writes nothing once the body
  moves; the writer list becomes `den_load_words` + `den_shift_cck`.
- **Check 3, count and constraint:** `den_load(chipset)` still has exactly
  two call sites (the BPL1DAT case; the landing's overflow fallback). The
  constraint ADR-0037 D6 meant — the plane-1 conversion happens at a bounded,
  argued set of sites — is restated over the body: **`den_load_words` is
  called from exactly three sites** (`den_load`'s body; `den_flush`'s in-run
  replay; `den_flush`'s trailing replay), each named in the check.
- **Check 17 (new):** `den_flush` is called from exactly the five sites D1
  names; `den_quiet_run` from exactly one, and that call is guarded by
  `den_pf_quiet != 0 && den_spr_quiet != 0` on the same line; the clock
  append is the `else` of `hpos == 0` in `am_chipset_tick`.
- **Check 18 (new):** no file outside `src/machine/am_chipset.c` assigns a
  Denise input field (`bplcon0/1/2`, `diwstrt/diwstop`, `den_color[]`,
  `clxcon`, `spr_pos/ctl/data/datb[]`, `bpl_dat[]`) — the contract's
  precondition, enforced rather than remembered.

### D4 — Observation for tests and instruments: `am_chipset_denise_sync`

`am_status_t am_chipset_denise_sync(am_chipset_t *chipset)` flushes the
pending run. **The model never calls it** — its own consumers (the CLXDAT
read, the boundary publication) flush internally. It exists for observers
outside the model that read Denise pipeline state directly. **The sweep,
with its criterion stated** (comment-stripped source lines reading, through
`chipset.`, any of `den_out den_sr den_sr_left den_hist den_hold den_units
den_line den_code den_spr den_cur den_done_* den_line_vpos den_pf_quiet
den_spr_quiet clxdat spr_out spr_sr_a spr_sr_b spr_sr_left`):
`test_denise_collisions.c` **35** (it reads `clxdat` directly, not through
the read-and-clear path — every one syncs; two are structurally special:
the hash of the **in-progress** buffer `den_line[den_cur]` at `:231`, which
is precisely what the deferral has not computed yet, and the two-instance
comparison at `:1008–1016`, which must sync **both** instances before
asserting `same_pixels && clxdat_a != clxdat_b`), `test_denise_playfield.c`
17, `test_denise_sprites.c` 14, `test_denise_quiescence.c` 8 (the record),
`test_timing_master_clock.c` 1. Gate 3 adds a sync before each; the research
profiler (`AM_ENGINE_PROFILE`) is handled by D6's instrument decision.
**The twenty-four `denise_state_*` goldens are NOT regenerated:** produced
from the per-clock engine, the nineteen `MODE_REGISTER` scenarios must
reproduce byte for byte with the harness syncing before each per-clock
record, and the five `MODE_PROGRAM` scenarios reproduce through the
publication path with no sync at all — that reproduction is the proof that
every inter-tick value the goldens fix is unchanged.

### D5 — Exactness proof, acceptance, and the A72 gate

**Oracles (all must be bit-identical):** the twenty-four `denise_state_*`
goldens (D4); the frozen guests (busy/busy_real 134,784,170 CCK, rulez
134,782,603); the cross-instance memcmp; **the trace goldens** — the
research oracle promoted to a host test `test_denise_trace`: for busy_real,
busy and rulez, `tests/machine/frozen/denise_trace_<guest>.golden` generated
from **main before this change** (as ADR-0042's goldens were generated from
the unmodified engine): every published line's hash and, every 997 steps, a
CLXDAT read-and-clear plus the Denise/converter state hash, over
**2,000,000 steps per guest** (≈ 2.8 s of Amiga time each — the research's
8,000,000 shortened for golden size, ≈ 1.8 MB per guest against the 24 MB
`tests/machine/frozen/` holds today, and `verify` time), **with pre-declared
non-degeneracy**: ≥ 40,000 published lines, ≥ 2,000 samples and ≥ 300
distinct line hashes per guest, the actual figures recorded at Gate 3; a
generation that misses them is not a golden. Plus R0445's
`test_denise_hoists`, the eighteen structural checks, Release `-Werror`
clean, no heap, and `sizeof(am_machine_t)` — the compiler's figure, recorded
at Gate 3 and asserted at all three sites (the prototype measures 1,320,176
= 1,319,336 + 840, `am_chipset_t` 8,376 → 9,216).

**Host acceptance:** all oracles identical AND the interleaved `-O3 -flto`
timing (`MEASURED ON QEMU/M1`) shows the quiet run's gain retained through
D3's helpers: **busy_real ≥ +5 %** (the prototype's +7.0 % less an allowance
for `den_emit`'s per-period bound test and stores), busy not a regression.
**Failure branches:** any oracle difference → not shipped (a defect);
busy_real gain < 5 % with the helpers → recorded, and the choice between the
prototype's own loop (with check 17 pinning it) and not shipping is
Francesco's — the invariant is not silently traded.

**The A72 gate — two readings, pre-declared in full.** Instrument: the
engine-profile image runs the guest fifteen times, one profiled slot each,
and prints `ratio=` (the model-only busy_real speed, ×100) for every run.
**The compared run is `cal`** — run 0, which wraps an empty interval: in it
every slot's wrap is inactive on both arms, so the two arms differ only by
the code under test. The `den` and `dncol` runs are **not comparable**
across a deferred and a per-clock build (the base arm pays two PMU reads
per colour clock in its `den` run at the tick site; the spike arm pays them
per replayed clock inside the flush and once per quiet run). *Bias term,
named and bounded:* the spike arm executes fewer inactive wrap tests per
colour clock (the quiet clocks are wrapped once per run, not per clock) —
≤ 2 branch tests × ~37 % of clocks against a ~664 cyc/CCK budget, i.e.
< 0.5 % in the spike's favour; the threshold below is seven times that.
`ratio=` is an integer ×100 (resolution ≈ 0.13 % at 755). Both arms run the
identical guest for the identical CCK budget.
- *Before Gate 3:* `kernel8-S2-spike-arm.img` (research `22d31e9c`, the
  instrument decision of D6 applied, `-DAMINDS_ENGINE_PROFILE=ON
  -DAM_RESEARCH_DENISE_DEFER`, busy_real; 529,900 b, sha256
  `0071b5a38617da6b…`) vs `kernel8-E-r0445-arm.img` (its base, same
  configuration; 527,340 b, `26f6f75d…`), one boot each. **Gate 3 opens iff the spike
  arm's `cal`-run `ratio=` exceeds the base arm's by ≥ 3.5 %** — half of the
  host's whole-run +7.0 %, in whole-run terms (R0445's rule used a per-slot
  metric and its own arithmetic; this one is whole-run against a whole-run
  host delta, and the two are not "the same terms"). Below that this ADR is
  **withdrawn** — recorded like R0439, the research conclusion updated
  ("the quiet run does not transfer to the A72"), no code on the release
  branch. **The 3.5 % is Francesco's number to confirm at ratification and
  may not move after the reading.**
- *After Gate 4, before ship:* two images from the `--no-ff` merge commit
  and its first parent, profile configuration, busy_real, same session:
  **kept iff the `cal`-run `ratio=` improves by ≥ 3.5 %**; otherwise
  reverted under a pre-declared branch identical in form to ADR-0053 D4's
  (one revert; annotations keep a dated closing note; status → REVERTED;
  the test and goldens retire with the code). This ADR does NOT ship on
  host evidence alone (new architecture, and R0439 is its per-clock cousin).

### D6 — Bounds

`include/aminds/am_chipset.h`: the pending run and the log (after
`den_hist`, with the contract and the two couplings documented at the
declarations), `am_chipset_denise_sync`. `src/machine/am_chipset.c`:
`den_tick`'s signature, `den_flush`, `den_input_select`, the log at the
landing, `den_load_words`, `den_quiet_run`, `den_window`, `den_emit`, the
tick site, the three flush hooks, reset/init; **and the profiling
instrument (`AM_ENGINE_PROFILE`, research-only code compiled into no shipped
build) — decided here, not at Gate 3: per-clock DEN accounting is
PRESERVED** — the replayed `den_tick` is wrapped inside `den_flush` with its
class computed from (hpos, vpos) (`am_ep_den_class_hv`), the quiet run is a
fourth DEN class (`quiet/RUN`, one call per run, its clock count reported
beside it), the quiet run's single `den_collide` carries the DENCOL wrap,
and `total_cck` is re-sourced from the CHIP slot (the one slot that is
exactly one call per colour clock); so `den:vclosed/border/window` — the
instrument every Denise decision since R0439 rests on, this ADR's Context
included — keep meaning what they meant. `src/hal/rpi4/main.c`: the
`sizeof` figure AND the instrument's class table / `total_cck` source;
`mmu.h`: the `sizeof` prose. Tests: the five suites of D4 sync before
observing (`test_denise_collisions.c`'s two special sites re-argued);
`tests/machine/test_interlace_timing.c`'s COLOR01 probe clear routed through
`chip_write`; `test_denise_trace` + three goldens; `check_denise_structure.sh`
checks 3 (the `den_load_words` clause), 6 (caller named), 12 (two sites), 15
(`den_load_words`), 16 (`den_load_words`), 17 and 18 (new). Annotations in
place: ADR-0037 D3/D6, ADR-0038 D4/D6/D8, ADR-0039 D3/D5, ADR-0042 D3 +
alternative (G) + D5, ADR-0053. The release folder; the state file. **No
HAL behaviour change, no heap, no golden regenerated, no convention
touched.** Gate 3 by `gate-new-mechanism-implementation` (Opus) — new
mechanism; its brief carries the exact check delta (3, 6, 12, 15, 16, 17,
18) and the instrument decision above.

## Alternatives considered and rejected

- **(A) An event log with a shadow register file** (the S2 of the charter).
  Rejected: the flush-at-input-change form is exact with no log but the
  landings, and the research showed the batching itself has no value —
  only the quiet run does, and it needs no shadow registers.
- **(B) The quiet run without deferral** (a per-clock predicate). That is
  R0439 (ADR-0042 alternative (J)): host-neutral, A72 −5 %. The run's extent
  is what makes one predicate per run possible; it is known only in
  arrears.
- **(C) A per-line quiet path without any deferral by predicting the run**
  (e.g. "no landing until DDFSTRT"). Rejected: Copper/CPU writes are not
  predictable; exactness would rest on a speculation and a rollback.
- **(D) Keep the prototype's duplicated window/emit/hold sites and re-decide
  checks 6/8/11.** Rejected under §7.3 (Architectural Correctness above
  Performance): helpers keep the single spellings; the cost is measured, and
  the trade, if any, is Francesco's (D5).
- **(E) Regenerate the per-clock goldens from the deferred engine.**
  Rejected: they are the oracle because they came from the per-clock
  engine; D4's sync is what lets them stand.
- **(F) Ship on host evidence as R0445 did.** Rejected for this release:
  new architecture, and R0439's precedent is a per-clock cousin of exactly
  this lever; the A72 arm already exists and costs one boot.
- **(G) Make `am_chipset_display_line` itself sync.** Rejected: publication
  is immediate at the boundary already; a sync inside a `const` accessor
  would be a hidden write on the read path.
- **(H) Drop the `den` profiling classes under deferral** (the prototype's
  first form, `(void)&am_ep_den_class`). Rejected: it would retire the
  instrument that produced this ADR's own numbers and every Gate 4 Denise
  measurement since R0439, and it made the two A72 arms instrumentally
  asymmetric. Preserved per D6.
- **ADR-0042's alternative (G), adopted for the quiet case only, its
  objections answered one by one:** a second window spelling / a third
  `bpl_vertical_open` caller → `den_window` (check 6 unchanged); a fourth
  `den_spr` assignment → `den_emit` (check 8); a second `den_hold` site →
  `den_emit` (check 11); a third `clxdat` writer → none, the OR goes through
  `den_collide` (check 14 unchanged); a second producer of presence and
  collision bits → licensed by the shared predicate (ADR-0038 D6 annotated)
  and check 12 re-decided to two named sites.

## Consequences

- Denise's idle work (border, vertical blank, blank lines) costs one loop
  per run instead of four steps per period; the display window is untouched
  and remains the structural residue (~31 % of the A72 run).
- A new observation contract exists and is stated with its scope: Denise's
  work runs at the first observation after its clock; inputs change only
  through the register path, the landing and reset (check 18); tests that
  inspect Denise state call `am_chipset_denise_sync` first; programs need
  nothing.
- `am_chipset_t` grows by 840 bytes; `sizeof(am_machine_t)` is the
  compiler's figure (1,320,176 measured on the prototype).
- Checks 6/8/11 keep their single sites through `den_window`/`den_emit`;
  check 12 names two sites; checks 3/15/16 follow the load body; checks 17
  and 18 pin the flush sites, the quiet run's guard, the append's placement
  and the contract's precondition.
- The profiling instrument keeps its per-clock DEN classes and gains a
  quiet-run class.
- Projected busy+output 1.18× → ~1.26× (ESTIMATED; A72 TO VERIFY under D5's
  two readings).

## Future implications

- With the idle work collapsed, the next Denise lever can only be a leaner
  in-window period (S2″, no measured basis yet) or parallelism (S3, whose
  precondition — Denise as a separable pure function of its inputs and flush
  points — this ADR's contract establishes without deciding anything about
  cores).
- Historical Boot's real software (Kickstart 1.3's blank border, Workbench's
  vertical blank) is exactly the idle-run population; the A72 reading on
  busy_real is a lower bound of what such software would see.
