# ADR-0051 — Denise collision detection goes table-driven: a precomputed collision LUT (Q-DN-COST)

- **Status:** **RATIFIED by Francesco, 2026-09-08 ("Ratifico").** Includes his
  one-time recorded exception to ADR-0049 D6 (proceed on the host measurement;
  the target confirms the A72 magnitude and closes D6 — this release only).
  **R0443 Gate 3 opens.** At Gate 5 the review history moves to
  `docs/adr_history.md` and this header is cleaned. Blind Gate 2 (Opus): **PASS WITH CONDITIONS** — 0 BLOCKING,
  4 conditions (C1 reset must rebuild the tables or unprogrammed CLXDAT reads
  $0000 not $0001; C2 test the state machine not just table contents; C3
  eager rebuild + struct-after-`den_hist` for determinism; C4 both `clxcon`
  writers rebuild), 4 minor — **all applied** (`docs/gate2_review_attempt1.md`).
  The mechanism, the factored decomposition and the bit-identical-CLXDAT
  guarantee were verified sound against the source. Amends **ADR-0039** (Denise
  collision detection) in the *implementation* only — the collision semantics and the
  value of CLXDAT at every colour clock are unchanged and bit-identical; the
  annotation records that `den_collide` applies ADR-0039's logic via a
  precomputed table instead of a per-pixel branchy computation.
- **Date:** 2026-09-08.
- **Release:** R0443 (Denise collision LUT). Gate 0 record:
  `releases/R0443_Denise_Collision_LUT/docs/research_gate0.md` — F-CL1…F-CL5.
- **Discharges:** **Q-DN-COST / Lever B** (ADR-0047 D4; ADR-0049 D5/D6) —
  the model-side Denise cost. The host function-profile
  (`research/Host_Function_Profile/findings.md`) located that cost precisely:
  `den_collide` (collision detection) is ~47-50% of the whole model run, on
  both the busy guest and the representative `busy_real`.

## Context

RTF-3's target is busy + output ≥ 1.25×. The presentation-side levers
(R0439-R0442) attacked the ~7% output erosion; the big term is the MODEL, and
within it the profiling campaign found the single concentrated hotspot:
`den_collide` is ~half the entire run (cross-checked against the fully-inlined
`am_chipset_tick`). `den_collide` computes, per display period and in-window
only, `hits = f(code, present)` for the current `clxcon`, then
`clxdat |= hits` — a branchy per-pixel loop (six planes, four sprite groups,
six sprite-pair checks) executed ~135M+ times a run. Because `clxcon` changes
only rarely (reset + register write, `am_chipset.c:1508`), `hits` is a
precomputable function of `(code, present)` — this is the same table technique
R0442 used for colour, applied to collision.

**The D6 target-gate, and Francesco's one-time exception (recorded).**
ADR-0049 D6 kept Q-DN-COST CLOSED TO CODE until `den_tick`'s in-window cost was
re-measured on the representative guest on the TARGET. Francesco granted a
**one-time, recorded exception** (2026-09-08) to let this lever proceed on the
HOST measurement instead of waiting for a target boot, for reasons this ADR
records because they are specific to this lever (F-CL5): the lever's output is
**bit-identical by construction** (it cannot regress, unlike R0439/R0440), its
correctness is **exhaustively provable on host**, and its speed-up is
**measurable on host** — so the target only confirms the A72 magnitude, it is
not a safety gate here. The exception is for THIS release only; D6's discipline
(no model lever on assumption) stands for any future one, and the target
confirmation is still owed (single-session Image B/C).

## Decisions

### D1 — The mechanism: `hits` from a precomputed table, rebuilt on `clxcon` write

`den_collide` keeps its `in_window` guard and its `clxdat |= hits` store, and
replaces the per-pixel computation of `hits` with a lookup. The **factored
form** is chosen (smallest rebuild, ~1 KB, cache-resident):

- `cpf_lut[64]`: `code` → the two playfield-presence bits (`cpf1`,`cpf2`).
  Depends on `clxcon` (ENBP, MVBP); rebuilt eagerly on every `clxcon` change
  (D3). Per-machine (`am_chipset_t`).
- `sp_lut[256]`: `present` → the four sprite-group-presence bits (`sp0..sp3`).
  Depends on `clxcon` (ENSP); rebuilt eagerly on every `clxcon` change (D3).
  Per-machine (`am_chipset_t`).
- `hits_lut[64]`: `(cpf<<4 | sp)` → the 15 CLXDAT bits. **Constant** (pure
  combination logic, `clxcon`-independent) — file-static, built once at init.

