# Release R0337
## CPU Instruction Timing — Data Batch B7, Fifth and Final Slice (ADDQ/SUBQ)

**Release ID:** R0337
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — thirteenth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0337 is batch B7's own fifth and final slice, attaching Table 8-5's
"ADDQ" and "SUBQ" rows to all 52 ADDQ.B/W/L and SUBQ.B/W/L dispatch
rows. This closes Table 8-5 entirely — every mnemonic it lists (ADDI,
ADDQ, ANDI, CMPI, EORI, MOVEQ, ORI, SUBI, SUBQ) now has its own
addressing-mode-appropriate timing data attached, except the six
ANDI/EORI/ORI-to-CCR/SR forms explicitly deferred to a future Table
8-12 batch (R0334). No new mechanism, no new CPU state, no ADR.

---

# 2. Architectural Rationale

ADDQ/SUBQ carry a shape genuinely different from every mnemonic this
campaign has attached: a 3-bit "quick" immediate embedded directly in
the opcode word at bits 11-9 (no extension word for the immediate
itself — confirmed against `handle_addq_b_dn`, whose own data field is
extracted via `(((opcode >> 9) - 1u) & 0x07u) + 1u`, remapping the
3-bit 0-7 encoding to the M68000's own 1-8 quick-data range), and a
genuinely three-way destination split unlike every other Table 8-5
mnemonic's own two-way split (`op #,Dn` vs `op #,M`): `op #,Dn`
(standalone), `op #,An` (**also standalone**, despite superficially
resembling CMPA's own EA-varying `op<ea>,An` column at Table 8-4 — it
only ever describes the register-direct-An case, since ADDQ/SUBQ to a
real memory location goes through the `op #,M` column instead), and
`op #,M` (composable with Table 8-1, covering the seven remaining
addressing modes: `ai`, `al`, `aw`, `di`, `ix`, `pd`, `pi`).

This Release's own Gate 0 confirmed, directly against real handler
code, the correct reading of Table 8-5's own footnote on the ADDQ/SUBQ
row ("`*` as printed in the source; word-size only for An"): the
asterisk sits only on the Byte/Word row's own `op #,An` cell, not on
the Long row's (which prints a plain, unmarked value for both
mnemonics). Exhaustive handler enumeration confirmed no Byte-sized
`_an` form exists for either mnemonic (26 handlers each: the 8-mode ×
3-size grid of 24, plus `_w_an` and `_l_an` — no `_b_an`), meaning the
footnote's own "word-size only" describes the ABSENCE of a Byte-sized
An form (address registers are never byte-accessed on the 68000), not
an absence of the Long-sized An form — both `handle_addq_w_an` and
`handle_addq_l_an` exist as real, separate dispatch rows.

This Release's own Gate 0 also confirmed a genuine numeric asymmetry
between the two mnemonics: ADDQ's own Word `op #,An` value (`4(1/0)`)
matches its own `op #,Dn` value at the same size, but SUBQ's own Word
`op #,An` value (`8(1/0)`) is **double** its own `op #,Dn` value
(`4(1/0)`). Direct inspection of `handle_addq_w_an` and
`handle_subq_w_an` found them otherwise structurally identical
(register read, arithmetic, register write, zero memory access, `r=1`
implicit only, `w=0`) — the difference lives entirely in the
documented total cycle count (`n`), the same "`n` differs, `r`/`w`
does not" pattern this campaign has documented repeatedly (Table 8-4's
own `**`-bump cases at R0328; ANDI's own differing Long `#,Dn` value
at R0334).

---

# 3. Engineering Goal

Attach real, doubly-verified `n(r/w)` data to all 52 ADDQ.B/W/L and
SUBQ.B/W/L dispatch rows, flip their row gates, and prove both that
the composed data matches Table 8-5 and that a representative sample
of the handlers' actual bus cycles — covering every addressing mode
for both mnemonics, with all four `op #,An` forms measured exhaustively
(the batch's own crux) — match what is published.

---

# 4. Scope

### Included

- 52 `static const am_cpu_timing_cell_t` constants: 6 standalone
  `op #,Dn` values (ADDQ/SUBQ at B/W/L), 4 standalone `op #,An` values
  (ADDQ/SUBQ at W/L, with the confirmed ADDQ-vs-SUBQ asymmetry), and
  42 `Table 8-5 op #,M base + Table 8-1 EA` compositions
- 52 `timing_publish_cell(...)` calls, 52 row-gate flips
- New suite `tests/machine/test_cpu_timing_addq_subq.c`: all 52 forms
  (104 checks)
- A representative-sample extension of
  `test_cpu_timing_access_count.c` (`test_match_rows_b7e`), 24 forms
  (48 checks) — every addressing mode covered at least once for both
  mnemonics, with all four `op #,An` forms measured exhaustively

### Excluded

- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Raspberry Pi 4 / bare-metal target work
- Table 8-6 through Table 8-14 — the remaining Section 8 tables, later
  batches (B8+)

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Table 8-5's ADDQ/SUBQ rows and Table 8-1. R0336's own register-at-
bits-11-9 orientation (though ADDQ/SUBQ's own convention turned out
different again — see Section 6), R0333's own `ea`-composition
mechanism for the `op #,M` column.

---

# 6. Inputs

- M68000 User's Manual, Table 8-5's "ADDQ" and "SUBQ" rows and Table
  8-1 in full, transcribed in F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).
