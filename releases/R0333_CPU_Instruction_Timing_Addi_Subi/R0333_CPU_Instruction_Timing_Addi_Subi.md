# Release R0333
## CPU Instruction Timing — Data Batch B7, First Slice (ADDI/SUBI)

**Release ID:** R0333
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — ninth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0333 is the seventh data-rollout batch under ADR-0014: batch B7's own
first slice, attaching Table 8-5's "ADDI" and "SUBI" rows to all 48
ADDI.B/W/L and SUBI.B/W/L dispatch rows. This is the first Release in
the campaign to attach data from a table other than Table 8-4 — B1
through B6 closed Table 8-4 (MOVE/MOVEA, ADD/ADDA, SUB/SUBA, AND, OR,
CMP/CMPA, EOR) completely, plus DIVS/DIVU/MULS/MULU's own already-
published MAXIMUM-kind conventions from R0326. No new mechanism, no
new CPU state, no ADR.

---

# 2. Architectural Rationale

Table 8-5 (Immediate Instructions) covers nine mnemonics: ADDI, ADDQ,
ANDI, CMPI, EORI, MOVEQ, ORI, SUBI, SUBQ. This Release's own Gate 0
scoped a first slice rather than attempting the whole table at once,
continuing this campaign's own established per-mnemonic-family sizing
discipline (Roadmap Sec 10): ADDI and SUBI were chosen because they
share byte-for-byte identical printed values (the same relationship
ADD/ADDA and SUB/SUBA held at Table 8-4) and are structurally the
simplest members of Table 8-5 — a genuine two-column composition
(`op #,Dn` standalone, `op #,M` composed with Table 8-1), directly
analogous to the already-proven ADD/SUB mechanism from B2/B3, with no
special-purpose forms (unlike ANDI/EORI/ORI's own CCR/SR-adjacent
rows), no absent write column (unlike CMPI), no missing extension word
(unlike MOVEQ, whose "immediate" is embedded in the opcode word
itself), and no quick 3-bit immediate field (unlike ADDQ/SUBQ).

Table 8-5's own printed shape differs from every Table 8-4 mnemonic
this campaign has attached: its `op #,Dn` column carries **no `+` sign
at any size** — a complete, standalone value for the register-direct
case, not a composition base. This is the same shape EOR's own
`***`-marked cell had at Table 8-4 (B5), except here it is simply the
PRINTED convention for the column, with no footnote or ambiguity
attached — the reason is structural, not exceptional: an immediate
instruction's destination-register case has EA time zero by
definition (Table 8-1's own `Dn`/`An` row is `0(0/0)`), so there is
nothing a `+` composition could ever add, and the table's own author
simply printed the answer directly rather than printing a redundant
`+`. This Release's own Gate 0 confirmed the reading directly against
`handle_addi_b_dn`: the handler performs exactly one bus access beyond
the dispatcher's own opcode fetch (the immediate word read), matching
the printed cell exactly, with no EA calculation of any kind.

ADDI/SUBI's own register field convention was also confirmed before
any generator was written: the EA's own register sits at bits 2-0, and
there is **no second register field at bits 11-9 at all** — unlike
every Table 8-4 mnemonic this campaign has attached, which always has
two operand-selecting fields (one at bits 11-9, one at bits 2-0),
Table 8-5's own immediate instructions have only one register operand
(the destination), because the other operand is the immediate value
carried in extension words, not a register field. Confirmed against
`handle_addi_b_ai` and `handle_subi_w_dn` directly.

---

# 3. Engineering Goal

Attach real, doubly-verified `n(r/w)` data to all 48 ADDI.B/W/L and
SUBI.B/W/L dispatch rows, flip their row gates, and prove both that
the composed data matches Table 8-5 and that a representative sample
of the handlers' actual bus cycles — covering every addressing mode
for both mnemonics, spread across sizes — match what is published.

---

# 4. Scope

### Included

- 48 `static const am_cpu_timing_cell_t` constants: 6 standalone
  `op #,Dn` values (ADDI/SUBI at B/W/L) and 42 `Table 8-5 op #,M base
  + Table 8-1 EA` compositions
- 48 `timing_publish_cell(...)` calls, 48 row-gate flips
- New suite `tests/machine/test_cpu_timing_addi_subi.c`: all 48 forms
  (96 checks)
- A representative-sample extension of
  `test_cpu_timing_access_count.c` (`test_match_rows_b7`), 16 forms
  (32 checks) — every addressing mode covered at least once for both
  mnemonics, spread across sizes, following B2/B3's own sampling depth
  since this batch introduces no genuinely ambiguous interpretive
  question

### Excluded

- ADDQ, ANDI, CMPI, EORI, MOVEQ, ORI, SUBQ — the remaining Table 8-5
  mnemonics, later B7-family slices
- ANDI's own `ANDI to CCR`/`ANDI to SR` forms (`handle_andi_b_ccr`,
  `handle_andi_w_sr`) — these belong to Table 8-12 (Miscellaneous), a
  different table entirely, confirmed by direct inspection of the
  transcribed source; owned by whichever future batch reaches Table
  8-12
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Table 8-5's ADDI/SUBI rows and Table 8-1. R0328's own `ea_dn`-style
composition mechanism, adapted for Table 8-5's own `#,Dn`/`#,M`
column shape (a genuine structural analog, not the identical column
semantics — Table 8-5's `#,Dn` column is a standalone value, where
Table 8-4's `op<ea>,Dn` columns for ADD/SUB were themselves
composable).

