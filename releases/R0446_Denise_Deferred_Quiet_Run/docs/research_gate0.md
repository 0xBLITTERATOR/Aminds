# R0446 — Gate 0 research record: the deferred Denise and the quiet run

**Source of the release.** `research/Denise_Cost/` cycle 2 (`findings.md`
§9–§10, `report.md`, scratch branch `research/denise-s2-defer` at
`65aea0a6`), opened by Francesco ("ok procedi con S2", 2026-09-09) under the
constraints determinism + Manifest. The report's one recommendation: bring
S2′ — deferred Denise + quiet run — to a candidate ADR. This record is the
Gate 0 of that candidate. **The two-family discipline** (`GATE0_RESEARCH_
PROTOCOL.md`): (1) completeness — the corpus for this release is (a) the
hardware facts that bound what a program can observe of Denise, searched in
the AHRM register map as ADR-0039 already did, and (b) the ratified decisions
and structural invariants the change touches, enumerated with dispositions;
(2) source weighting — AHRM (authorized ground truth) for (a); the ratified
ADRs for (b); the research record for the measurements.

## Findings

- **F-DD1 — What a program can observe of Denise, and when (AHRM node0060,
  the register map's direction column; ADR-0039 D2/C-CX3; findings §3).**
  Of Denise's pixel pipeline exactly one output is CPU-readable: **CLXDAT
  ($00E, read-and-clear)** — the OCS model claims no other read row that
  Denise's pipeline produces (node0060's one Denise read row above $040,
  DENISEID `~07C`, is ECS and unclaimed; JOYxDAT/POTx are Denise-chip
  registers whose model lives outside the pipeline and reads nothing
  `den_tick` writes; VPOSR/VHPOSR are Agnus/timing). The second observable
  is the **published display line**, read by the bus's display hook at
  `hpos == 0` after the chipset tick (`am_bus.c:135-147`) through
  `am_chipset_display_line`, which returns the line `den_tick`'s own
  `hpos == 0` step published (ADR-0037 D5). ADR-0039 **C-CX3** already fixes
  the read granularity: "a CPU read sees and clears the bits as of the end
  of the last completed colour clock, never mid-clock". Both observation
  points are therefore *instants at which every colour clock before them is
  complete* — the precondition for deferring Denise's work to them.
- **F-DD2 — Denise's inputs and who writes them (source sweep, findings
  §3).** `den_tick` and its callees read: BPLCON0/1/2, DIWSTRT/DIWSTOP,
  COLOR00–31, CLXCON (and its two derived tables), the sprite registers
  SPR0POS…SPR7DATB and the converter state, the serialisers loaded by
  `den_load` from `bpl_dat`, and (hpos, vpos) — nothing else from `timing`
  (verified: the only `timing->` reads in `den_tick` were `hpos` and `vpos`).
  In `src/`, every register above is written **only through
  `am_chipset_custom_write`** (CPU, Copper MOVE via `cop_execute`, sprite
  DMA via `spr_deliver`; the writer sweep — comment-stripped, assignments to
  `bplcon0/1/2 diwstrt diwstop clxcon den_color[] spr_pos/ctl/data/datb[]
  bpl_dat[]` — finds custom_write (10 sites) and `am_chipset_reset` (38) as
  the only writers, and `den_sprites` for the converters, Denise-internal) or
  by **the plane-1 landing in `bpl_tick`** (`den_load`); `bpl_dat[]` is read
  only by `den_load`. So within the model the complete set of instants at
  which a Denise input changes is: a custom write to one of those selects, a
  landing, reset. **Over EVERY tracked source (`src`, `tests`, `tools`,
  `research`, `releases` — `releases/*/tests/host` is live, CMake-enrolled
  code), keyed on the chipset object (`chipset.`/`chipset->`/`am_chipset_t`
  operands — field names alone would also catch `test_bitplane_dma.c`'s
  test-local `bpl_setup_t.diwstrt`), the sweep finds THREE files with direct
  writers outside the model:** (i) `tests/machine/test_interlace_timing.c:1269`
  (`g_m.chipset.den_color[1] = 0x0000u`, the COLOR01 probe cleared mid-run on
  a LIVE, ticking machine) — under deferral that write would be seen by
  pending clocks that precede it; the scenario survives only because BPU = 0
  there (COLOR01 is never read) — luck, not design; routed through the
  file's own `chip_write` at Gate 3; (ii)
  `releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c`
  (`:211 den_color[i]`, `:245 bplcon0`, `:247 bplcon2` on its static
  chipsets) and (iii) `releases/R0443_Denise_Collision_LUT/tests/host/test_collision_lut.c`
  (`:60/:128/:146 clxcon`) — white-box harnesses that `#include
  "am_chipset.c"` under a `*_SELFTEST` define and NEVER call
  `am_chipset_tick`: a never-ticked chipset carries no pending run, so the
  writes cannot precede any deferred clock — excluded by that argument,
  written into check 18 as check 6 writes its `AM_ENGINE_PROFILE`
  exclusion. ADR-0054 D1 states the contract's scope accordingly (register
  path, landing, reset; direct writers must sync first); check 18 (D3) pins
  the precondition over that population.
