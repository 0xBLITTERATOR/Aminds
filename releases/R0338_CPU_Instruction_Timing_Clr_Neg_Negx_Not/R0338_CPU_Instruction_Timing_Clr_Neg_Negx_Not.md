# Release R0338
## CPU Instruction Timing — Data Batch B8, First Slice (CLR/NEG/NEGX/NOT)

**Release ID:** R0338
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — fourteenth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0338 is the eighth data-rollout batch under ADR-0014: batch B8's own
first slice, attaching Table 8-6's "CLR", "NEG", "NEGX", and "NOT"
rows to all 96 dispatch rows those four mnemonics share. This is the
first Release in the campaign to leave Table 8-5 behind — B7's own
five slices (R0333-R0337) closed it entirely. No new mechanism, no new
CPU state, no ADR.

---

# 2. Architectural Rationale

Table 8-6 (Single Operand Instructions) lists eight mnemonics: CLR,
NBCD, NEG, NEGX, NOT, Scc, TAS, TST. This Release's own Gate 0 scoped
the smallest clean slice: CLR, NEG, NEGX, and NOT print byte-for-byte
IDENTICAL values at every size (`Register` B/W=`4(1/0)`, L=`6(1/0)`;
`Memory` B/W=`8(1/1)+`, L=`12(1/2)+`) — the same relationship AND/OR
shared at Table 8-4 (R0330/B4) and most of Table 8-5's own
plain-immediate family shared (R0334/B7 slice 2), and structurally the
simplest of Table 8-6's own eight mnemonics: a genuine two-way
`Register`/`Memory` split, uniform across all four, with no
condition-outcome axis (unlike Scc), no atomic-cycle memory cost
(unlike TAS), and no read-only shape (unlike TST) to complicate the
composition formula.

This Release's own Gate 0 confirmed, directly against real handler
code, that single-operand memory forms perform a REAL destination
read — even when the read's own result is discarded, as CLR's own is
(`handle_clr_b_ai` reads the destination into a variable named
`discarded`, with an explicit comment citing the M68000's own
documented behaviour: "real hardware performs this read before the
write for a memory destination") — followed by a real write. This is
the same read-modify-write bus shape ADD/SUB/AND/OR's own memory forms
had at Table 8-4, confirming the `Memory` column's own composition
formula (base + Table 8-1 EA) applies unchanged.

This Release's own Gate 0 also confirmed the register-form handler
naming is genuinely different from every mnemonic this campaign has
attached from Table 8-4 or Table 8-5: the bare size suffix
(`handle_clr_b`, not `handle_clr_b_dn`) IS the register form, since a
single-operand instruction has only one operand to select at all — not
a "which of two operands is the register" question the way every
prior mnemonic's own naming reflected. This was confirmed directly
before writing the generator, not assumed to carry the "_dn" suffix
convention forward.

**Disclosed correction, required by this Release's own scope:** three
pre-existing tests in `test_cpu_timing_exposure.c` and
`test_cpu_timing_access_count.c` used `CLR.W` as their own worked
example of a "still un-attached form" (a form whose dispatch row
remains gated `0`/`UNAVAILABLE`), following the precedent
`test_cpu_timing_exposure.c` itself documents from R0327 (where
`MOVE.L (An),Dn` was swapped away for the same reason once B1 attached
it). Since this Release attaches CLR's own dispatch rows, all three
uses were swapped to `TST.W` — a Table 8-6 mnemonic this Release
deliberately does not attach, confirmed still gated `0` before the
swap. This is disclosed here, in the Release Document itself, exactly
as the precedent from R0327 was.

---

# 3. Engineering Goal

Attach real, doubly-verified `n(r/w)` data to all 96 CLR.B/W/L,
NEG.B/W/L, NEGX.B/W/L, and NOT.B/W/L dispatch rows, flip their row
gates, and prove both that the composed data matches Table 8-6 and
that a representative sample of the handlers' actual bus cycles —
covering every addressing mode for all four mnemonics — match what is
published.

---

# 4. Scope

### Included

- 96 `static const am_cpu_timing_cell_t` constants: 12 standalone
  `Register` values (CLR/NEG/NEGX/NOT at B/W/L) and 84 `Table 8-6
  Memory base + Table 8-1 EA` compositions
- 96 `timing_publish_cell(...)` calls, 96 row-gate flips
- New suite `tests/machine/test_cpu_timing_clr_neg_negx_not.c`: all 96
  forms (192 checks)
- A representative-sample extension of
  `test_cpu_timing_access_count.c` (`test_match_rows_b8`), 32 forms
  (64 checks) — every addressing mode covered at least once for all
  four mnemonics, spread across sizes
- The disclosed correction described in Section 2: three
  `CLR.W`-as-unattached-example uses swapped to `TST.W` across
  `test_cpu_timing_exposure.c` (two tests) and
  `test_cpu_timing_access_count.c` (one test)

### Excluded

- NBCD, Scc, TAS, TST — the remaining Table 8-6 mnemonics, later
  B8-family slices (Scc in particular flagged for its own dedicated
  slice given a possible Gate 2 escalation question over its own
  condition-outcome-based timing variance)
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Table 8-6's CLR/NEG/NEGX/NOT rows and Table 8-1. R0328's own `ea`
composition mechanism, reused directly for the `Memory` column.

---

# 6. Inputs

- M68000 User's Manual, Table 8-6's "CLR", "NEG", "NEGX", and "NOT"
  rows and Table 8-1 in full, transcribed in F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).