---

# 6. Inputs

- M68000 User's Manual, Table 8-5's "ADDI" and "SUBI" rows and Table
  8-1 in full, transcribed in F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).
- `handle_addi_b_dn`, `handle_addi_b_ai`, `handle_addi_l_al`,
  `handle_subi_w_dn`'s own actual source code — the primary evidence
  this Release's own composition formula and register field convention
  were confirmed against.

---

# 7. Outputs

- 48 forms publishing real, doubly-verified `EXACT` timing data — ADDI
  and SUBI reach 100% timing-data coverage of their own existing
  dispatch-table surface.
- 128 new checks across the two new/extended suites (96 exposure + 32
  cross-check).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`,
  and the test tree.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_addi_subi.c        (NEW FILE — 48-form exposure suite)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b7, 16-form sample)

src/machine/
    am_cpu.c    (48 constants, 48 publish calls, 48 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_addi_subi executable + verify wiring)

releases/R0333_CPU_Instruction_Timing_Addi_Subi/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 9. Acceptance Criteria

R0333 is complete when:

- all 48 forms publish `kind == EXACT` with the correct `n(r/w)`,
  verified: (1) two independently-implemented computation paths over
  Table 8-5's ADDI/SUBI rows and Table 8-1, zero disagreement across
  all 48 cells; (2) direct inspection of `handle_addi_b_dn` confirming
  the `op #,Dn` column's own standalone reading (one bus access beyond
  the opcode fetch, matching the printed cell with no EA composition);
  (3) direct inspection of `handle_addi_b_al`/`handle_addi_l_al`
  confirming the immediate-word-before-EA-extension-word ordering used
  to construct every memory-destination test form;
- the opcode-encoding convention (EA's own register at bits 2-0, no
  second register field at bits 11-9) is confirmed against real
  ADDI/SUBI handler code before the test suites are written;
- the access-count cross-check covers every ADDI and SUBI addressing
  mode at least once, spread across sizes;
- all pre-existing suites pass unchanged (20,578 checks before this
  Release; 20,706 after — the difference is exactly 128 new checks:
  96 exposure + 32 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty, including
  `include/aminds/am_cpu.h`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 128, all passing. Given
`ADDI.L #1,D0` executed, `cpu.last_instruction_timing` now reads
`{ EXACT, 16, 3, 0 }` — the standalone `op #,Dn` value, with no EA
composition — where before this Release it read
`{ UNAVAILABLE, 0, 0, 0 }`. ADDI and SUBI now reach 100% timing-data
coverage of their own existing dispatch-table surface.

---

# 11. Validation

- **Host-Side Automated Validation:** the two suites of Section 9, the
  full regression, and the static allocation check — see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). Surveyed all nine Table 8-5
  mnemonics' own handler counts, confirmed ADDI/SUBI's own 24-handler
  shape each (8 addressing modes × 3 sizes, no `imm`/`an`/`pcdi`/
  `pcix` forms — an immediate instruction cannot itself take another
  immediate or PC-relative destination), confirmed ANDI's own extra 2
  handlers (`_b_ccr`, `_w_sr`) belong to Table 8-12 not Table 8-5,
  confirmed the `op #,Dn` column's standalone reading and the register
  field convention directly against real handler code before writing
  any spec text or constant. No new architecture, no new CPU state;
  not escalated.
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_addi_subi_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run, same reasoning
  as R0327-R0332 — this is a data-attachment question resolved by
  primary-source and code inspection, not an architectural one.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first. Both suites passed on their first run —
  96/96 and 32/32.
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

**Batch B7, next slice.** The remaining Table 8-5 mnemonics: ANDI,
EORI, ORI (each structurally close to ADDI/SUBI's own shape, though
ANDI's own Long `#,Dn` value — `14(3/0)` — differs numerically from
ADDI/EORI/ORI/SUBI's shared `16(3/0)`, to be verified rather than
assumed, per this campaign's own standing discipline, and ANDI's own
`ANDI to CCR`/`ANDI to SR` forms remain excluded, belonging to Table
8-12); CMPI (a genuinely different shape — no write column at all,
like CMP at Table 8-4, and its own Long `#,Dn` value, `14(3/0)`, also
differs from ADDI's `16(3/0)`); MOVEQ (a single-form mnemonic with no
extension word at all, since its "immediate" is the low byte of the
opcode word itself — a genuinely different mechanism from every other
Table 8-5 row, likely warranting its own dedicated slice); ADDQ/SUBQ
(their own "quick" 3-bit immediate field embedded in the opcode word,
a real `op #,An` column with a footnoted word-size-only restriction —
"`*` as printed in the source; word-size only for An" — needing its
own verification before any constant is written). Given the shape
diversity remaining in Table 8-5 alone, B7's own next slice should
stay narrowly scoped (likely ANDI/EORI/ORI together, the next
structurally-similar group) rather than attempt the rest of the table
in one Release.

---

# 16. Release Directory Structure

```
releases/
└── R0333_CPU_Instruction_Timing_Addi_Subi/
    ├── R0333_CPU_Instruction_Timing_Addi_Subi.md
    ├── specs/
    │   ├── instruction_timing_addi_subi_semantics.md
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
