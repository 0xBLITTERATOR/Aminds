# Release R0332
## CPU Instruction Timing — Data Batch B6 (CMP/CMPA)

**Release ID:** R0332
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — eighth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0332 is the sixth data-rollout batch under ADR-0014: batch B6,
attaching Table 8-4's "CMP/CMPA" row to all 57 CMP.B/W/L and CMPA.W/L
dispatch rows. Named as the next batch in R0331's own Section 15. No
new mechanism, no new CPU state, no ADR.

---

# 2. Architectural Rationale

Table 8-4's CMP/CMPA row differs from every mnemonic this campaign has
attached so far in one respect: its Long line carries **no `**` bump
marker at all**. ADD/SUB/AND/OR's own Long rows print `6(1/0)+**`,
meaning the base of 6 is increased to 8 when the effective address is
register-direct or immediate; CMP/CMPA's own Long row prints plain
`6(1/0)+` for both the `op<ea>,An` and `op<ea>,Dn` columns — the same
base whether the effective address is a real memory access or a bare
register. This Release's own Gate 0 did not treat the marker's absence
as sufficient on its own: it re-read the transcribed table text
directly (`releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md`,
finding F-10) to confirm no `**` appears on the CMP/CMPA row, and then
inspected `handle_cmp_l_dn_dn`, `handle_cmpa_l_an`, and `handle_cmpa_l_dn`
directly: none contains any conditional branch on addressing mode, any
"if register-direct" special case, or any deviation from the plain
"read both operands, compute flags" shape common to every CMP/CMPA
handler. The "no bump" reading was therefore confirmed two ways —
against the primary source text and against the actual handler code —
before a single constant was written, the same discipline R0328/B2
established for the opposite case (where a bump genuinely does apply).

CMP also carries a **pre-existing addressing-mode gap**, unrelated to
this batch: there is no `An` (address register direct) source dispatch
row for CMP at any size — only CMPA (`CMP <ea>,An`, which is a distinct
opcode) covers comparisons against an address register's own value.
This was confirmed by an exhaustive `grep` across every `handle_cmp_*`
handler name: all 33 CMP handlers (11 addressing modes × 3 sizes) are
present and none is named `*_an_dn`. This is a dispatch-table gap, not
a timing-data gap — the same treatment R0330 gave AND's own
pre-existing Byte/Word `pcdi` gap — and is out of scope to fix here
(Smallest Correct Change, Manifest Sec 6.5).

CMP/CMPA's own register field convention (the destination register —
Dn for CMP, An for CMPA — always at bits 11-9; the effective address's
own register, when the mode needs one, always at bits 2-0) was
confirmed directly against `handle_cmp_b_ai_dn` and `handle_cmpa_w_dn`
before this Release's test suites were written, matching
ADD/SUB/AND/OR's own convention rather than MOVE's field-swapping one
or EOR's role-reversed one — re-verified fresh per this campaign's own
standing discipline since R0328/B2's opcode-encoding bug, not
extrapolated from the previous batch.

---

# 3. Engineering Goal

Attach real, doubly-verified `n(r/w)` data to all 57 CMP.B/W/L and
CMPA.W/L dispatch rows, flip their row gates, and prove both that the
composed data matches Table 8-4 and that a representative sample of
the handlers' actual bus cycles — covering every addressing mode at
least once for both mnemonics, and every register-direct self case at
every applicable size (the batch's own crux claim) — match what is
published.

---

# 4. Scope

### Included

- 57 `static const am_cpu_timing_cell_t` constants: 33 CMP
  (`op<ea>,Dn` base + Table 8-1 EA, at B/W/L) and 24 CMPA (`op<ea>,An`
  base + Table 8-1 EA, at W/L)
- 57 `timing_publish_cell(...)` calls, 57 row-gate flips
- New suite `tests/machine/test_cpu_timing_cmp.c`: all 57 forms
  (114 checks)
- A representative-sample extension of
  `test_cpu_timing_access_count.c` (`test_match_rows_b6`), 28 forms
  (56 checks) — every addressing mode covered at least once for both
  CMP and CMPA, plus every register-direct self case (`CMP Dn,Dn` at
  B/W/L; `CMPA Dn,An` and `CMPA An,An` at W/L) exhaustively, since
  those seven forms are the batch's own crux claim

### Excluded

- CMPI (Table 8-5, immediate instructions) and CMPM (Table 8-11,
  multiprecision) — different tables entirely, later batches
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Raspberry Pi 4 / bare-metal target work
- Fixing CMP's own pre-existing "no An source" addressing-mode gap —
  out of scope for a data-rollout batch (Smallest Correct Change)

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Table 8-4's CMP/CMPA row and Table 8-1. R0328's own `ea_dn`
composition mechanism and opcode-encoding convention, reused directly
(CMP/CMPA's own `op<ea>,Dn`/`op<ea>,An` shape is structurally the same
family as ADD's own `op<ea>,Dn` column, without a write-direction
column at all).

---

# 6. Inputs

- M68000 User's Manual, Table 8-4's "CMP/CMPA" row and Table 8-1 in
  full, transcribed in F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).