- `handle_clr_b`, `handle_clr_b_ai`, `handle_not_b_ai`, `handle_neg_l`'s
  own actual source code — the primary evidence this Release's own
  composition formula and register-field convention were confirmed
  against.

---

# 7. Outputs

- 96 forms publishing real, doubly-verified `EXACT` timing data — CLR,
  NEG, NEGX, and NOT reach 100% timing-data coverage of their own
  existing dispatch-table surface.
- 256 new checks across the two new/extended suites (192 exposure + 64
  cross-check).
- Zero regressions outside the disclosed correction; zero diff outside
  `am_cpu.c`, `CMakeLists.txt`, the test tree, and
  `test_cpu_timing_exposure.c`'s own disclosed swap.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_clr_neg_negx_not.c  (NEW FILE — 96-form exposure suite)
    test_cpu_timing_access_count.c      (extended — test_match_rows_b8, 32-form sample;
                                          plus the disclosed CLR->TST swap)
    test_cpu_timing_exposure.c          (disclosed correction — CLR->TST swap, two tests)

src/machine/
    am_cpu.c    (96 constants, 96 publish calls, 96 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_clr_neg_negx_not executable + verify wiring)

releases/R0338_CPU_Instruction_Timing_Clr_Neg_Negx_Not/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 9. Acceptance Criteria

R0338 is complete when:

- all 96 forms publish `kind == EXACT` with the correct `n(r/w)`,
  verified: (1) two independently-implemented computation paths over
  Table 8-6's CLR/NEG/NEGX/NOT rows and Table 8-1, zero disagreement
  across all 96 cells; (2) direct inspection of `handle_clr_b_ai`
  confirming the real-read-then-real-write memory-form shape;
- the register-form naming convention (bare size suffix, no operand
  suffix) is confirmed against real handler code before the test
  suites are written;
- the access-count cross-check covers every CLR/NEG/NEGX/NOT
  addressing mode at least once, spread across sizes;
- the disclosed correction (CLR.W → TST.W in three pre-existing tests)
  is applied, confirmed necessary (CLR.W's own row gate flips to `1u`
  by this Release), and confirmed sufficient (TST.W remains gated `0u`
  after this Release);
- all pre-existing suites pass unchanged apart from the disclosed
  correction (21,122 checks before this Release; 21,378 after — the
  difference is exactly 256 new checks: 192 exposure + 64 cross-check;
  the disclosed correction changes no check COUNT, only which opcode
  three existing checks exercise);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty except for
  `test_cpu_timing_exposure.c`'s own disclosed correction.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 256, all passing. Given
`CLR.L D0` executed, `cpu.last_instruction_timing` now reads
`{ EXACT, 6, 1, 0 }` — the standalone `Register` value — where before
this Release it read `{ UNAVAILABLE, 0, 0, 0 }`. CLR, NEG, NEGX, and
NOT now reach 100% timing-data coverage of their own existing
dispatch-table surface.