Per period, in-window (`code` masked to its 6-bit domain — it is already
`b & 0x3F` at `am_chipset.c:6775`, the mask is defensive and documented, C-M3):
`hits = hits_lut[(cpf_lut[code & 0x3Fu] << 4) | sp_lut[present]]; chipset->clxdat |= hits;`
— replacing the six-plane loop, the four-sprite loop and the six pair checks.
Each `_lut` is **derived at build time from the current den_collide logic**
(the plane/sprite/combination rules of ADR-0039), so the tables are stated
logic precomputed, not a magic blob (§7.2). The `code==0/present==0` fast path
(R0433) is subsumed as `cpf_lut[0]`/`sp_lut[0]`. The three small tables live in
`am_chipset_t` (chipset state, no heap — ADR-0016 C10), or file-static for the
constant one. *(The flat 64×256 = 16,384-entry `clx_hits` table — one lookup,
32 KB, 16,384-entry rebuild — is the rejected simpler alternative, (A) below.)*

### D2 — Bit-identical CLXDAT, proven EXHAUSTIVELY on host

By construction the LUT path yields the same `hits` as the current computation
for every `(code, present, clxcon)` in the collision domain. A new host test
`releases/R0443_Denise_Collision_LUT/tests/host/test_collision_lut.c` proves it
in two parts:

**(i) Table contents — exhaustive equivalence.** The oracle is **the preserved
pre-change `den_collide` computation itself** (retained as a `static` reference
function, NOT a re-typed copy — a hand-copy could carry a transcription error
that silently agrees with a wrong table builder, C-M2). Over the full
cross-product **2^16 `clxcon` × 64 `code` × 256 `present` = 1,073,741,824
(~1.07 billion) cases** the test asserts `lut_hits == oracle_hits`. This is
genuinely exhaustive (the domain is complete: `den_collide` reads all 16
`clxcon` bits — MVBP 0-5, ENBP 6-11, ENSP 12-15 — all 8 `present` bits and 6
`code` bits, verified). It is a one-shot host run of ~tens of seconds (NOT
"seconds"; C-M1 — the count is stated, not the speed asserted); it may run in
full as its own target and a bounded representative subset inside `verify` if
the full sweep is too slow for every `verify`.

**(ii) State machine — the fidelity-critical sequences (Gate 2 C1/C2).** Table
CONTENTS being correct is not enough; the tests must also cover the STATE
around the tables:
- **reset → first in-window period reads CLXDAT = $0001** (obligation 9(ii); the
  C1 trap — eager rebuild at reset makes it pass, and this test proves it);
- **a `clxcon` write followed by an in-window period in the same tick reads the
  REBUILT table** (C2 — trivially satisfied by eager rebuild, and asserted so a
  future regression to lazy rebuild is caught).

The existing `test_denise_collisions.c` continues to guard the model
end-to-end, and the frozen goldens (which record the PUBLISHED contract
including `clxdat`, not a raw struct dump — `test_denise_quiescence.c:470`) stay
bit-identical. Because CLXDAT is recomputed every period (no batching, no
lookahead), a mid-line CPU read of $00E stays exact.

### D3 — EAGER rebuild on every `clxcon` write AND at reset (Gate 2 C1/C2/C3/C4)

The two `clxcon`-dependent tables (`cpf_lut` 64, `sp_lut` 256 — 320 entries)
are rebuilt **eagerly, in place, at every point `clxcon` changes**: the
register-write path (`am_chipset.c:1508`, reachable by both CPU and Copper —
CLXCON is Copper-writable, ADR-0039 D2) AND **reset** (`am_chipset.c:876`,
`clxcon = 0`). No dirty flag, no lazy rebuild. This is chosen over the lazy
scheme for three reasons the blind Gate 2 surfaced:

- **Fidelity (C1):** reset must leave the tables consistent with `clxcon = 0`,
  or an unprogrammed machine would read **CLXDAT = $0000** instead of the
  ratified **$0001** ("unprogrammed CLXDAT reads $0001", ADR-0039 D5 obligation
  9(ii)). Rebuilding at reset guarantees it; a dirty-clear-at-reset scheme
  would silently break it.
- **No ordering hazard (C2):** eager rebuild means the tables are ALWAYS
  current, so a `clxcon` write followed by an in-window period in the SAME tick
  reads the rebuilt table with no top-of-function dirty check to get wrong.
- **Determinism / architectural correctness (C3, §7.3 above performance):**
  the tables become a **pure deterministic function of `clxcon`**, carrying no
  execution history — so they sit cleanly inside the cross-instance
  whole-chipset determinism `memcmp` (`test_timing_master_clock.c:212`;
  obligation 9(iii)) with no lazy-cache wrinkle.

The cost is affordable even in the pathological case: a per-line `clxcon`
rewriter rebuilds 320 entries × ~313 lines × ~50 fields/s ≈ 5M entries/s,
negligible against 134.78M CCK/run; the common case (clxcon set once) rebuilds
320 entries once. A No-Magic invariant (comment + a single rebuild helper both
writers call) locks it: `clxcon` is written ONLY via paths that rebuild, so a
future direct assignment cannot silently bypass the rebuild (C4).

