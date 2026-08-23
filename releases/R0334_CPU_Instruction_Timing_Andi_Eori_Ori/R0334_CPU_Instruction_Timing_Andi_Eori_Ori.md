# Release R0334
## CPU Instruction Timing — Data Batch B7, Second Slice (ANDI/EORI/ORI)

**Release ID:** R0334
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — tenth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0334 is batch B7's own second slice, attaching Table 8-5's "ANDI",
"EORI", and "ORI" rows to all 72 ANDI.B/W/L, EORI.B/W/L, and ORI.B/W/L
dispatch rows. Named as the next slice in R0333's own Section 15. No
new mechanism, no new CPU state, no ADR.

---

# 2. Architectural Rationale

ANDI, EORI, and ORI share R0333's own ADDI/SUBI shape almost exactly:
a standalone `op #,Dn` column, a composable `op #,M` column, one
register field at bits 2-0 (no second field at bits 11-9). This
Release's own Gate 0 confirmed one genuine numeric difference before
writing any constant, flagged at R0333's own close: **ANDI's own Long
`op #,Dn` value is `14(3/0)`, where EORI, ORI (and ADDI/SUBI before
them) all share `16(3/0)`.** Re-reading the transcribed Table 8-5 text
directly confirmed this is what the primary source actually prints,
not a transcription artifact of this session's own earlier summary.
Direct inspection of `handle_andi_l_dn` then confirmed the difference
is purely in the documented total cycle count (`n`), not in real bus
behaviour: the handler performs exactly the same single immediate-word
read as `handle_eori_l_dn`/`handle_ori_l_dn` (`r = 3` including the
implicit opcode fetch, matching every sibling form's own `r`), with no
conditional logic of any kind. This is the same "`n` differs, `r`/`w`
does not" pattern this campaign first documented at Table 8-4's own
`**`-bump cases (R0328/B2) and confirmed again at B6's own "no bump"
case — a genuine, printed, cycle-count asymmetry with no bus-access
consequence, safely publishable as documented without further
verification of `n` itself (ADR-0014's own contract: `n` is taken from
the primary source, `r`/`w` are independently cross-checked).

This Release's own Gate 0 also confirmed, before scoping this slice,
that ANDI, EORI, and ORI each carry **two additional handlers beyond
their own 8-mode × 3-size grid**: `handle_*_b_ccr` and `handle_*_w_sr`.
Direct inspection of Table 8-12 (Miscellaneous) confirmed these
implement "ANDI to CCR" (`20(3/0)`), "ANDI to SR" (`20(3/0)`), and
their EORI/ORI counterparts (all six forms share the identical printed
value `20(3/0)`) — a different table entirely, sharing only the
mnemonic name. These six forms are deliberately excluded from this
Release's own scope and remain `UNAVAILABLE`, owned by whichever future
batch actually reaches Table 8-12.

---

# 3. Engineering Goal

Attach real, doubly-verified `n(r/w)` data to all 72 ANDI.B/W/L,
EORI.B/W/L, and ORI.B/W/L dispatch rows (excluding their own CCR/SR
forms), flip their row gates, and prove both that the composed data
matches Table 8-5 and that a representative sample of the handlers'
actual bus cycles — covering every addressing mode for all three
mnemonics, spread across sizes, and explicitly including the
`ANDI.L #,Dn` crux case — match what is published.

---

# 4. Scope

### Included

- 72 `static const am_cpu_timing_cell_t` constants: 9 standalone
  `op #,Dn` values (ANDI/EORI/ORI at B/W/L) and 63 `Table 8-5 op #,M
  base + Table 8-1 EA` compositions
- 72 `timing_publish_cell(...)` calls, 72 row-gate flips
- New suite `tests/machine/test_cpu_timing_andi_eori_ori.c`: all 72
  forms (144 checks)
- A representative-sample extension of
  `test_cpu_timing_access_count.c` (`test_match_rows_b7b`), 23 forms
  (46 checks) — every addressing mode covered at least once for all
  three mnemonics, spread across sizes, explicitly including
  `ANDI.L #,Dn` (the batch's own crux value)

### Excluded

- `handle_andi_b_ccr`, `handle_andi_w_sr`, `handle_eori_b_ccr`,
  `handle_eori_w_sr`, `handle_ori_b_ccr`, `handle_ori_w_sr` — Table
  8-12 (Miscellaneous), a different table entirely; left `UNAVAILABLE`
- CMPI, MOVEQ, ADDQ, SUBQ — the remaining Table 8-5 mnemonics, later
  B7-family slices
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Table 8-5's ANDI/EORI/ORI rows, Table 8-12's ANDI/EORI/ORI-to-CCR/SR
rows, and Table 8-1. R0333's own composition mechanism and register
field convention, reused unchanged.

---

# 6. Inputs

- M68000 User's Manual, Table 8-5's "ANDI"/"EORI"/"ORI" rows, Table
  8-12's "ANDI to CCR"/"to SR" (and EORI/ORI counterparts) rows, and
  Table 8-1 in full, transcribed in F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).
- `handle_andi_l_dn`, `handle_eori_l_dn`, `handle_ori_l_dn`'s own
  actual source code — the primary evidence this Release's own "n
  differs, r/w does not" claim was confirmed against.

---

# 7. Outputs

- 72 forms publishing real, doubly-verified `EXACT` timing data — ANDI,
  EORI, and ORI reach 100% timing-data coverage of their own Table 8-5
  addressing-mode surface (their own Table 8-12 CCR/SR forms remain a
  disclosed, deliberate gap, owned by a future batch).
- 190 new checks across the two new/extended suites (144 exposure + 46
  cross-check).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`,
  and the test tree.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_andi_eori_ori.c    (NEW FILE — 72-form exposure suite)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b7b, 23-form sample)

src/machine/
    am_cpu.c    (72 constants, 72 publish calls, 72 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_andi_eori_ori executable + verify wiring)

releases/R0334_CPU_Instruction_Timing_Andi_Eori_Ori/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 9. Acceptance Criteria

R0334 is complete when:

- all 72 forms publish `kind == EXACT` with the correct `n(r/w)`,
  verified: (1) two independently-implemented computation paths over
  Table 8-5's ANDI/EORI/ORI rows and Table 8-1, zero disagreement
  across all 72 cells; (2) the ANDI Long `#,Dn` discrepancy (`14(3/0)`
  vs EORI/ORI's `16(3/0)`) confirmed against the primary source text
  directly, not assumed from the prior slice's own pattern;
  (3) `handle_andi_l_dn` confirmed to perform the same real bus access
  count as `handle_eori_l_dn`/`handle_ori_l_dn` despite the differing
  `n`;
- the six CCR/SR handlers (`_b_ccr`, `_w_sr` for each mnemonic) are
  confirmed to belong to Table 8-12, explicitly excluded from this
  Release's own row-gate flips, and remain `UNAVAILABLE`;
- the access-count cross-check covers every ANDI/EORI/ORI addressing
  mode at least once, spread across sizes, and explicitly measures
  `ANDI.L #,Dn` against real bus behaviour;
- all pre-existing suites pass unchanged (20,706 checks before this
  Release; 20,896 after — the difference is exactly 190 new checks:
  144 exposure + 46 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty, including
  `include/aminds/am_cpu.h`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 190, all passing. Given
`ANDI.L #1,D0` executed, `cpu.last_instruction_timing` now reads
`{ EXACT, 14, 3, 0 }` — the standalone, ANDI-specific `op #,Dn` value
— where before this Release it read `{ UNAVAILABLE, 0, 0, 0 }`. ANDI,
EORI, and ORI now reach 100% timing-data coverage of their own Table
8-5 addressing-mode surface.

---

# 11. Validation

- **Host-Side Automated Validation:** the two suites of Section 9, the
  full regression, and the static allocation check — see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). Confirmed ANDI/EORI/ORI's own
  26-handler shape each (24 core forms + 2 CCR/SR forms belonging to
  Table 8-12), confirmed ANDI's own differing Long `#,Dn` value against
  the primary source text and against `handle_andi_l_dn`'s own real
  bus-access count, before writing any spec text or constant. No new
  architecture, no new CPU state; not escalated.
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_andi_eori_ori_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run, same reasoning
  as R0327-R0333 — this is a data-attachment question resolved by
  primary-source and code inspection, not an architectural one.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first. Both suites passed on their first run —
  144/144 and 46/46.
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

**Batch B7, third slice — CMPI.** Table 8-5's own CMPI row has no
write column at all (`op #,M` = `8(2/0)+` at B/W, `12(3/0)+` at L,
no memory-write direction — the same "compare never stores" shape CMP
itself had at Table 8-4), and its own Long `#,Dn` value (`14(3/0)`)
also differs from ADDI/EORI/ORI/SUBI's shared `16(3/0)` — to be
verified the same way ANDI's own discrepancy was verified here, not
assumed to match ANDI's own value just because both differ from the
`16(3/0)` majority. After CMPI: MOVEQ (a single-form mnemonic with no
extension word at all) and ADDQ/SUBQ (a 3-bit quick immediate with a
real `op #,An` column carrying its own word-size-only footnote) each
likely warrant their own dedicated slice, given how structurally
different they are from every mnemonic this campaign has attached so
far.

---

# 16. Release Directory Structure

```
releases/
└── R0334_CPU_Instruction_Timing_Andi_Eori_Ori/
    ├── R0334_CPU_Instruction_Timing_Andi_Eori_Ori.md
    ├── specs/
    │   ├── instruction_timing_andi_eori_ori_semantics.md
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
