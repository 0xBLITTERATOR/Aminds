# ADR-0054 — The deferred Denise and the quiet run: Denise's work runs at the first observation, never observably late; idle runs emit as one

- **Status:** **PROPOSED** (Gate 1, 2026-09-09) — awaiting Gate 2 (blind
  Opus) and Francesco's ratification. **Gate 3 is additionally gated on the
  A72 arm reading (D5): if the spike arm shows no model-side gain on the
  target, this ADR is withdrawn before any implementation on the release
  branch, as R0439 was.** Amends **ADR-0037** D3/D6 (when `den_tick`'s
  per-clock work executes), **ADR-0038** D4/D5/D8 and **ADR-0039** D3/D5 (the
  single-site invariants, kept by two shared helpers and one re-decided
  check), **ADR-0042** D3 (its "inside the loop" shape, for the quiet case
  only — alternative (G) adopted there with its objections answered) and
  D4/D5 (how the per-clock goldens observe). Every Denise convention
  (C-DN1…C-DN10, C-DS9, C-CX1…C-CX8) is unchanged; every observable value —
  CLXDAT at every read, the published line at every boundary — is
  bit-identical.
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
~40 % of the A72 run: `den:window` 204 cyc/CCK (30.7 %), `den:border` 95
(5.8 %), `den:vclosed` 78 (3.6 %) (Boot 3, busy_real). The Denise-cost
research established in cycle 2 that reordering the per-period work does not
pay (−1.4 % / −2.3 % with whole-line batches — the dispatch/locality half of
the structural hypothesis is refuted), and that the **idle** part of
Denise's work — the border and the vertical blank, 37–42 % of the busy
guests' clocks, 100 % of an idle display's — is expensive only because it is
done per period: three stores, a bound test, the hold, two helper entries
and the loop, ×4 per clock. R0439 tried to skip that work per clock and lost
on the A72 because its predicate taxed the in-window periods. The quiet run
skips it **per run**, which needs to know the run's extent in advance — which
the deferral provides. Measured on the host, exact on every oracle:
**busy_real +7.0 % (7.55× → 8.12×), busy +8.1 %, rulez +43 %**. Projected
busy+output on the A72: 1.18× → **~1.26× (ESTIMATED = 1.18 × 1.07; A72 TO
VERIFY)**.

## Decisions

### D1 — The deferred Denise: `den_tick`'s per-clock work executes at the first observation or input change after its clock, never observably late

`den_tick(chipset, hpos, vpos)` (its signature narrowed to what it reads —
it read nothing else from `timing`) is no longer called at its own colour
clock except at `hpos == 0`. Every other clock is appended to the **pending
run** — `den_defer_hpos0`, `den_defer_n`, `den_defer_vpos`: one contiguous
span inside one line — and the run is **flushed** (replayed in order,
`den_tick` per clock) at the first of:

1. **an input write** — `am_chipset_custom_write` to a select `den_tick` or
   its callees read: BPLCON0/1/2, DIWSTRT/DIWSTOP, COLOR00–31, CLXCON,
   BPL1DAT, SPR0POS…SPR7DATB (`den_input_select`, one predicate); CPU,
   Copper and sprite DMA all arrive here (F-DD2);
2. **a landing overflow** — see D2's log; normally a landing is logged, not
   flushed;
3. **a CLXDAT read** (`am_chipset_custom_read_effect`), the one
   CPU-readable pipeline output (F-DD1) — the flush makes the read see the
   bits "as of the end of the last completed colour clock" exactly as C-CX3
   states, because every pending clock IS a completed clock;
4. **the line boundary** — at the `hpos == 0` tick the previous line's run
   is flushed and that clock's own `den_tick` runs immediately, so the line
   is published at the instant ADR-0037 D5 fixes and the bus hook
   (`am_bus.c`, after the tick) reads what it reads today;
5. **`am_chipset_denise_sync`** (D4), for observers outside the model.

**The contract:** a program cannot distinguish this machine from the
per-clock one — every value it can read is produced after the clocks that
determine it have all been replayed, and no Denise input can change between
a deferred clock and its replay (every input write flushes first). Denise's
internal state between flushes is *not yet computed*; it is invisible to
every register read, and it is machine state in ADR-0042 D1's sense (two
machines fed identical inputs carry identical pending runs at every instant,
so the cross-instance memcmp holds). Reset clears the run.

