# Release R0336
## CPU Instruction Timing — Data Batch B7, Fourth Slice (MOVEQ)

**Release ID:** R0336
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — twelfth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0336 is batch B7's own fourth slice, attaching Table 8-5's "MOVEQ"
row to its single dispatch row. Named as one of two options in R0335's
own Section 15; chosen over ADDQ/SUBQ as the smaller, structurally
simpler slice. No new mechanism, no new CPU state, no ADR.

---

# 2. Architectural Rationale

MOVEQ is the smallest possible slice this campaign has attached: one
dispatch row (`k_opcode_table`'s own single `AM_CPU_OPCODE_MOVEQ_MASK`
entry), one printed value (`4(1/0)`), no addressing-mode surface at
all. Confirmed directly against `handle_moveq`'s own body before
writing any constant: `(void)memory;` and zero calls to any
`am_memory_*` function — the only bus access is the dispatcher's own
opcode fetch — with `cpu->pc += 2u` and the handler's own comment
("MOVEQ has no extension words") confirming no immediate extension
word exists at all. MOVEQ's own "immediate" is instead the low byte of
the opcode word itself (bits 7-0, sign-extended to 32 bits), and its
own destination register sits at bits 11-9 — Table 8-4's own
convention, genuinely different from every other Table 8-5 mnemonic
this campaign has attached (ADDI, SUBI, ANDI, EORI, ORI, CMPI all use
a single register field at bits 2-0). This was confirmed directly
rather than assumed to match the ADDI-family's own convention, per
this campaign's standing discipline since R0328/B2's own
opcode-encoding bug.

---

# 3. Engineering Goal

Attach the single real, verified `n(r/w)` value to MOVEQ's own
dispatch row, flip its row gate, and confirm both that the value
matches Table 8-5 and that it holds regardless of destination register
or immediate value (since neither affects the handler's own bus
behaviour).

---

# 4. Scope

### Included

- 1 `static const am_cpu_timing_cell_t` constant: the standalone
  printed value `4(1/0)`
- 1 `timing_publish_cell(...)` call, 1 row-gate flip
- New suite `tests/machine/test_cpu_timing_moveq.c`: 3 forms (6
  checks) — different destination registers and immediate values
  (positive, negative, zero), confirming value-independence
- A 1-form extension of `test_cpu_timing_access_count.c`
  (`test_match_rows_b7d`, 2 checks)

### Excluded

- ADDQ, SUBQ — the remaining Table 8-5 mnemonics, a later B7-family
  slice
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Table 8-5's MOVEQ row.

---

# 6. Inputs

- M68000 User's Manual, Table 8-5's "MOVEQ" row, transcribed in F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).
- `handle_moveq`'s own actual source code — the primary evidence this
  Release's own "no extension word, register at bits 11-9" claim was
  confirmed against.

---

# 7. Outputs

- MOVEQ's own single dispatch row now publishes real, verified `EXACT`
  timing data — 100% coverage of a one-row mnemonic.
- 8 new checks across the two new/extended suites (6 exposure + 2
  cross-check).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`,
  and the test tree.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_moveq.c            (NEW FILE — 3-form exposure suite)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b7d, 1-form check)

src/machine/
    am_cpu.c    (1 constant, 1 publish call, 1 row-gate flip)

CMakeLists.txt   (new test_cpu_timing_moveq executable + verify wiring)

releases/R0336_CPU_Instruction_Timing_Moveq/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 9. Acceptance Criteria

R0336 is complete when:

- MOVEQ publishes `kind == EXACT` with `n(r/w) = 4(1/0)`, confirmed
  against Table 8-5's own printed row and against `handle_moveq`'s own
  body (zero memory access beyond the implicit opcode fetch);
- the published value is confirmed independent of the destination
  register and the immediate's own value (three forms covering
  different registers and positive/negative/zero immediates, all
  publishing the identical cell);
- all pre-existing suites pass unchanged (20,962 checks before this
  Release; 20,970 after — the difference is exactly 8 new checks: 6
  exposure + 2 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty, including
  `include/aminds/am_cpu.h`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 8, all passing. Given
`MOVEQ #-1,D7` executed, `cpu.last_instruction_timing` now reads
`{ EXACT, 4, 1, 0 }` — where before this Release it read
`{ UNAVAILABLE, 0, 0, 0 }`. MOVEQ now reaches 100% timing-data coverage
of its own single-row dispatch surface.

---

# 11. Validation

- **Host-Side Automated Validation:** the two suites of Section 9, the
  full regression, and the static allocation check — see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). Confirmed MOVEQ's own
  single-handler shape, confirmed zero memory access and no extension
  word, confirmed the register-at-bits-11-9 convention (genuinely
  different from the rest of Table 8-5), before writing any spec text
  or constant. No new architecture, no new CPU state; not escalated.
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_moveq_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run, same reasoning
  as R0327-R0335 — this is a data-attachment question resolved by
  primary-source and code inspection, not an architectural one.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first. Both suites passed on their first run —
  6/6 and 2/2.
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

**Batch B7, fifth slice — ADDQ/SUBQ.** The last remaining pair of
Table 8-5 mnemonics, and the one this campaign has deferred the
longest: a 3-bit "quick" immediate embedded directly in the opcode
word (no extension word for the immediate itself, though the EA may
still need its own), and — genuinely new for this campaign — a real
`op #,An` column (every other Table 8-5 mnemonic prints "—" there),
carrying its own footnote: "`*` as printed in the source; word-size
only for An." This must be read and understood before any constant is
written: does it mean ADDQ/SUBQ to an address register is only ever
encoded at Word size (no Long-size `_an` dispatch row exists at all),
or that the Long-size form exists but behaves identically to Word
(internally operating on the full 32-bit An regardless of the encoded
size, a known M68000 quirk for ADDA/SUBA-adjacent instructions)? Check
`handle_addq_*_an`/`handle_subq_*_an` (or equivalent names) directly in
dispatch before assuming either reading. Also confirm ADDQ/SUBQ's own
opcode-encoding convention (the 3-bit immediate's own field position,
the register field's own position) independently — do not assume it
matches MOVEQ's own bits-11-9 register convention or the ADDI-family's
own bits-2-0 convention without checking, since ADDQ/SUBQ's own opcode
format is documented differently in the M68000 User's Manual (a 3-bit
"data" field alongside the size and mode/register fields) and could
plausibly place things differently from either precedent. After
ADDQ/SUBQ, Table 8-5 is closed entirely; the next open work is Table
8-6 (single-operand instructions), per the sequence already recorded
in `MACHINE_TIMING_MILESTONE_STATE.md`.

---

# 16. Release Directory Structure

```
releases/
└── R0336_CPU_Instruction_Timing_Moveq/
    ├── R0336_CPU_Instruction_Timing_Moveq.md
    ├── specs/
    │   ├── instruction_timing_moveq_semantics.md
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
