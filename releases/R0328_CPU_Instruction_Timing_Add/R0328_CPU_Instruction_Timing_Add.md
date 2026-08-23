# Release R0328
## CPU Instruction Timing — Data Batch B2 (ADD / ADDA)

**Release ID:** R0328
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(`AM_MACHINE_VIDEO_STANDARD`, provisional). Not load-bearing for this
Release, as at R0327.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — fourth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0328 is the second data-rollout batch under ADR-0014: batch B2,
attaching Table 8-4's single "ADD/ADDA" row — composed with Table 8-1's
Effective Address Calculation Times, per Section 8's own "+" rule — to
the 77 ADD.B/W/L and ADDA.W/L dispatch rows R0326's proof set left
un-attached (`ADD.W (An),Dn` was already attached at R0326). No new
mechanism, no new CPU state, no ADR.

**Scoping note.** Table 8-4 as a whole covers nine mnemonics (ADD/ADDA,
AND, CMP/CMPA, EOR, OR, SUB/SUBA) across 343 dispatch rows — too large
for one Release under Roadmap Sec 10 (one concept, human-scale
increments). This Release's own Gate 0 scoped it down to ADD/ADDA alone
(78 rows, sharing Table 8-4's single combined row), leaving SUB/SUBA,
AND/OR/EOR, and CMP/CMPA as separate, later batches — see Section 15.

---

# 2. Architectural Rationale

None new. Every mechanism this Release exercises — publication at the
point of last knowledge, the `kind` classification, the row-gate
discipline, the `--wrap` cross-check — is ADR-0014's, reused verbatim.
The one genuine interpretive question this batch resolved — Table 8-4's
own `**` footnote ("the base time of six clock periods is increased to
eight if the effective address mode is register direct or immediate
(effective address time should also be added)") — is a **transcription
question**, not an architectural one: does the bumped base still get
Table 8-1's own effective-address time added on top? Resolved
affirmatively, three independent ways (Section 9), with the strongest
being direct inspection of the actual handler code: `handle_add_l_imm_dn`
performs exactly 3 real bus-cycle reads (opcode fetch + one
`am_memory_read32`, counted as two per ADR-0013 3(a)), matching
`bumped-base(1 read) + immediate-EA(2 reads) = 3` exactly — the
alternative reading (bump replaces the EA addition) would predict only
1 read, which the handler demonstrably does not do.

---

# 3. Engineering Goal

Attach real, triple-verified `n(r/w)` data to all 77 un-migrated
ADD.B/W/L and ADDA.W/L dispatch rows, flip their row gates, and prove
both that the composed data matches Table 8-4+8-1 and that the
handlers' actual bus cycles match what is published — zero diff outside
`src/machine/am_cpu.c` and the test tree.

---

# 4. Scope

### Included

- 77 `static const am_cpu_timing_cell_t` constants, each a Table 8-4
  base cell + Table 8-1 effective-address cell, cited in a comment
- 77 `timing_publish_cell(...)` calls at the point-of-last-knowledge
  position
- 77 row-gate flips (`0u → 1u`)
- New suite `tests/machine/test_cpu_timing_add.c`: all 77 forms,
  independently transcribed and, for the two `**`-bump-triggering
  cases, cross-checked against the actual handler access pattern
- A 26-form representative extension of `test_cpu_timing_access_count.c`
  (`test_match_rows_b2`), explicitly including both `**`-bump trigger
  cases (Dn,Dn and #imm,Dn) at every size, proving actual bus cycles
  equal published values

### Excluded

- SUB/SUBA (same Table 8-4 values as ADD/ADDA by coincidence of the
  table's own printed data, but a separate mnemonic and a separate
  batch — see Section 15)
- AND/OR/EOR, CMP/CMPA — different Table 8-4 rows, later batches
- Any addressing mode this codebase does not implement for ADD/ADDA
  (none found un-implemented within this batch's own scope)
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`; nothing is charged
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Tables 8-1 and 8-4.

---

# 6. Inputs

- M68000 User's Manual, Table 8-4's "ADD/ADDA" row and Table 8-1 in
  full, as transcribed in
  `releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md`,
  finding F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).

---

# 7. Outputs

- 77 forms publishing real, triple-verified `EXACT` timing data.
- 206 new checks across the two new/extended suites (154 exposure +
  52 cross-check).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`, and
  the test tree.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_add.c             (NEW FILE — 77-form exposure suite)
    test_cpu_timing_access_count.c    (extended — test_match_rows_b2, 26 forms)

src/machine/
    am_cpu.c    (77 constants, 77 publish calls, 77 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_add executable + verify wiring)

releases/R0328_CPU_Instruction_Timing_Add/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list. `am_memory.*`,
`am_timing.*`, `am_machine.*`, `am_chipset.*`, `am_status.h`,
`src/hal/**`, `src/bootstrap/**`, `tests/README.md`, both `tests/*.sh`
scripts, `test_cpu_timing_move.c`, `test_cpu_timing_exposure.c`, and
every other test file are unmodified.

---

# 9. Acceptance Criteria

R0328 is complete when:

- all 77 forms publish `kind == EXACT` with the correct composed
  `n(r/w)`, verified three independent ways: (1) a hand-typed
  transcription of Tables 8-1/8-4 applying the `**` bump rule; (2) a
  separate regex parse of the same markdown source, run independently,
  applying the same rule via separately-written code; (3) direct
  inspection of `handle_add_l_dn_dn` (performs exactly 1 read — the
  opcode fetch only, matching the bumped base's own `r=1` with no EA
  contribution from a register-direct operand) and `handle_add_l_imm_dn`
  (performs exactly 3 reads — fetch plus one `am_memory_read32`,
  matching bumped-base-plus-immediate-EA `r=3` exactly);
- the 26-form access-count cross-check confirms actual bus cycles equal
  published `r`/`w`, explicitly including both `**`-trigger cases (Dn,Dn
  and #imm,Dn) at all three sizes;
- no divergence between actual and documented access counts is found
  for any ADD/ADDA form, stated explicitly (same reasoning as B1: no
  prefetch-sensitive branching, no STOP-like defect);
- all pre-existing suites pass unchanged (19,602 checks before this
  Release; 19,808 after — the difference is exactly this Release's own
  206 new checks: 154 exposure + 52 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty, including
  `include/aminds/am_cpu.h`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 206, all passing. Given
`ADD.L #imm,D1` executed with any immediate value, `cpu.
last_instruction_timing` now reads `{ EXACT, 16, 3, 0 }` — Table 8-4's
bumped Long base `(8,1,0)` plus Table 8-1's immediate-Long EA
`(8,2,0)` — where before this Release it read `{ UNAVAILABLE, 0, 0, 0 }`.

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

- **Gate 0 — Release Planning** (Sonnet). Surveyed the actual dispatch
  rows for all nine Table 8-4 mnemonics (343 rows total) and scoped
  this Release down to ADD/ADDA alone (78 rows, sharing one printed
  table row) — too large to do all nine in one Release under Roadmap
  Sec 10. No new architecture, no new CPU state (`am_cpu.h` untouched);
  not escalated (Gate Model Policy rule 11).
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_add_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run, for the same
  reason as R0327 — ADR-0014's own Gate 2 already reviewed and approved
  the mechanism this batch exercises unchanged, and this Release's own
  Gate 0 found nothing new to escalate.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first. A genuine test-authoring bug was found and
  fixed during this Gate — see Section 9's third verification method
  and `host/validation_report_template.md` for the full account: the
  first-draft test file reused MOVE's own field-position convention
  (source/destination swap opposite sides of the opcode), which does
  not hold for ADD's own encoding (the register operand is always at
  bits 11-9, never swapped); caught by 12 first-run failures before any
  check was reported passing, fixed, and disclosed.
- **Gate 4 — Dual-Layer Validation** (Sonnet; Host-Side; Target N/A):
  full regression re-run independently in a clean out-of-tree build.
- **Gate 5 — Release Freeze** (Sonnet).

---

# 13. Freeze Conditions

As every prior Release.

---

# 14. Out of Scope

Everything in Section 4's Excluded list.

---

# 15. Next Release

**Batch B3 — SUB/SUBA (Table 8-4's own separate "SUB" row).** Its
printed values are identical to ADD/ADDA's (same base cells, same `**`
rule), so the composition mechanism is already proven; the batch is
mechanically the same shape as this one with a different mnemonic
prefix, still its own Release under Roadmap Sec 10's "one concept"
reading (SUB is architecturally distinct from ADD even where its timing
data coincides). After B3: AND/OR/EOR (a genuinely different Table 8-4
row shape, with EOR's own `***` "only available effective address mode
is data register direct" restriction to verify against the actual
handler set), then CMP/CMPA (no write direction at all — Table 8-4's
own "—" for `op Dn,<M>`).

---

# 16. Release Directory Structure

```
releases/
└── R0328_CPU_Instruction_Timing_Add/
    ├── R0328_CPU_Instruction_Timing_Add.md
    ├── specs/
    │   ├── instruction_timing_add_semantics.md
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
