# Release R0327
## CPU Instruction Timing — Data Batch B1 (MOVE / MOVEA)

**Release ID:** R0327
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(`AM_MACHINE_VIDEO_STANDARD`, provisional). Video standard is not
load-bearing for this Release: instruction timing data is independent
of it (ADR-0013 Decision 1).
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — third Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0327 is the first Release of the data-rollout campaign ADR-0014 (R0326)
scheduled: batch B1, attaching the M68000 User's Manual's Tables 8-2
("Move Byte and Word") and 8-3 ("Move Long") — the complete MOVE.B/W/L
and MOVEA.W/L addressing-mode matrices — to the 76 dispatch rows R0326's
own proof set left un-attached (`MOVE.L Dn,(An)` and `MOVE.W (An),Dn`
were already attached at R0326 and are not repeated). No mechanism,
CPU state, or ADR is introduced: this Release is pure data, exercising
the contract ADR-0014 already fixed.

---

# 2. Architectural Rationale

None new. R0327 makes zero decisions that ADR-0014 has not already made:
the publication mechanism, the `kind` classification, the row-gate
discipline, and the `--wrap` cross-check are all reused verbatim. Every
one of the 76 forms attached here is `EXACT` — no convention, no
maximum, no divergence from the documented cell was found (see Section
9 and `specs/accuracy_classification.md`).

---

# 3. Engineering Goal

Attach real, independently-transcribed `n(r/w)` data to all 76
un-migrated MOVE.B/W/L and MOVEA.W/L dispatch rows, flip their row
gates, and prove both that the published data matches the printed
tables and that the handlers' actual bus cycles match what is
published — with zero diff outside `src/machine/am_cpu.c` and the test
tree.

---

# 4. Scope

### Included

- 76 `static const am_cpu_timing_cell_t` constants (one per printed
  table cell), each citing its table, row and column in a comment
- 76 `timing_publish_cell(...)` calls, one per handler, placed
  immediately before that handler's own `return AM_OK;` — the same
  point-of-last-knowledge placement ADR-0014 established
- 76 row-gate flips (`0u → 1u`) in `k_opcode_table`
- New suite `tests/machine/test_cpu_timing_move.c`: all 76 forms,
  independently transcribed (a second, machine-parsed pass of the same
  markdown table found zero disagreements against the hand-typed values
  used for implementation before either was written into code)
- A 21-form representative extension of R0326's own
  `test_cpu_timing_access_count.c` (`test_match_rows_b1`), one instance
  per addressing-mode family, proving actual bus cycles equal published
  values via the same `--wrap` instrument
- One disclosed correction to R0326's own frozen
  `test_cpu_timing_exposure.c`: its "un-attached trapped form" example
  used `MOVE.L (An),Dn`, which this batch now attaches; the example
  form is changed to `CLR.W (An)` (Table 8-6, batch B4, still gated 0),
  with the reason recorded in the test file itself (Section 9)

### Excluded

- Any addressing mode or size this codebase does not already implement
  (e.g. MOVE `An` direct as a source with a non-`An` destination — no
  such handler exists in this codebase; nothing to attach)
- The flagged `(d16,PC)→(xxx).L` transcription cell (F-10) — not
  exercised by any of the 76 forms (PC-relative sources in this
  codebase only ever target `Dn`), so it remains quarantined, untouched
- MOVEM, MOVEP, MOVE to/from CCR/SR/USP, MOVEQ — different Section 8
  tables, later batches (B6/B7)
- Any change to `am_cpu.h`, `am_cpu_opcode_entry_t`'s shape, or the
  publication mechanism itself — all frozen by ADR-0014
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`; nothing is charged
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326) — the publication mechanism, the `kind`
classification, the row-gate discipline, and the `--wrap` cross-check,
all reused unchanged. R0325's Research record, finding F-10 — the
already-transcribed source of Tables 8-2/8-3.

---

# 6. Inputs

- M68000 User's Manual, Tables 8-2 and 8-3, as transcribed in
  `releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md`,
  finding F-10 — the sole source of every constant in this Release.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted) — the
  binding mechanism this Release attaches data against, unmodified.
- `MACHINE_TIMING_MILESTONE_STATE.md`'s own description of batch B1's
  intended shape.

---

# 7. Outputs

- 76 forms publishing real, verified `EXACT` timing data.
- A double-entry-verified test suite (194 checks across the two new/
  extended suites: 152 exposure checks for the 76 forms, 42
  cross-check checks for the 21-form representative sample).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`, and
  the test tree.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_move.c            (NEW FILE — 76-form exposure suite)
    test_cpu_timing_access_count.c    (extended — test_match_rows_b1, 21 forms)
    test_cpu_timing_exposure.c        (one example-form correction, disclosed)

src/machine/
    am_cpu.c    (76 constants, 76 publish calls, 76 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_move executable + verify wiring)

