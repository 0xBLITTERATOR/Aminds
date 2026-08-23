# Release R0345
## CPU Instruction Timing — Data Batch B11 (Table 8-9, Conditional)

**Release ID:** R0345
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — twenty-first Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

**Model actually in force (Gate Model Policy rule 14):** **Opus**, set
by Francesco at the CLI. Rule 11's default for a data batch is Sonnet;
CLI selection is Francesco's own channel and takes precedence, so this
is a recorded deviation chosen by him, not a self-escalation.

---

# 1. Purpose

R0345 attaches Table 8-9's 18 remaining dispatch rows — BRA, BSR and
the sixteen DBcc forms — closing the table R0326's proof set opened
with Bcc. It adds **three new exception-list entries (X-P8, X-P9,
X-P10)** and carries **one disclosed correction to a frozen R0326
test**, both of which R0326 itself anticipated in writing.

---

# 2. Gate 0

## 2.1 Table 8-9 as printed

| Instruction | Displacement | Branch Taken | Branch Not Taken |
|---|---|---|---|
| Bcc | Byte | 10(2/0) | 8(1/0) |
| | Word | 10(2/0) | 12(2/0) |
| BRA | Byte | 10(2/0) | — |
| | Word | 10(2/0) | — |
| BSR | Byte | 18(2/2) | — |
| | Word | 18(2/2) | — |
| DBcc | cc true | — | 12(2/0) |
| | cc false, count not expired | 10(2/0) | — |
| | cc false, counter expired | — | 14(3/0) |

Bcc's three cells were attached at R0326. This Release takes the rest.

## 2.2 DBcc: three outcome-dependent cells, differing in `r` as well as `n`

`resolve_dbcc` — the single shared function all sixteen DBcc handlers
delegate to — was read in full. It has **exactly three success paths**,
and they map one-to-one onto the three printed cells:

| Path in `resolve_dbcc` | Printed cell |
|---|---|
| `if (condition_true) { pc = base + 2; return; }` | cc true — 12(2/0) |
| `new_low != 0xFFFF` → `pc = base + displacement` | cc false, count not expired — 10(2/0) |
| `else` → `pc = base + 2` | cc false, counter expired — 14(3/0) |

This is the outcome-dependent `EXACT` selection R0341 established for
Scc, extended from two constants to three. One difference matters:
Scc's two cells differed only in `n`, so its `r`/`w` were invariant.
DBcc's differ in **`r` too** — 2, 2, 3 — so the selection is not merely
cosmetic; picking the wrong cell would misreport bus cycles, not just
clocks.

## 2.3 BRA and BSR: one cell for two displacement forms, and what follows

Table 8-9 prints the **same** cell for Byte and Word displacement — BRA
10(2/0) both, BSR 18(2/2) both — so each needs one constant, not two.
Reading `handle_bra` and `handle_bsr` shows why that has a consequence:
a byte-displacement branch carries its displacement inside the opcode
and reads **no extension word**, while the word form reads one.

| Form | Documented | Real |
|---|---|---|
| BRA.W | 10(2/0) | (2/0) — matches |
| **BRA.B** | 10(2/0) | **(1/0) — one read short** |
| BSR.W | 18(2/2) | (2/2) — matches |
| **BSR.B** | 18(2/2) | **(1/2) — one read short** |
| DBcc cc true | 12(2/0) | (2/0) — matches |
| DBcc branch taken | 10(2/0) | (2/0) — matches |
| **DBcc counter expired** | 14(3/0) | **(2/0) — one read short** |

All three shortfalls are S-1's fetch-ahead — the same phenomenon
R0326's X-P1 already records for Bcc.B, and the helper that asserts it
(`expect_recorded_difference`) already carries the correct S-1 wording,
so unlike TAS at R0340 no new helper was needed.

## 2.4 Why these are new numbered entries and not X-P1

R0326's own exception list reads:

> | X-P1 | Bcc.B taken; **BRA.B (if resolver-shared)** | 10(2/0) | (1/0) | −1 read … |

The condition is explicit, and it is **false**: `handle_bra` does not
call `resolve_conditional_branch` (R0021 deliberately duplicated the
computation rather than modify R0020's frozen handler — a fact R0326
verified at its own Gate 3). Folding BRA.B into X-P1 would quietly
change what a frozen record asserts. The three cases are therefore
recorded as **X-P8** (BRA.B), **X-P9** (BSR.B) and **X-P10** (DBcc
counter expired), each citing X-P1's anticipation.

## 2.5 Verdict

