# Release R0331
## CPU Instruction Timing — Data Batch B5 (EOR)

**Release ID:** R0331
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — seventh Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0331 is the fifth data-rollout batch under ADR-0014: batch B5,
attaching Table 8-4's "EOR" row to all 24 EOR.B/W/L dispatch rows.
Deferred from the originally-planned B4 (R0330's own Release Document,
Section 15) because EOR's shape is genuinely different from every
other mnemonic this campaign has attached, and needed its own focused
Gate 0 to resolve a real interpretive question before any code was
written. No new mechanism, no new CPU state, no ADR.

---

# 2. Architectural Rationale

Table 8-4's EOR row differs from every other mnemonic's row this
campaign has touched: its `op<ea>,Dn` column carries no "+" sign and is
marked `***` ("Only available effective address mode is data register
direct"), where every other mnemonic's corresponding column carries a
"+" and composes with Table 8-1. This Release's own Gate 0 resolved
the question by direct inspection, not by assuming the plain-English
footnote reading: `handle_eor_b_dn_dn` and `handle_eor_l_dn_dn` both
contain `(void)memory;` and perform zero real bus accesses beyond the
dispatcher's own opcode fetch — confirming the `***`-marked cell is
the **complete, standalone cost of `EOR Dn,Dn`**, not a composition
base. Every other EOR form (`Dn,<ea>` with `ea ≠ Dn`) genuinely is a
read-modify-write against memory — confirmed against
`handle_eor_b_dn_ai`'s own body, a real `am_memory_read8` immediately
followed by `am_memory_write8` — and composes with Table 8-1 through
the `op Dn,<M>` column exactly like every prior batch's own `dn_m`
kind. The working hypothesis recorded at R0330's own close was
confirmed, not merely assumed correct — three independent ways: the
footnote's own text, direct handler inspection, and (uniquely for this
Release) an exhaustive access-count cross-check of all 24 forms, not a
representative sample (Section 9).

---

# 3. Engineering Goal

Attach real, triple-verified `n(r/w)` data to all 24 EOR.B/W/L
dispatch rows, flip their row gates, and prove both that the composed
data matches Table 8-4 (with its own genuinely different composition
rule for the `Dn,Dn` case) and that the handlers' actual bus cycles
match what is published — for every single form, not a sample.

---

# 4. Scope

### Included

- 24 `static const am_cpu_timing_cell_t` constants: 3 standalone
  `***`-marked values (`EOR Dn,Dn` at B/W/L) and 21 `Table 8-4 op
  Dn,<M> base + Table 8-1 EA` compositions
- 24 `timing_publish_cell(...)` calls, 24 row-gate flips
- New suite `tests/machine/test_cpu_timing_eor.c`: all 24 forms
- An **exhaustive** (not sampled) extension of
  `test_cpu_timing_access_count.c` (`test_match_rows_b5`), covering
  all 24 forms — deliberately more thorough than B2-B4's own
  representative samples, because this batch's own interpretive
  question warranted the strongest available confirmation

### Excluded

- CMP/CMPA — different Table 8-4 row shape, batch B6
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Table 8-4's EOR row and Table 8-1. R0328's own `dn_m` composition
mechanism and opcode-encoding convention, both reused for EOR's own
memory-destination forms.

---

# 6. Inputs

- M68000 User's Manual, Table 8-4's "EOR" row and Table 8-1 in full,
  transcribed in F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).
- `handle_eor_b_dn_dn`, `handle_eor_l_dn_dn`, `handle_eor_b_dn_ai`'s
  own actual source code — the primary evidence this Release's own
  interpretive question was resolved against.

---

# 7. Outputs

- 24 forms publishing real, triple-verified `EXACT` timing data —
  EOR's own addressing-mode surface reaches 100% timing-data coverage.
- 96 new checks across the two new/extended suites (48 exposure +
  48 cross-check).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`,
  and the test tree.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_eor.c              (NEW FILE — 24-form exposure suite)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b5, all 24 forms)

src/machine/
    am_cpu.c    (24 constants, 24 publish calls, 24 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_eor executable + verify wiring)

releases/R0331_CPU_Instruction_Timing_Eor/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 9. Acceptance Criteria

R0331 is complete when:

- all 24 forms publish `kind == EXACT` with the correct `n(r/w)`,
  verified: (1) the footnote's own text; (2) direct inspection of
  `handle_eor_b_dn_dn`/`handle_eor_l_dn_dn` (zero memory accesses,
  matching the standalone `***`-marked cell) and `handle_eor_b_dn_ai`
  (a genuine read-modify-write, matching the `op Dn,<M>` composition);
  (3) a separate independent regex re-parse of Table 8-4's EOR row and
  Table 8-1, zero disagreement across all 24 rows;
- the opcode-encoding convention (Dn source at bits 11-9, destination's
  own An base register, when one exists, at bits 2-0) is confirmed
  against EOR's own handler code before the test suite is written;
- the access-count cross-check covers **all 24 forms exhaustively**
  (not a representative sample), including `EOR Dn,Dn` at every size,
  confirming actual bus cycles equal published `r`/`w` for the
  self-referential case directly, not only by argument;
- all pre-existing suites pass unchanged (20,312 checks before this
  Release; 20,408 after — the difference is exactly 96 new checks:
  48 exposure + 48 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty, including
  `include/aminds/am_cpu.h`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 96, all passing. Given
`EOR.L D1,D1` executed, `cpu.last_instruction_timing` now reads
`{ EXACT, 8, 1, 0 }` — the `***`-marked standalone cost, with no EA
composition — where before this Release it read
`{ UNAVAILABLE, 0, 0, 0 }`. EOR's own addressing-mode surface is now
the third mnemonic family (after MOVE/MOVEA and SUB/SUBA) to reach
100% timing-data coverage.

---

# 11. Validation

- **Host-Side Automated Validation:** the two suites of Section 9, the
  full regression, and the static allocation check — see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). Verified 24 EOR handlers
  exist, all gated 0, all structurally uniform. Resolved the
  `***`-footnote interpretive question by direct code inspection
  before writing any spec text or constant — the central act of this
  Gate, and the reason this batch was deferred from B4 rather than
  rushed. No new architecture, no new CPU state; not escalated.
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_eor_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run, same reasoning
  as R0327-R0330 — this is a data-attachment question resolved by
  primary-source and code inspection, not an architectural one.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first. Both suites passed on their first run —
  48/48 and 48/48.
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

**Batch B6 — CMP/CMPA.** Table 8-4's own "CMP/CMPA" row has no write
direction at all (the source shows "—" for `op Dn,<M>`, since CMP only
ever compares, never stores): `op<ea>,An` (CMPA) = `6(1/0)+` at both
B/W and L (no `**` bump — CMP/CMPA's own Long row shows `6(1/0)+`
without a `**` marker, unlike ADD/SUB/AND/OR's own bumped Long
columns — to be verified against the actual handler code before
assuming, the same discipline this Release applied); `op<ea>,Dn`
(CMP) = `4(1/0)+` at B/W, `6(1/0)+` at L. Its own Gate 0 surveys the
real handler count (CMP has no `Dn,<ea>` write-direction forms at
all — every CMP handler should be `XX_dn` shaped, the mirror of EOR's
own all-`dn_XX` shape) and confirms the no-bump reading before writing
any constant.

---

# 16. Release Directory Structure

```
releases/
└── R0331_CPU_Instruction_Timing_Eor/
    ├── R0331_CPU_Instruction_Timing_Eor.md
    ├── specs/
    │   ├── instruction_timing_eor_semantics.md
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