releases/R0327_CPU_Instruction_Timing_Move/   (this folder)
```

`include/aminds/am_cpu.h` is explicitly NOT in this list — this batch
adds no type, no field, no declaration; only `am_cpu.c`'s existing
constants/handlers/table gain content. `am_memory.*`, `am_timing.*`,
`am_machine.*`, `am_chipset.*`, `am_status.h`, `src/hal/**`,
`src/bootstrap/**`, `tests/README.md`, both `tests/*.sh` scripts, and
every test file this batch does not name above are unmodified.

---

# 9. Acceptance Criteria

R0327 is complete when:

- all 76 forms publish `kind == EXACT` with the exact documented
  `n(r/w)`, verified by two independently-derived transcriptions of
  Tables 8-2/8-3 agreeing with each other and with the implementation
  before any of the three were compared;
- the 21-form access-count cross-check (`--wrap`-instrumented) confirms
  actual bus cycles equal the published `r`/`w` for a representative
  sample spanning every addressing-mode family in both directions
  where the family has one, plus MOVEA;
- no divergence between actual and documented access counts is found
  for any MOVE/MOVEA form (unlike STOP or the flow-control forms, MOVE
  has no prefetch-sensitive branching and completes in a single
  instruction shape) — stated explicitly, not left implicit;
- R0326's own frozen `test_cpu_timing_exposure.c` continues to pass,
  with its one disclosed, necessary correction (Section 4) applied and
  explained in the test file itself;
- all pre-existing suites pass unchanged (19,408 checks before this
  Release; 19,602 after — the difference is exactly this Release's own
  194 new checks: 152 exposure + 42 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty, including
  `include/aminds/am_cpu.h`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 194, all passing. Given
`MOVE.B (A0),D1` with `A0` pointing at any valid even address, executing
it now leaves `cpu.last_instruction_timing == { EXACT, 8, 2, 0 }` —
Table 8-2's row `(An)`, column `Dn` — where before this Release it left
`{ UNAVAILABLE, 0, 0, 0 }`.

---

# 11. Validation

- **Host-Side Automated Validation:** the two suites of Section 9, the
  full regression, and the static allocation check — see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). No new architecture, no new
  CPU state (`am_cpu.h` is untouched) — an ordinary, proven-pattern
  data batch under ADR-0014's already-Accepted contract. Not escalated
  (Gate Model Policy rule 11's Sonnet default; the design-phase Fable
  override does not apply — no research or design work is involved).
  Scope: exactly the 76 rows of Tables 8-2/8-3 not already attached by
  R0326.
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_move_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run. ADR-0014's own
  Gate 2 (three independent Fable reviews at R0326) already reviewed
  and approved the mechanism this batch exercises; the Gate Model
  Policy reserves `gate-architecture-review` for releases Gate 0 flags
  as introducing genuinely new architecture, which this Release does
  not. Recorded here as the reasoned "no Gate 2" this project requires
  rather than a silent skip.
- **Gate 3 — Implementation Readiness** (Sonnet, main session — the
  Gate Model Policy's ordinary case for a proven-pattern release stays
  off the escalation subagents): acceptance tests first (both new
  suites written and run before the implementation existed), then the
  mechanical attachment.
- **Gate 4 — Dual-Layer Validation** (Sonnet; Host-Side; Target N/A):
  full regression re-run independently by the orchestrating session in
  a clean out-of-tree build directory.
- **Gate 5 — Release Freeze** (Sonnet).

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed,
then pushed per the standing upload schedule.

---

# 14. Out of Scope

Everything in Section 4's Excluded list. Restated: no new mechanism, no
new CPU state, no ADR, no wiring, no bus/arbiter work, no bare-metal
work. The flagged `(d16,PC)→(xxx).L` cell remains quarantined,
untouched, unexercised.

---

# 15. Next Release

**Batch B2 — Table 8-4** (ADD/ADDA/AND/CMP/CMPA/EOR/OR/SUB/SUBA,
Manifest's own "op ⟨ea⟩,Dn / op ⟨ea⟩,An / op Dn,⟨M⟩" shape) with the
shared Table 8-1 effective-address constant table extended to the
addressing modes this batch's own forms need. Its own Gate 0 may split
arithmetic from logic if the row count warrants it
(`MACHINE_TIMING_MILESTONE_STATE.md`'s campaign table). Model policy
unchanged: ordinary, sequential, Sonnet throughout, unless its own Gate
0 finds otherwise.

---

# 16. Release Directory Structure

```
releases/
└── R0327_CPU_Instruction_Timing_Move/
    ├── R0327_CPU_Instruction_Timing_Move.md
    ├── specs/
    │   ├── instruction_timing_move_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/
    │   └── README.md
    ├── host/
    │   └── validation_report_template.md
    ├── target/
    │   └── NOT_APPLICABLE.md
    ├── docs/
    │   └── README.md
    └── src/
        └── README.md
```