**The landing log (D2's precondition).** The plane-1 landing in `bpl_tick`
does not flush: it is **logged** — `den_defer_load_idx[i]` = the pending
clock it precedes (the landing runs before that clock's `den_tick` would),
`den_defer_load_dat[i][6]` = the words `bpl_dat` holds at the landing;
capacity 64 (a hires line carries at most 57); on overflow the run flushes
and the landing loads directly (still exact). The flush replays each logged
landing (`den_load_words`, the load body parameterised on its six words —
`den_load` becomes `den_load_words(chipset, chipset->bpl_dat)`) immediately
before the clock it precedes; landings logged after the last pending clock
are applied at the end of the flush, before whatever triggered it. Each
landing stays its own conversion (C-DN7): the log never merges two, and a
same-clock Copper BPL1DAT MOVE — an input write, so a flush — replays the
logged landing before applying its own load, the order the real clock has
(`bpl_tick` runs before `cop_tick`).

### D2 — The quiet run: a run with both quiescence flags set and no landing inside is emitted as one

Inside a flush, before replaying clock k, if `den_pf_quiet != 0 &&
den_spr_quiet != 0` and the next logged landing is at `next_load > k`,
the clocks `[k, next_load)` are emitted by **`den_quiet_run`** instead of
k − next_load calls of `den_tick`. Under the two flags every period of those
clocks is the same period, by ADR-0042 D3's two skips and ADR-0038's quiet
sprite phase: b = 0 (no serialiser data, so `den_shift_cck` is skipped),
colour COLOR00 in and out of the window, code 0, present 0, `den_hold` =
COLOR00, and the in-window collision `clxdat |= hits(0, 0)` — an OR that is
idempotent and whose operand is constant within the run (CLXCON writes
flush). `den_quiet_run` therefore: computes the window once (D3's
`den_window`), determines whether any of its 4·cnt periods falls inside
(`vertical_open && 2h < hstop && 2(h+cnt) > hstart`, exact for a contiguous
span), emits the 4·cnt periods through D3's `den_emit` (COLOR00, 0, 0; the
bound; `den_hold`), and ORs once if any period was in-window. **The flags are
constant across the run:** `den_pf_quiet` is cleared only by `den_load`
(check 15) and the next load bounds the run; `den_spr_quiet` is cleared only
by an SPRx write (which flushed first) and set only at the end of the
`hpos == 0` tick (never inside a run). No serialiser, history, latch or
converter state is touched — under the predicate `den_tick` would not touch
it either. This is R0439's idle path at run granularity (F-DD5): **one
predicate per run, none per period; the in-window periods execute exactly
what they executed before.**

### D3 — Single-site invariants kept by two helpers; one check re-decided

The prototype duplicated four things ADR-0037/0038/0039 pin to one site.
This ADR keeps them single-spelled by extraction — ADR-0053's discipline —
and re-decides one:

- **`den_window(chipset, vpos, &hstart, &hstop, &vertical_open)`** — the one
  spelling of DIWSTRT/DIWSTOP's arithmetic and Denise's ONE caller of
  `bpl_vertical_open` (check 6 stays "defined once, two callers":
  `bpl_tick` and `den_window`). `den_tick` and `den_quiet_run` both call it.
- **`den_emit(chipset, merged, code, present, rgb)`** — the one site of the
  three buffer stores under the `den_units` bound (check 8), `den_units++`,
  and `den_hold = rgb` (check 11, ADR-0038 D4/C-DS9: the PLAYFIELD colour,
  never the merged one). `den_tick`'s per-period tail and `den_quiet_run`'s
  loop both call it. Gate 4 measures whether the helper form keeps the
  quiet run's gain (D5); the invariant is not traded for the number without
  Francesco's decision.
- **Check 12 re-decided:** `den_collide` is called from **exactly two named
  sites**, both inside Denise — `den_tick`'s per-period tail, after
  `den_sprites` (the ordering reason: `present` is this period's), and
  `den_quiet_run`, once per run with `present ≡ 0` by construction (the
  ordering reason is vacuous there — no sprite phase runs). The check's
  grep names both.
- **Check 3 unchanged in count** (`den_load` from the BPL1DAT case and the
  landing's overflow fallback), its reason restated: the landing's
  conversion now happens through the log's per-landing replay.
- **Check 16 (R0445)** gains `den_load_words` beside `den_load` as a writer
  of the four shift-register fields — they are one load.
- **A new check 17:** `den_flush` is called from exactly the five sites D1
  names and nowhere else; `den_quiet_run` from exactly one (`den_flush`).

### D4 — Observation for tests and instruments: `am_chipset_denise_sync`

`am_status_t am_chipset_denise_sync(am_chipset_t *chipset)` flushes the
pending run. **The model never calls it** — its own consumers (the CLXDAT
read, the boundary publication) flush internally. It exists for observers
outside the model that read Denise state directly: the golden harness
(`test_denise_quiescence` records `den_out`/`den_sr_left`/… after each
elapse — it calls sync before each record), the four other suites that
inspect Denise fields (F-DD6's sweep), and the research profiler. **The
`denise_state_*` goldens are NOT regenerated:** produced from the per-clock
engine, they must reproduce byte for byte with the harness syncing before
each record — that reproduction is the proof that every inter-tick value the
goldens fix is unchanged.

### D5 — Exactness proof, acceptance, and the A72 gate

**Oracles (all must be bit-identical):** the nineteen `denise_state_*`
goldens (with D4's sync); the frozen guests (busy/busy_real 134,784,170 CCK,
rulez 134,782,603); the cross-instance memcmp; **the trace goldens** — the
research oracle promoted to a host test `test_denise_trace`: for busy_real,
busy and rulez, `tests/machine/frozen/denise_trace_<guest>.golden` generated
from **main before this change** (as ADR-0042's goldens were generated from
the unmodified engine): every published line's hash and, every 997 steps, a
CLXDAT read-and-clear plus the Denise/converter state hash, over 2,000,000
steps per guest (≈ 2.8 s of Amiga time each); reproduced by the deferred
engine; `R0445`'s `test_denise_hoists` and the seventeen structural checks
green; Release `-Werror` clean; no heap; `sizeof(am_machine_t)` = 1,320,176
at every site.

**Host acceptance:** all oracles identical AND the interleaved `-O3 -flto`
timing shows the quiet run's gain retained through D3's helpers: **busy_real
≥ +5 %** (the prototype's +7.0 % less a helper allowance), busy not a
regression. **Failure branches:** any oracle difference → not shipped (a
defect); busy_real gain < 5 % with the helpers → recorded, and the choice
between the prototype's own loop (with check 17 pinning it) and not shipping
is Francesco's — the invariant is not silently traded.

**The A72 gate — two readings, pre-declared:**
- *Before Gate 3:* the spike arm `kernel8-S2-spike-arm.img` vs
  `kernel8-E-r0445-arm.img` (F-DD8), one boot each in the next session.
  **Gate 3 opens iff the spike arm's model-only busy_real `ratio=` exceeds
  the base arm's by ≥ 3 %** (about half the host's +7 %, in the same terms
  R0445's threshold uses; `chip:all` net cyc/CCK recorded alongside). Below
  that this ADR is **withdrawn** — recorded like R0439, the research
  conclusion updated ("the quiet run does not transfer to the A72"), no
  code on the release branch.
- *After Gate 4, before ship:* the same two-arm rule as R0445 (images from
  the `--no-ff` merge commit and its first parent, profile configuration,
  busy_real; **kept iff `ratio=` ≥ +3 % over the base arm**; otherwise
  reverted under a pre-declared branch identical in form to ADR-0053 D4's).
  Both arms in one session with the R0445 arms if the session allows;
  otherwise the ship waits for the reading — this ADR does NOT ship on host
  evidence alone (the mechanism is new architecture, unlike R0445's exact
  restructure).

### D6 — Bounds

`include/aminds/am_chipset.h`: the pending run and the log (after `den_hist`
— the prefix memcmp rule), `am_chipset_denise_sync`. `src/machine/am_chipset.c`:
`den_tick`'s signature, `den_flush`, `den_input_select`, the log at the
landing, `den_load_words`, `den_quiet_run`, `den_window`, `den_emit`, the
tick site, the three flush hooks, reset/init. `src/hal/rpi4/main.c`,
`mmu.h`: the `sizeof` figure. Tests: `test_denise_quiescence` and the four
suites of F-DD6 call sync before observing; `test_denise_trace` + three
goldens; `check_denise_structure.sh` checks 3 (reason), 6 (caller named),
12 (two sites), 16 (`den_load_words`), 17 (new). Annotations in place:
ADR-0037 D3/D6, ADR-0038 D4/D8, ADR-0039 D3/D5, ADR-0042 D3 + alternative
(G) + D5, ADR-0053 (the quiet run runs where `den_shift_cck` is skipped).
The release folder; the state file. **No HAL change, no heap, no golden
regenerated, no convention touched.** Gate 3 by
`gate-new-mechanism-implementation` (Opus) — new mechanism; Gate 2 may rule
otherwise.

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

## Consequences

- Denise's idle work (border, vertical blank, blank lines) costs one loop
  per run instead of four steps per period; the display window is untouched
  and remains the structural residue (~31 % of the A72 run).
- A new observation contract exists and is stated: Denise's work runs at the
  first observation after its clock. Tests that inspect Denise state call
  `am_chipset_denise_sync` first; programs need nothing.
- `am_chipset_t` grows by 840 bytes; `sizeof(am_machine_t)` 1,320,176.
- Checks 6/8/11 keep their single sites through `den_window`/`den_emit`;
  check 12 names two sites; check 17 pins the flush sites.
- ADR-0042's alternative (G) is adopted for the quiet case only, its six
  objections each answered in D3.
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
