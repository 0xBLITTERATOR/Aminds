# Release R0330
## CPU Instruction Timing — Data Batch B4 (AND / OR)

**Release ID:** R0330
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — sixth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0330 is the fourth data-rollout batch under ADR-0014: batch B4,
attaching Table 8-4's "AND" and "OR" rows — composed with Table 8-1's
Effective Address Calculation Times — to all 106 AND.B/W/L and OR.B/W/L
dispatch rows (52 + 54). No new mechanism, no new CPU state, no ADR.

**Re-scoping note.** The originally-planned B4 grouped AND/OR/EOR
together. Surveying EOR's own handler set at this Release's own Gate 0
found its shape genuinely different from AND/OR's (Section 15) —
deferred to its own batch, B5, rather than folded in here under time
pressure.

---

# 2. Architectural Rationale

None new. AND and OR share Table 8-4's two-column shape (`op<ea>,Dn`
and `op Dn,<M>` only — no `op<ea>,An` column, since no ANDA/ORA exists
on real hardware or in this codebase), and their printed rows are
byte-for-byte identical to each other (confirmed by two independent
transcription passes, zero disagreement) and to ADD/SUB's own two
shared columns — including the same `**` Long-size register-direct/
immediate bump, whose reading was already resolved at R0328 and is
reused unchanged. AND and OR are therefore combined into ONE test file
(`test_cpu_timing_and_or.c`), unlike MOVE/ADD/SUB's own one-file-per-
mnemonic convention, because there is genuinely only one composition
shape between them, not two.

AND carries a pre-existing, documented asymmetry unrelated to this
Release: AND.B and AND.W have no PC-relative-displacement (`pcdi`)
source form at all — only AND.L does, per this codebase's own CPU
Architecture milestone history. Verified as still true, not "fixed" —
this Release attaches data to the addressing-mode surface that exists,
it does not add addressing modes.

---

# 3. Engineering Goal

Attach real, triple-verified `n(r/w)` data to all 106 AND/OR dispatch
rows, flip their row gates, and prove both that the composed data
matches Table 8-4+8-1 and that the handlers' actual bus cycles match
what is published.

---

# 4. Scope

### Included

- 106 `static const am_cpu_timing_cell_t` constants (Table 8-4 AND/OR
  base + Table 8-1 EA composition), 106 `timing_publish_cell(...)`
  calls, 106 row-gate flips
- New suite `tests/machine/test_cpu_timing_and_or.c`: all 106 forms
- A 42-form representative extension of `test_cpu_timing_access_count.c`
  (`test_match_rows_b4`)

### Excluded

- EOR — genuinely different shape, deferred to its own batch B5
  (Section 15)
- CMP/CMPA — different Table 8-4 row shape, batch B6
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Raspberry Pi 4 / bare-metal target work
- Adding AND's own missing B/W `pcdi` addressing forms — out of scope
  for a data-attachment Release; this batch attaches data to whatever
  addressing-mode surface already exists

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Tables 8-1 and 8-4. R0328/R0329's own composition mechanism and
opcode-encoding convention, both reused unchanged and re-verified
against AND's/OR's own code before use.

---

# 6. Inputs

- M68000 User's Manual, Table 8-4's "AND" and "OR" rows and Table 8-1
  in full, transcribed in F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).

---

# 7. Outputs

- 106 forms publishing real `EXACT` timing data.
- 296 new checks across the two new/extended suites (212 exposure +
  84 cross-check).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`,
  and the test tree.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_and_or.c           (NEW FILE — 106-form exposure suite)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b4, 42 forms)

src/machine/
    am_cpu.c    (106 constants, 106 publish calls, 106 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_and_or executable + verify wiring)

releases/R0330_CPU_Instruction_Timing_And_Or/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 9. Acceptance Criteria

R0330 is complete when:

- all 106 forms publish `kind == EXACT` with the correct composed
  `n(r/w)`, verified two independent ways (hand-typed transcription
  and separate regex parse of AND's and OR's own printed rows, zero
  disagreement across both);
- the opcode-encoding convention (register operand at bits 11-9, EA
  register at bits 2-0) is confirmed against AND's and OR's own
  handler code before the test suite is written;
- the 42-form access-count cross-check confirms actual bus cycles
  equal published `r`/`w`, no divergence found for any AND/OR form;
- all pre-existing suites pass unchanged (20,016 checks before this
  Release; 20,312 after — the difference is exactly 296 new checks:
  212 exposure + 84 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty, including
  `include/aminds/am_cpu.h`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 296, all passing. Given
`AND.L #imm,D1` executed, `cpu.last_instruction_timing` now reads
`{ EXACT, 16, 3, 0 }` — the same bumped-base-plus-immediate-EA shape
ADD.L #imm,Dn established at R0328 — where before this Release it read
`{ UNAVAILABLE, 0, 0, 0 }`.

---

# 11. Validation

- **Host-Side Automated Validation:** the two suites of Section 9, the
  full regression, and the static allocation check — see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). Surveyed AND (52 handlers)
  and OR (54 handlers) with function-definition-verified extraction
  (learning B3's own lesson: a broad string match can find spurious
  comment-only hits). Found AND's own pre-existing PC-relative
  asymmetry and confirmed it as historical, not a defect. Surveyed
  EOR too, found its shape genuinely different, and deferred it to its
  own batch rather than force it into this Release. No new
  architecture, no new CPU state; not escalated.
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_and_or_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run, same reasoning
  as R0327-R0329.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first, opcode-encoding convention verified against
  AND's/OR's own code before writing the generator (applying R0328's
  own lesson). Both suites passed on their first run.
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

**Batch B5 — EOR.** Genuinely different shape from AND/OR: all 24
handlers are `handle_eor_[bwl]_dn_XX` (Dn always the source register
field; XX ranges over `{ai,al,aw,di,dn,ix,pd,pi}`, including the
self-referential `dn` case for `EOR Dn,Dn`), with no `imm`, `pcdi`,
`pcix`, or `an`-suffixed forms of any kind, and no `XX_dn` forms in
the reverse direction. Table 8-4's own EOR row is `— / 4(1/0)*** /
8(1/1)+` at Byte/Word and `— / 8(1/0)*** / 12(1/2)+` at Long, where
`***` reads "Only available effective address mode is data register
direct" for the middle column. Working hypothesis for B5's own Gate 0
to verify against the real handler code before writing any constant:
the `***`-marked cell is `EOR Dn,Dn`'s own register-only cost (cheaper
than a real memory write), architecturally consistent with ADD/SUB's
own Dn,Dn cost being cheaper than their memory-destination cost in the
very same table — but not yet checked the way B2/B3's own field
conventions were checked, and must be before any code is written.

After B5: B6 (CMP/CMPA, no write direction at all), B7–B(n) for the
remaining Section 8 tables, then the bus-wiring Release (ADR-0015).

---

# 16. Release Directory Structure

```
releases/
└── R0330_CPU_Instruction_Timing_And_Or/
    ├── R0330_CPU_Instruction_Timing_And_Or.md
    ├── specs/
    │   ├── instruction_timing_and_or_semantics.md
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