### D4 — Acceptance (host-first, target confirms magnitude)

**Host, before any target boot:** (a) `test_collision_lut` PASSES exhaustively
(CLXDAT bit-identical); (b) `verify` green with the model suites unchanged
(`test_denise_collisions` included); (c) the golden run is bit-identical
(`busy68k.golden`, 134,784,170 CCK — CLXDAT is part of the machine state the
golden fixes); (d) host gprof shows `den_collide`'s self-time collapse from
~50% toward the load+OR floor, and the busy-guest ratio improves — the
projected ~1.6-2.0× model speed-up (ESTIMATED; `research/Host_Function_Profile`)
becomes a measured host number. **Failure branch:** if the host equivalence is
not exact, the release does NOT ship (the tables are wrong — a Gate-3 defect to
fix, not to relax); if the host gprof shows no win, the restructure is recorded
and not shipped (den_collide's cost was call-frequency, not the branchy body —
a different finding). **Target (single-session Image B/C):** confirms the A72
magnitude and yields the busy_real numbers D6 owed; it is the last step, not a
blocker for the host work.

### D5 — Bounds

`src/machine/am_chipset.c` (`den_collide` becomes table-driven; a single
rebuild helper for `cpf_lut`/`sp_lut` called from BOTH `clxcon` writers — the
register path `:1508` and reset `:876`; the constant `hits_lut` built at init),
`include/aminds/am_chipset.h` (the two per-machine tables `cpf_lut`/`sp_lut`
declared **AFTER `den_hist`** — as ADR-0039 D1 placed `clxcon`/`clxdat`
(`am_chipset.h:2614-2616`) — so the prefix determinism `memcmp` up to
`offsetof(…, den_hist)` (obligation 9(i)) is preserved; the tables are a pure
function of `clxcon` so the cross-instance whole-chipset `memcmp` (obligation
9(iii), `test_timing_master_clock.c:212`) stays byte-identical across two
same-script machines). The struct grows: **sweep and update EVERY
`sizeof(am_machine_t)` site** (the `_Static_assert` at `main.c:134`, the prose
figure in `mmu.h`, and the reference at `am_chipset.h:2589` — blast-radius
rule, M4), each read off the failing build, per R0398's rule. A new host test
under the release's `tests/host/`, `docs/adr/0039` (implementation annotation),
the release folder, the state file. **No change to the CPU, the bus, the other
Denise functions, the display path, or the collision SEMANTICS.** The DENCOL
PMU slot (already added) is used, not changed.

## Alternatives considered and rejected

- **(A) The flat 16,384-entry `clx_hits[code<<8|present]` table** — one lookup
  per pixel, but 32 KB and a 16,384-entry rebuild on every `clxcon` write. The
  factored form is <1 KB, cheaper to rebuild, and one extra dependent load; on
  cache grounds the small tables win and the rebuild guard matters more.
  Rejected in favour of the factored form (kept as the fallback if a dependent
  double-load measures worse than a single 32 KB-table load on the A72 — a
  Gate-3/target detail).
- **(B) Skip collision when CLXDAT is "not read"** — collisions accumulate
  CONTINUOUSLY on real hardware regardless of reads, so skipping needs
  frame-lookahead the model does not have; a fidelity risk. Rejected — the LUT
  makes the EXACT computation cheap instead of skipping it.
- **(C) Batch collision per line** — breaks a mid-line CPU read of CLXDAT
  (which must be exact up to that pixel). Rejected; the LUT stays per-pixel.
- **(D) Wait for the target before any code (strict D6)** — Francesco's
  one-time exception lifts this, justified by F-CL5 (exact, host-provable,
  host-measurable, cannot regress). Recorded, not the chosen path for this
  release.

## Consequences

- Denise collision detection becomes table-driven; CLXDAT is bit-identical
  every colour clock; the model's single largest compute term collapses toward
  a load+OR. Projected busy-machine speed-up ~1.6-2.0× (ESTIMATED, host gprof
  will measure it; A72 TO VERIFY) — RTF-3's margin widens well past 1.25×.
- `am_chipset_t` grows by the small tables (recorded; no heap). The shipped
  kernel is not byte-identical (the model changed) — record its new size/sha.
- ADR-0039's implementation is annotated in place and dated; its decisions and
  conventions are untouched.
- Q-DN-COST (Lever B) is discharged; the §4.5.1 ladder (ADR-0049 D7) is not
  reached (busy + output projected well above 1.25×).

## Future implications

- The same technique applies to any other per-pixel Denise function found hot
  (none is, per the profile — collision was the concentrated term).
- The target confirmation (single-session Image B/C) closes the D6 obligation
  and validates the A72 magnitude; if the A72 shows a much smaller collision
  share than the host, the win is smaller but the change still ships (exact,
  non-regressing).
