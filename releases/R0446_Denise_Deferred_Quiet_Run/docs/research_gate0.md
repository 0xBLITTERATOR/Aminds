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
  `hpos == 0` after the chipset tick (`am_bus.c:135-148`) through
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
  Every register above is written **only through `am_chipset_custom_write`**
  (CPU, Copper MOVE via `cop_execute`, sprite DMA via `spr_deliver` — the
  writer sweep found custom_write, reset and `den_sprites` (converters,
  Denise-internal) as the only writers of sprite state) or by **the plane-1
  landing in `bpl_tick`** (`den_load`). So the complete set of instants at
  which a Denise input changes is: a custom write to one of those selects, a
  landing, reset.
- **F-DD3 — Exactness of deferral (findings §9; the oracle).** If no Denise
  input changes between a colour clock and its replay, `den_tick` replayed
  later computes exactly what it would have computed at its clock — it is a
  function of its own state, the inputs above and (hpos, vpos). Flushing the
  pending run at every input change (F-DD2), at every observation (F-DD1)
  and at the line boundary makes that condition hold by construction. The
  measurement oracle `research/Denise_Cost/tools/denise_trace.c` (every
  published line hashed; CLXDAT read-and-clear + a hash of the whole Denise
  and converter state every 997 steps) is **IDENTICAL** between the deferred
  and the per-clock engine on busy_real, busy and rulez (8M steps each,
  176,675 lines, 8,024 samples). The landing is logged rather than flushed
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
  rulez +43 %**, exact, every run separated. Coverage 36.8 % / 41.9 % / 100 %
  of clocks. Both flags are constant across a run: `den_pf_quiet` is cleared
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
  log's per-landing entries*; check 15 (flag clear/set sites) — *unchanged*;
  check 16 (R0445: shift-register writers) — *`den_load_words` joins
  `den_load` as a writer: the check's writer list gains it (both are the
  load; state why)*; `sizeof(am_machine_t)` (`main.c:140`, `mmu.h`) —
  *+840 bytes (the load log): 1,320,176; sweep*; the cross-instance memcmp
  (`test_timing_master_clock.c`) — *holds: pending state is a deterministic
  function of the input trajectory*. Suites that read Denise state directly
  and will need the sync hook before observing (sweep): `test_denise_playfield.c`
  (18 sites), `test_denise_sprites.c` (13), `test_denise_collisions.c` (6),
  `test_timing_master_clock.c` (1), `test_denise_quiescence.c` (the record).
- **F-DD7 — Cost model of the mechanism.** Per clock: one branch and a
  counter increment instead of the `den_tick` call; per input write: a
  predicate on the select; per landing: 12 bytes copied into the log; per
  flush: the replay loop. Measured net (forms 1–2): −1.4 % / −2.3 % on the
  host — the price the quiet run pays back sevenfold. `am_chipset_t`
  +840 bytes. No heap.
- **F-DD8 — A72: TO VERIFY, and the arm exists.** `kernel8-S2-spike-arm.img`
  (research `58067ba0`, `-DAMINDS_ENGINE_PROFILE=ON -DAM_RESEARCH_DENISE_DEFER`,
  busy_real; 530,220 b, sha `769fbcf0…`) against the staged
  `kernel8-E-r0445-arm.img` (its base): per-run `ratio=` and `chip:all` net
  cyc/CCK comparable; the `den` slot not. This reading arrives with the next
  target session and gates Gate 3 (ADR-0054 D5).

## Dependency analysis / model policy

Genuinely new architecture: **an observation contract** (Denise's work may
run later than its clock, never observably), **a public sync hook**
(`am_chipset_denise_sync`), **re-decided single-site invariants** (check 12;
two helpers), and **new machine state** (the pending run and the load log).
Escalation: Gate 2 → `gate-architecture-review` (Opus); Gate 3 →
`gate-new-mechanism-implementation` (Opus), unless Gate 2 rules otherwise.