- **F-DD3 — Exactness of deferral (findings §9; the oracle).** If no Denise
  input changes between a colour clock and its replay, `den_tick` replayed
  later computes exactly what it would have computed at its clock — it is a
  function of its own state, the inputs above and (hpos, vpos). Flushing the
  pending run at every input change (F-DD2), at every observation (F-DD1)
  and at the line boundary makes that condition hold by construction. The
  measurement oracle `research/Denise_Cost/tools/denise_trace.c` (every
  published line hashed; CLXDAT read-and-clear + a hash of the whole Denise
  and converter state every 997 steps) is **IDENTICAL** between the deferred
  and the per-clock engine on busy_real, busy and rulez (8,000,000 steps PER
  GUEST; 176,675 published lines and 8,024 samples per guest — 176,476 lines
  on rulez; 377 / 547 / 313 distinct line hashes). The landing is logged rather than flushed
  (second form): the log preserves EACH landing in order (C-DN7), and a
  same-clock Copper BPL1DAT MOVE — which flushes — replays the logged
  landing before applying its own load, the order the real clock has
  (`bpl_tick` before `cop_tick`).
- **F-DD4 — The reorder alone does not pay; the quiet run does (findings
  §9–§10).** Deferral with whole-line batches (mean run 209 clocks): −1.4 %
  / −2.3 % (busy_real / busy) — the per-period body costs the same wherever
  it runs. The **quiet run** — with `den_pf_quiet` and `den_spr_quiet` both
  set and no landing before the next logged one, every period of the run is
  the same period (b = 0, COLOR00, code 0, present 0, `den_hold` = COLOR00,
  the in-window collision an idempotent OR of a clxcon-constant word) —
  emitted as one loop: **busy_real +7.0 % (7.55× → 8.12×), busy +8.1 %,
  rulez +43 %** — `MEASURED ON QEMU/M1` (4-vCPU QEMU guest on Apple Silicon),
  Release `-O3 -flto`, interleaved ×4, medians; exact, every run separated.
  Coverage 36.8 % / 41.9 % / 100 % of clocks. All host figures in this record
  carry that label; the A72 is TO VERIFY (F-DD8). Both flags are constant across a run: `den_pf_quiet` is cleared
  only by `den_load` (the next one bounds the run), `den_spr_quiet` only by an
  SPRx write (flushes first) and set only at hpos 0 (never inside a run).
- **F-DD5 — Why this is not R0439 (ADR-0042 alternative (J)).** R0439
  added a per-clock predicate and a per-period branch to skip steps 4–5c
  out of the window; on the A72 the in-window periods paid for it
  (`den:window` +24 cyc/CCK) and the whole run lost 5 %. The quiet run tests
  its predicate **once per run**; no in-window period executes anything it
  did not execute before. The A72 sign is nevertheless a measurement
  (F-DD8).