Existing mechanism throughout: outcome-dependent `EXACT` selection
(R0341's pattern), the existing `timing_publish_cell`, and Class P's
existing exception-list framework. No new Class, no new mechanism, no
new CPU state, no ADR, no Gate 2 escalation.

---

# 3. The Disclosed Correction to a Frozen R0326 Test

`test_cpu_timing_exposure.c` carried
`test_bra_is_not_part_of_the_proof_set`, asserting that BRA reads
`UNAVAILABLE`. Its own comment named this Release as its expiry
condition:

> "So BRA's rows keep publishes_timing = 0 and read UNAVAILABLE **until
> the flow-control batch attaches Table 8-9's own BRA rows.**"

Gate 4 was run before touching it, and it failed exactly as written —
two hard failures, observed rather than assumed.

The correction is **not** a placeholder swap. Unlike R0327/R0338/R0342,
BRA is not an arbitrary stand-in here: it is the test's subject, and
the architectural fact it pins down — that `handle_bra` and the Bcc
resolver are separate paths — is still true and still worth asserting.
The test was therefore rewritten rather than retargeted or deleted:
renamed `test_bra_publishes_its_own_row_not_the_resolver_s`, it now
asserts that BRA publishes Table 8-9's own BRA cell **from
`handle_bra`'s own body**, and that both displacement forms yield the
same 10(2/0) because BRA — unlike Bcc — has no not-taken case at all.
The original comment is retained with an R0345 update appended, so a
reader still meets R0326's reasoning.

---

# 4. Scope

### Included

- 5 constants: `k_timing_bra`, `k_timing_bsr`,
  `k_timing_dbcc_cc_true`, `k_timing_dbcc_branch_taken`,
  `k_timing_dbcc_expired`
- 5 publish sites: one each in `handle_bra` and `handle_bsr` (success
  path only — **not** on BSR's Address-Error trapped path, which the
  central publisher owns), three in `resolve_dbcc`
- 18 row-gate flips (BRA, BSR, 16 DBcc)
- New suite `tests/machine/test_cpu_timing_conditional.c` — 49
  reachable forms, 98 checks
- `test_cpu_timing_access_count.c` extended with `test_match_rows_b11`
  (32 forms) and `test_conditional_exception_list` (17 forms), 96 checks
- The disclosed correction of Section 3

### Excluded

- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- **No placeholder swap** — `CMPM.W (An)+,(An)+` (Table 8-11) is
  untouched and remains gated 0
- Tables 8-10 onward — future batches
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326) — Decision 1 and Class P. R0325's Research
record, finding F-10 (Table 8-9). R0341's outcome-dependent selection
pattern (Scc), here extended to three cells. R0326's X-P1 and its own
`expect_recorded_difference` helper, reused unchanged.

---

# 6. Outputs

- 18 dispatch rows publishing real `EXACT` timing data — **Table 8-9
  closed** (32/32 rows, counting R0326's own 14 Bcc).
- Three new exception-list entries: X-P8, X-P9, X-P10.
- 194 new checks (98 exposure + 96 cross-check).
- Zero regressions; `include/aminds/am_cpu.h` untouched.

---

# 7. Deliverables

```
tests/machine/
    test_cpu_timing_conditional.c      (NEW — 98 checks)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b11 +
                                         test_conditional_exception_list)
    test_cpu_timing_exposure.c         (the disclosed correction, Section 3)

src/machine/
    am_cpu.c    (5 constants, 5 publish sites, 18 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_conditional executable + verify wiring)

releases/R0345_CPU_Instruction_Timing_Conditional/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 8. Acceptance Criteria

R0345 is complete when:

- `resolve_dbcc`'s three success paths are mapped to the three printed
  cells by reading its body, not by assuming the mapping;
- all three new divergences are proven by measurement and recorded as
  numbered entries rather than folded into X-P1;
- the frozen-test correction is made only after an actual Gate 4
  failure, and preserves R0326's own architectural assertion;
- 22,555 checks before this Release; 22,749 after — exactly 194 new;
- `check_no_dynamic_allocation.sh` passes;
- the Section 7 zero-diff list is empty.

---

# 9. Observable Result

`DBNE D0,disp` with the condition false and `D0` low word non-zero
publishes `{ EXACT, 10, 2, 0 }`; with `D0` low word zero,
`{ EXACT, 14, 3, 0 }`; with the condition true, `{ EXACT, 12, 2, 0 }`.
`BRA.B` and `BRA.W` both publish `{ EXACT, 10, 2, 0 }`. Before this
Release all 18 rows read `{ UNAVAILABLE, 0, 0, 0 }`.

---

# 10. Validation

- **Host-Side Automated Validation:** see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 11. Gate Evaluation

- **Gate 0 — Release Planning** (Opus). Mapped `resolve_dbcc`'s three
  paths to the three printed cells by direct reading; established the
  byte/word divergence for BRA/BSR from the handlers' own bodies;
  determined that X-P1's own conditional wording excludes BRA.B and
  that new numbered entries were therefore required. Not escalated.
- **Gate 1 — Specification Approval** (Opus): this document plus the
  three `specs/` files.
- **Gate 2 — Architecture Review**: not run. Section 2.5 records why.
- **Gate 3 — Implementation Readiness** (Opus, main session):
  implementation, then Gate 4 run before touching the frozen R0326 test
  so its failure was observed rather than assumed.
- **Gate 4 — Dual-Layer Validation** (Opus; Host-Side; Target N/A):
  clean out-of-tree build, before and after the correction.
- **Gate 5 — Release Freeze** (Opus).

---

# 12. Out of Scope

Everything in Section 4's Excluded list.

---

# 13. Next Release

**Table 8-10 (JMP, JSR, LEA, PEA, MOVEM)** — 56 rows. Its own new axis:
MOVEM's printed cost is **count-dependent on the number of registers
moved** (`n` = registers in the mask), a second instance of the
computed-`n` shape R0343 established for shifts, and one ADR-0014
Decision 4 names alongside it (`12+4n`). Verify against the real MOVEM
handlers how the mask is counted before assuming the formula composes.
The placeholder-swap obligation still rides on `CMPM.W (An)+,(An)+`
(Table 8-11) and is not due here.

---

# 14. Release Directory Structure

```
releases/
└── R0345_CPU_Instruction_Timing_Conditional/
    ├── R0345_CPU_Instruction_Timing_Conditional.md
    ├── specs/
    │   ├── instruction_timing_conditional_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/README.md
    ├── host/validation_report_template.md
    ├── target/NOT_APPLICABLE.md
    ├── docs/README.md
    └── src/README.md
```
