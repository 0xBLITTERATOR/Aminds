# Release R0329
## CPU Instruction Timing — Data Batch B3 (SUB / SUBA)

**Release ID:** R0329
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — fifth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0329 is the third data-rollout batch under ADR-0014: batch B3,
attaching Table 8-4's "SUB" row — composed with Table 8-1's Effective
Address Calculation Times, per Section 8's own "+" rule — to all 78
SUB.B/W/L and SUBA.W/L dispatch rows. Unlike ADD/ADDA (R0326/R0328),
no SUB/SUBA form had been attached by any prior Release, so this batch
is complete: every SUB/SUBA dispatch row now publishes real timing
data. No new mechanism, no new CPU state, no ADR.

---

# 2. Architectural Rationale

None new. This Release exercises R0328's own composition mechanism
unchanged, applied to a distinct mnemonic whose Table 8-4 row happens
to be numerically identical to ADD/ADDA's — confirmed by direct
comparison of both rows' printed text (not assumed by mnemonic
analogy; see Section 9). The opcode-encoding convention R0328's own
Gate 3 discovered (the register operand is fixed at bits 11-9
regardless of direction; the EA's own register, if any, is always at
bits 2-0) was re-verified directly against SUB's own handler code
before this Release's test suite was written, rather than assumed to
transfer from ADD — and it did transfer unchanged. First-run result:
**zero failures**, the first data batch since B1 with no authoring
correction needed.

---

# 3. Engineering Goal

Attach real, triple-verified `n(r/w)` data to all 78 SUB.B/W/L and
SUBA.W/L dispatch rows, flip their row gates, and prove both that the
composed data matches Table 8-4+8-1 and that the handlers' actual bus
cycles match what is published — zero diff outside
`src/machine/am_cpu.c` and the test tree.

---

# 4. Scope

### Included

- 78 `static const am_cpu_timing_cell_t` constants (Table 8-4 SUB base
  + Table 8-1 EA composition), 78 `timing_publish_cell(...)` calls, 78
  row-gate flips
- New suite `tests/machine/test_cpu_timing_sub.c`: all 78 forms
- A 26-form representative extension of `test_cpu_timing_access_count.c`
  (`test_match_rows_b3`), covering both `**`-bump trigger cases at
  every size, every addressing-mode family in both directions, and
  four SUBA source modes

### Excluded

- AND/OR/EOR, CMP/CMPA — different Table 8-4 rows, later batches (B4,
  B5)
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Tables 8-1 and 8-4. R0328's own composition mechanism and opcode-
encoding convention, both reused unchanged and re-verified against
SUB's own code before use.

---

# 6. Inputs

- M68000 User's Manual, Table 8-4's "SUB" row and Table 8-1 in full,
  transcribed in F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).

---

# 7. Outputs

- 78 forms publishing real `EXACT` timing data — SUB/SUBA's own
  addressing-mode surface is now 100% attached.
- 208 new checks across the two new/extended suites (156 exposure +
  52 cross-check).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`,
  and the test tree.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_sub.c              (NEW FILE — 78-form exposure suite)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b3, 26 forms)

src/machine/
    am_cpu.c    (78 constants, 78 publish calls, 78 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_sub executable + verify wiring)

releases/R0329_CPU_Instruction_Timing_Sub/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list. `am_memory.*`,
`am_timing.*`, `am_machine.*`, `am_chipset.*`, `am_status.h`,
`src/hal/**`, `src/bootstrap/**`, `tests/README.md`, both `tests/*.sh`
scripts, `test_cpu_timing_move.c`, `test_cpu_timing_add.c`,
`test_cpu_timing_exposure.c`, and every other test file are unmodified.

---

# 9. Acceptance Criteria

R0329 is complete when:

- all 78 forms publish `kind == EXACT` with the correct composed
  `n(r/w)`, verified: (1) a hand-typed transcription of Table 8-4's SUB
  row and Table 8-1; (2) a separate regex parse of the same markdown
  source, independently confirming SUB's row is byte-for-byte identical
  to ADD/ADDA's printed row (`8(1/0)+ / 4(1/0)+ / 8(1/1)+` at
  Byte/Word, `6(1/0)+** / 6(1/0)+** / 12(1/2)+` at Long) — checked, not
  assumed from the mnemonics' shared shape;
- the opcode-encoding convention (register operand fixed at bits 11-9,
  EA register at bits 2-0) is confirmed against SUB's own handler code
  (`handle_sub_b_ai_dn`, `handle_sub_b_dn_ai`, `handle_sub_b_dn_pd`,
  `handle_sub_b_dn_aw`, `handle_suba_w_ai`) before the test suite is
  written;
- the 26-form access-count cross-check confirms actual bus cycles equal
  published `r`/`w`, no divergence found for any SUB/SUBA form;
- all pre-existing suites pass unchanged (19,808 checks before this
  Release; 20,016 after — the difference is exactly 208 new checks:
  156 exposure + 52 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty, including
  `include/aminds/am_cpu.h`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 208, all passing. Given
`SUB.L D1,D2` executed, `cpu.last_instruction_timing` now reads
`{ EXACT, 8, 1, 0 }` — Table 8-4's bumped SUB Long base — where before
this Release it read `{ UNAVAILABLE, 0, 0, 0 }`. SUB/SUBA's own
addressing-mode surface is now the second (after MOVE/MOVEA) to reach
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

- **Gate 0 — Release Planning** (Sonnet). Verified 78 SUB/SUBA
  handlers exist, all gated 0 (none previously attached — unlike ADD,
  no prior Release touched SUB), all structurally uniform (single
  `cpu->pc +=`, single `return AM_OK;`). No new architecture, no new
  CPU state; not escalated.
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_sub_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run, same reasoning
  as R0327/R0328.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first, informed by R0328's own Gate 3 finding —
  the opcode-encoding convention was verified against SUB's own code
  BEFORE the generator was written, not discovered by a failing first
  run. Result: 156/156 and 52/52, both clean on the first run.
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

**Batch B4 — AND/OR/EOR.** A genuinely different Table 8-4 row shape:
AND and OR each have only two columns (`op<ea>,Dn` and `op Dn,<M>` —
no `op<ea>,An` column, since there is no ANDA/ORA), and EOR carries its
own `***` restriction ("only available effective address mode is data
register direct" for its `op Dn,<M>`-shaped column, meaning EOR's
"destination" is always `Dn` — its own real shape needs checking
against the actual EOR handler set, not assumed from AND/OR's own
two-column shape). Its own Gate 0 surveys the real handler count and
confirms EOR's shape before scoping.

---

# 16. Release Directory Structure

```
releases/
└── R0329_CPU_Instruction_Timing_Sub/
    ├── R0329_CPU_Instruction_Timing_Sub.md
    ├── specs/
    │   ├── instruction_timing_sub_semantics.md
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