- `handle_cmp_l_dn_dn`, `handle_cmpa_l_an`, `handle_cmpa_l_dn`,
  `handle_cmp_b_ai_dn`, `handle_cmpa_w_dn`'s own actual source code —
  the primary evidence this Release's own "no bump" claim and register
  field convention were confirmed against.

---

# 7. Outputs

- 57 forms publishing real, doubly-verified `EXACT` timing data — CMP
  and CMPA reach 100% timing-data coverage of their own existing
  dispatch-table surface (CMP's pre-existing "no An source" gap is
  unaffected, same treatment as AND's own B/W `pcdi` gap at R0330).
- 170 new checks across the two new/extended suites (114 exposure +
  56 cross-check).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`,
  and the test tree.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_cmp.c              (NEW FILE — 57-form exposure suite)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b6, 28-form sample)

src/machine/
    am_cpu.c    (57 constants, 57 publish calls, 57 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_cmp executable + verify wiring)

releases/R0332_CPU_Instruction_Timing_Cmp/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 9. Acceptance Criteria

R0332 is complete when:

- all 57 forms publish `kind == EXACT` with the correct `n(r/w)`,
  verified: (1) two independently-implemented computation paths over
  Table 8-4's CMP/CMPA row and Table 8-1 (a hand-typed Python dict and
  a separate regex-parsed transcription), zero disagreement across all
  57 cells; (2) direct inspection of `handle_cmp_l_dn_dn`,
  `handle_cmpa_l_an`, and `handle_cmpa_l_dn` confirming no
  register-direct-specific cost adjustment exists in the code, matching
  the absence of a `**` marker on the printed table row;
- the opcode-encoding convention (destination register always at bits
  11-9, effective address's own register always at bits 2-0) is
  confirmed against real CMP/CMPA handler code before the test suites
  are written;
- the access-count cross-check covers every CMP and CMPA addressing
  mode at least once, and covers **every register-direct self case
  exhaustively** at every applicable size (`CMP Dn,Dn` at B/W/L,
  `CMPA Dn,An` and `CMPA An,An` at W/L) — the seven forms that carry
  this batch's own crux claim;
- all pre-existing suites pass unchanged (20,408 checks before this
  Release; 20,578 after — the difference is exactly 170 new checks:
  114 exposure + 56 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty, including
  `include/aminds/am_cpu.h`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 170, all passing. Given
`CMP.L D1,D1` executed, `cpu.last_instruction_timing` now reads
`{ EXACT, 6, 1, 0 }` — the plain, unbumped base with zero memory
access — where before this Release it read
`{ UNAVAILABLE, 0, 0, 0 }`. CMP and CMPA now reach 100% timing-data
coverage of their own existing dispatch-table surface, the fourth
mnemonic family (after MOVE/MOVEA, SUB/SUBA, and EOR) to do so.

---

# 11. Validation

- **Host-Side Automated Validation:** the two suites of Section 9, the
  full regression, and the static allocation check — see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). Verified 57 CMP/CMPA handlers
  exist (33 CMP, no `An`-source rows at any size — a pre-existing gap,
  not this batch's concern; 24 CMPA, full 12-mode coverage at W/L),
  all gated 0, all structurally uniform. Confirmed the "no `**` bump"
  reading against both the primary source text and real handler code
  before writing any spec text or constant — the central act of this
  Gate, following R0331's own recommendation to verify rather than
  assume. No new architecture, no new CPU state; not escalated.
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_cmp_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run, same reasoning
  as R0327-R0331 — this is a data-attachment question resolved by
  primary-source and code inspection, not an architectural one.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first. Both suites passed on their first run —
  114/114 and 56/56.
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

**Batch B7** — the remaining Section 8 tables not yet attached: Table
8-5 (immediate instructions — ADDI, ANDI, CMPI, EORI, ORI, SUBI, plus
ADDQ/SUBQ), Table 8-6 (single-operand — CLR, NEG, NEGX, NOT, TAS, TST),
Table 8-7/8 (shifts/rotates and bit manipulation), Table 8-9/10
(conditional/flow-control and JMP/JSR/LEA/PEA/MOVEM), and Table 8-11
onward (multiprecision — ADDX, CMPM, SUBX, ABCD, SBCD — plus the
remaining miscellaneous rows). Given the size of the remaining surface,
B7's own Gate 0 should scope a first slice (likely Table 8-5's
immediate family, the next table in numeric order) rather than attempt
all remaining tables in one Release, continuing this campaign's own
established per-mnemonic-family sizing discipline (Roadmap Sec 10).
The two open transcription-quality flags already on record (the
MOVEM/MOVE.L cells in H-1's neighbourhood and Table 8-12's RTR
`20(2/0)` anomaly, both in the Known Architectural Gaps Registry) are
owned by whichever future batch actually reaches those specific rows,
not B7 by default.

---

# 16. Release Directory Structure

```
releases/
└── R0332_CPU_Instruction_Timing_Cmp/
    ├── R0332_CPU_Instruction_Timing_Cmp.md
    ├── specs/
    │   ├── instruction_timing_cmp_semantics.md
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