- **F-DD6 — The ratified text and invariants the change touches, enumerated
  with dispositions.** ADR-0037 D3 ("`den_tick` runs once per colour
  clock", D6's placement) — *the work is still per clock and in D6's order,
  executed later; annotate*; ADR-0037 D5 (publication at hpos 0) —
  *unchanged: the boundary flush + the immediate hpos-0 step publish at the
  same instant*; ADR-0037 D8 / check 6 (one spelling of the vertical window;
  `bpl_vertical_open` two callers) — *the prototype adds a third caller:
  RESTORED by a single `den_window` helper that becomes Denise's one caller*;
  ADR-0038 D8 / check 10 (`den_sprites` one call site) — *unchanged (the
  quiet run has present ≡ 0 and calls nothing)*; ADR-0038 D4 / check 11
  (`den_hold` one site) — *the prototype adds a second: RESTORED by a single
  `den_emit` helper that owns the three stores, the bound and the hold*;
  ADR-0038 D5 / check 8 (`den_spr` one guarded assignment) — *same helper*;
  ADR-0039 D3/D5 / check 12 (`den_collide` one site after `den_sprites`) —
  *the quiet run needs the OR once per run: RE-DECIDED to two named sites,
  the second with present ≡ 0 by construction (the ordering reason is
  vacuous there)*; ADR-0039 C-CX3 — *preserved exactly by flush-on-read*;
  ADR-0042 D1/D2 (the flags) — *unchanged; the quiet run is D3's two skips
  applied to a run*; ADR-0042 D3 ("inside the loop") and alternative (G) —
  *(G)'s collapsed loop is ADOPTED FOR THE QUIET CASE ONLY, with (G)'s six
  objections answered by the two helpers and the re-decided check 12, not
  waived; annotate*; ADR-0042 D4/D5 (the per-clock goldens observe
  `den_out`/`den_sr_left` from the harness after each elapse) — *a public
  sync hook the harness calls before each record; the goldens themselves
  unchanged and must reproduce*; ADR-0053 (R0445) — *unchanged; the quiet
  run runs when `den_shift_cck` would be skipped*; ADR-0037 D6 check 3
  (`den_load` two call sites) — *still two (BPL1DAT case; the landing's
  overflow fallback), the landing itself logged; C-DN7 preserved by the
  log's per-landing entries; the constraint is restated over the body:
  `den_load_words` called from exactly three named sites*; **check 15**
  (flag clear/set sites) — *the clear MOVES with the load body into
  `den_load_words`: the want-list must name it (as written the check would
  fail); the reason grows stronger — one callee shared by both wrappers and
  the replay*; **check 16** (R0445: shift-register writers) — *`den_load`
  writes nothing once the body moves: the writer list becomes
  `den_load_words den_shift_cck` (a replacement, not an addition)*; **check
  14** (`clxdat` two writers) — *preserved: the quiet run ORs through
  `den_collide`*; **ADR-0038 D6** (`den_sprites` the one producer of
  `present`) — *the quiet run produces `present ≡ 0` without it: licensed by
  the shared predicate `den_spr_quiet`, annotated in place*; **ADR-0042
  alternative (G)'s objections, each dispositioned** — *window spelling /
  third `bpl_vertical_open` caller → `den_window`; fourth `den_spr` site and
  second `den_hold` site → `den_emit`; third `clxdat` writer → none; second
  producer of presence/collision bits → ADR-0038 D6 licence + check 12
  re-decided* — five objections, each dispositioned; **check 5** (every D1
  field has its own reset line) — *gains the four pending-run scalars (new
  machine state, ADR-0042 D1's precedent)*; **the sed function whitelists**
  of checks 3/15/16 — *gain `den_load_words` (each amendment is two edits,
  want-list and whitelist)*; `sizeof(am_machine_t)` (`main.c:140`, `mmu.h`) —
  *+840 bytes (the load log): 1,320,176; sweep*; the cross-instance memcmp
  (`test_timing_master_clock.c`) — *holds: pending state is a deterministic
  function of the input trajectory*; the twenty-four `denise_state_*`
  goldens — *NOT regenerated: ALL twenty-four record per-clock state through
  `sample()` — the five `MODE_PROGRAM` scenarios too, at instruction
  granularity, so they are not a control group — and all reproduce with ONE
  sync at the head of `sample()`; what that proves is stated in ADR-0054
  D4*. **Suites that read Denise pipeline state directly and need the sync
  hook before observing — the sweep's criterion, alias-aware:
  comment-stripped source lines reading any of `den_out den_sr den_sr_left
  den_hist den_hold den_units den_line den_code den_spr den_cur den_done_*
  den_line_vpos den_pf_quiet den_spr_quiet clxdat spr_out spr_sr_a spr_sr_b
  spr_sr_left` directly through `chipset.`, through a `const am_chipset_t
  *c` alias (`c->`), or by a helper called with `&g_m.chipset`/`&m->chipset`,
  over `tests/` and `releases/*/tests/host`:** `test_denise_quiescence.c`
  **41 lines** (8 direct, 13 via the `c` alias in `format_clock_record` and
  the four quiescence predicates, 20 assertion lines carrying 30
  predicate-helper calls; plus 4 alias reads inside `sample()` itself);
  `test_denise_collisions.c` **35** (direct `clxdat` reads, not through the
  read-and-clear path; two structurally special sites — the hash of the
  IN-PROGRESS buffer `den_line[den_cur]` at `:231`, and the two-instance
  comparison at `:1008–1016` which must sync BOTH instances before
  asserting `same_pixels && clxdat_a != clxdat_b`), `test_denise_playfield.c`
  17, `test_denise_sprites.c` 14, `test_timing_master_clock.c` 1; the other
  suites' `&…chipset` helper calls (serial, audio, copper, DMA) read their
  own engines' state — inspected, excluded.
  Pinned by the model's DDF clamps: a hires line carries at most
  (220 − 24)/4 = **49** plane-1 landings (lores 25), not 57 — the log's 64
  is the next power of two and is not load-bearing (overflow flushes).
- **F-DD7 — Cost model of the mechanism.** Per clock: one branch and a
  counter increment instead of the `den_tick` call; per input write: a
  predicate on the select; per landing: 12 bytes copied into the log; per
  flush: the replay loop. Measured net (forms 1–2): −1.4 % / −2.3 %
  (`MEASURED ON QEMU/M1`) — the price the quiet run pays back sevenfold. `am_chipset_t`
  +840 bytes. No heap.
- **F-DD8 — A72: TO VERIFY, and the arms exist.** Gate 2 attempt 2 showed
  the engine-profile comparator carries an instrumentation bias (10 inactive
  wrap tests per quiet clock on the per-clock arm against ~2–4 per run on the
  deferred arm, on a budget of ≈ 388 cyc/CCK — the Boot 3 percentages are
  contribution-to-run, not %ofCCK — i.e. 0.5–1.4 % in the spike's favour),
  so the reading uses **images without the profile**, reading the ordinary
  boot's repeated model-only busy_real `none` ratios: `kernel8-S2-base.img`
  (main `3e5f10c5`, default configuration, busy_real swap; 518,472 B,
  sha256 `3c6d3c5b1941e274…`) vs `kernel8-S2-spike.img` (research
  `c5449e66`, `-DAM_RESEARCH_DENISE_DEFER`, same; 522,600 B,
  `5eff1e00ea5fcd2c…`) — they differ by the spike alone; median of each
  boot's `none` readings; one A72 unit ≈ 0.8–0.9 % at ~115–125. The profile
  arm `kernel8-S2-spike-arm.img` (`c5449e66`, D6's instrument; 530,076 B,
  `e2511f320e3f786c…`) is optional, for the class picture only. This reading
  arrives with the next target session and gates Gate 3 (ADR-0054 D5:
  ≥ +3.5 %, Francesco's number).

## Dependency analysis / model policy

Genuinely new architecture: **an observation contract** (Denise's work may
run later than its clock, never observably), **a public sync hook**
(`am_chipset_denise_sync`), **re-decided single-site invariants** (check 12;
two helpers), and **new machine state** (the pending run and the load log).
Escalation: Gate 2 → `gate-architecture-review` (Opus); Gate 3 →
`gate-new-mechanism-implementation` (Opus), unless Gate 2 rules otherwise.