- `handle_addq_b_dn`, `handle_addq_b_ai`, `handle_addq_w_an`,
  `handle_subq_w_an`'s own actual source code — the primary evidence
  this Release's own composition formula, opcode-encoding convention,
  and the ADDQ-vs-SUBQ asymmetry were all confirmed against.

---

# 7. Outputs

- 52 forms publishing real, doubly-verified `EXACT` timing data — ADDQ
  and SUBQ reach 100% timing-data coverage of their own existing
  dispatch-table surface. **Table 8-5 is now closed entirely** (every
  mnemonic's own addressing-mode-appropriate rows attached, except the
  six ANDI/EORI/ORI-to-CCR/SR forms explicitly deferred to Table
  8-12).
- 152 new checks across the two new/extended suites (104 exposure + 48
  cross-check).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`,
  and the test tree.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_addq_subq.c        (NEW FILE — 52-form exposure suite)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b7e, 24-form sample)

src/machine/
    am_cpu.c    (52 constants, 52 publish calls, 52 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_addq_subq executable + verify wiring)

releases/R0337_CPU_Instruction_Timing_Addq_Subq/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 9. Acceptance Criteria

R0337 is complete when:

- all 52 forms publish `kind == EXACT` with the correct `n(r/w)`,
  verified: (1) two independently-implemented computation paths over
  Table 8-5's ADDQ/SUBQ rows and Table 8-1, zero disagreement across
  all 52 cells; (2) the footnote's own correct reading (Byte-sized An
  form absent, not Long-sized) confirmed against exhaustive handler
  enumeration; (3) the ADDQ-vs-SUBQ Word `op #,An` asymmetry confirmed
  against both mnemonics' own real handler code (identical bus-access
  shape, differing only in the documented `n`);
- the opcode-encoding convention (3-bit quick-data field at bits 11-9,
  EA's own register at bits 2-0) is confirmed against real ADDQ/SUBQ
  handler code before the test suites are written;
- the access-count cross-check covers every ADDQ/SUBQ addressing mode
  at least once, and measures all four `op #,An` forms exhaustively;
- all pre-existing suites pass unchanged (20,970 checks before this
  Release; 21,122 after — the difference is exactly 152 new checks:
  104 exposure + 48 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty, including
  `include/aminds/am_cpu.h`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 152, all passing. Given
`SUBQ.W #3,A0` executed, `cpu.last_instruction_timing` now reads
`{ EXACT, 8, 1, 0 }` — the standalone, SUBQ-specific `op #,An` value,
genuinely double ADDQ's own Word `op #,An` value of `4` — where before
this Release it read `{ UNAVAILABLE, 0, 0, 0 }`. ADDQ and SUBQ now
reach 100% timing-data coverage of their own existing dispatch-table
surface, and **Table 8-5 is closed entirely**.

---

# 11. Validation

- **Host-Side Automated Validation:** the two suites of Section 9, the
  full regression, and the static allocation check — see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). Confirmed ADDQ/SUBQ's own
  52-handler shape (26 each: the 8-mode × 3-size grid of 24, plus
  `_w_an`/`_l_an`, no `_b_an`), confirmed the footnote's own correct
  reading against exhaustive enumeration and real code, confirmed the
  ADDQ-vs-SUBQ Word `op #,An` asymmetry against both mnemonics' own
  handler bodies, confirmed the 3-bit quick-data field's own position
  (bits 11-9) and the EA register's own position (bits 2-0) — before
  writing any spec text or constant. No new architecture, no new CPU
  state; not escalated.
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_addq_subq_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run, same reasoning
  as R0327-R0336 — this is a data-attachment question resolved by
  primary-source and code inspection, not an architectural one.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first. Both suites passed on their first run —
  104/104 and 48/48.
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

**Batch B8 — a first slice of Table 8-6 (Single Operand
Instructions).** Table 8-5 is now closed. The next open table in
numeric order is Table 8-6 (CLR, NEG, NEGX, NOT, TAS, TST), followed
by Table 8-7 (shift/rotate), Table 8-8 (bit manipulation), Table 8-9
(conditional), Table 8-10 (JMP/JSR/LEA/PEA/MOVEM), Table 8-11
(multiprecision — ADDX, CMPM, SUBX, ABCD, SBCD), Table 8-12
(miscellaneous, including ANDI/EORI/ORI's own six deferred CCR/SR
forms from R0334), and whatever Table 8-13/8-14 still needs beyond
X-C1/X-C2's own already-published conventions. B8's own Gate 0 should
survey Table 8-6's own six mnemonics' own handler shapes and scope a
first slice, continuing this campaign's own established
per-mnemonic-family sizing discipline (Roadmap Sec 10) — likely
starting with whichever mnemonics share the simplest, most uniform
shape, the same approach that has served every batch since B1.

---

# 16. Release Directory Structure

```
releases/
└── R0337_CPU_Instruction_Timing_Addq_Subq/
    ├── R0337_CPU_Instruction_Timing_Addq_Subq.md
    ├── specs/
    │   ├── instruction_timing_addq_subq_semantics.md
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