---

# 11. Validation

- **Host-Side Automated Validation:** the two suites of Section 9, the
  disclosed correction, the full regression, and the static allocation
  check — see `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). Surveyed all eight Table 8-6
  mnemonics' own handler counts and shapes, confirmed CLR/NEG/NEGX/NOT
  share byte-for-byte identical printed values and the simplest
  two-way `Register`/`Memory` split, confirmed the real-read-then-
  write memory-form shape and the bare-size register-form naming
  convention against real code, before writing any spec text or
  constant. **Discovered mid-Gate 0** that three pre-existing tests
  use `CLR.W` as their own worked "still un-attached" example, exactly
  as R0327's own precedent predicted would eventually happen again —
  scoped the disclosed correction into this Release rather than
  treating it as a surprise at Gate 4. No new architecture, no new CPU
  state; not escalated.
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_clr_neg_negx_not_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run, same reasoning
  as R0327-R0337 — this is a data-attachment question resolved by
  primary-source and code inspection, not an architectural one.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first. Both new suites passed on their first run —
  192/192 and 64/64. The disclosed correction's own three tests
  initially FAILED (as expected — CLR.W's own row gate had just
  flipped to `1u`), confirming the correction was actually necessary
  before it was applied; all three passed cleanly after the TST.W
  swap.
- **Gate 4 — Dual-Layer Validation** (Sonnet; Host-Side; Target N/A):
  full regression re-run independently in a clean out-of-tree build,
  twice — once revealing the three pre-existing failures, once
  confirming the fix.
- **Gate 5 — Release Freeze** (Sonnet).

---

# 13. Freeze Conditions

As every prior Release, plus the disclosed correction documented in
Section 2 and Section 9.

---

# 14. Out of Scope

Everything in Section 4's Excluded list.

---

# 15. Next Release

**Batch B8, second slice.** The remaining Table 8-6 mnemonics: NBCD
(Byte-only, `Register`=`6(1/0)`, `Memory`=`8(1/1)+` — its own single-
size shape needs its own row-count check, though its own naming
convention likely matches TAS's own bare-form-for-register pattern,
confirmed at R0338's own Gate 0 by inspecting `handle_nbcd`); TAS
(Byte-only, `Register`=`4(1/0)`, `Memory`=`14(2/1)+` — an unusually
high memory cost versus CLR/NEG/NOT's own `8(1/1)+`, consistent with
the 68000's own documented indivisible read-modify-write cycle for
TAS, to be verified against real handler code rather than assumed a
transcription anomaly); TST (read-only at every size, `Register`=
`4(1/0)`, `Memory`=`4(1/0)+` at BOTH B/W and Long — no "double for
Long" pattern the CLR-family shows, consistent with TST performing no
write — **now itself the pre-existing-tests' own "unattached form"
example after this Release's own disclosed correction, so B8's own
second slice must repeat the exact same disclosure-and-swap exercise
this Release just performed, moving the example to a mnemonic TST's
own attaching batch does not touch**); Scc (varies by **condition
outcome**, not operand size — `Byte, False`=`4(1/0)`/`8(1/1)+`,
`Byte, True`=`6(1/0)`/`8(1/1)+` — a genuinely new axis of variation
for a data-rollout batch, needing its own careful Gate 0 to determine
whether the model's own per-row static cell can represent an
outcome-dependent value at all, or whether accurate Scc publication is
a new-mechanism question warranting Gate 2 escalation). Given TST's
own now-confirmed role as the "still un-attached" example in two test
files, B8's own second slice should either scope TST last among the
remaining four, or select yet another still-gated-0 mnemonic as the
next placeholder before TST itself is attached.

---

# 16. Release Directory Structure

```
releases/
└── R0338_CPU_Instruction_Timing_Clr_Neg_Negx_Not/
    ├── R0338_CPU_Instruction_Timing_Clr_Neg_Negx_Not.md
    ├── specs/
    │   ├── instruction_timing_clr_neg_negx_not_semantics.md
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
