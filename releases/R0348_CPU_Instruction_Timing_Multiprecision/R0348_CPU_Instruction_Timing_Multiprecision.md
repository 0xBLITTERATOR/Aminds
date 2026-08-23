# Release R0348
## CPU Instruction Timing — Data Batch B14 (Table 8-11, Multiprecision)

**Release ID:** R0348
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — twenty-fourth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

**Model actually in force (Gate Model Policy rule 14):** **Opus**, set
by Francesco at the CLI — a recorded deviation from rule 11's Sonnet
default, his choice, not a self-escalation.

---

# 1. Purpose

R0348 attaches Table 8-11 — ADDX, SUBX, CMPM, ABCD, SBCD, 19 rows —
closing the table, and discharges the placeholder-swap obligation
R0347 handed forward.

---

# 2. Gate 0

## 2.1 Table 8-11 as printed

| Instruction | Size | op Dn,Dn | op M,M |
|---|---|---|---|
| ADDX | Byte, Word | 4(1/0) | 18(3/1) |
| | Long | 8(1/0) | 30(5/2) |
| CMPM | Byte, Word | — | 12(3/0) |
| | Long | — | 20(5/0) |
| SUBX | Byte, Word | 4(1/0) | 18(3/1) |
| | Long | 8(1/0) | 30(5/2) |
| ABCD | Byte | 6(1/0) | 18(3/1) |
| SBCD | Byte | 6(1/0) | 18(3/1) |

## 2.2 The surface matches the table's own "—"

| Family | Register forms | Memory forms | Rows |
|---|---|---|---|
| ADDX | `_b`, `_w`, `_l` | `_b_pd`, `_w_pd`, `_l_pd` | 6 |
| SUBX | `_b`, `_w`, `_l` | `_b_pd`, `_w_pd`, `_l_pd` | 6 |
| CMPM | **none** | `_b`, `_w`, `_l` | 3 |
| ABCD | `abcd` | `abcd_pd` | 2 |
| SBCD | `sbcd` | `sbcd_pd` | 2 |

The `op M,M` column is predecrement-only on the MC68000, which is
exactly what the `_pd` handlers hold. CMPM has no register column at
all — it exists only as `(An)+,(An)+` — and the table prints "—"
beside its three M,M cells accordingly.

## 2.3 Every one of the 19 forms matches

All 19 handlers were surveyed programmatically for their real access
shape before any constant was written. **All 19 match their documented
`r`/`w` exactly** — no exception-list entry, no numbered convention, no
disclosed simplification, no transcription flag.

That is worth stating plainly rather than passing over. After TAS's
indivisible bus cycle (S-2), MOVEM's extra word (S-3), and five
separate prefetch entries (X-P1, X-P8 through X-P12), a table whose
printed figures are simply true of the model as written is a result,
not an absence of one — and it is evidence that the divergences
recorded elsewhere are specific findings rather than a systematic
drift.

## 2.4 Verdict

Fixed cells, existing mechanism, nothing new. No Class, no mechanism,
no CPU state, no ADR, no Gate 2 escalation.

---

# 3. The Placeholder-Swap Obligation, Discharged

`CMPM.W (An)+,(An)+` had been the "still un-attached form" placeholder
since R0343, in four call sites. Attaching Table 8-11 retires it.

**Sequencing.** The 19 rows were implemented and Gate 4 run **before**
the swap. It failed exactly as predicted — two hard failures in
`test_cpu_timing_exposure.c` and, run directly, one more in
`test_cpu_timing_access_count.c`. Observed, not assumed; same
discipline as R0338, R0342, R0343 and R0345.

**The successor was constrained, not arbitrary.** The trapped-form test
needs an operand access that really faults at an odd address, and a
**byte** access never does — so the successor had to be a word or long
memory form still gated `0`. That requirement, first surfaced at R0343,
is now recorded in the test's own comment so the next batch does not
have to rediscover it.

**Successor: `MULU.W (An),D0`** (`handle_mulu_w_ai`,
`AM_CPU_OPCODE_MULU_W_AI_MATCH = 0xC0D0`). Chosen for **longevity**: it
belongs to Table 8-4's starred MULU/MULS/DIVU/DIVS residue, which is
the last batch the campaign has left. Every other candidate — Table
8-12's memory forms, MOVEP — would have been retired sooner and forced
another swap. Confirmed gated `0` both before and after this Release.

---

# 4. Scope

### Included

- 19 `static const am_cpu_timing_cell_t` constants
- 19 `timing_publish_cell(...)` calls, each after the handler's single
  `cpu->pc +=` — the success path; predecrement transfers that end in
  an Address Error return earlier and are left to the central publisher
- 19 row-gate flips
- New suite `tests/machine/test_cpu_timing_multiprecision.c` (38 checks)
- `test_cpu_timing_access_count.c` extended with `test_match_rows_b14`
  (all 19 forms, 38 checks)
- **The disclosed placeholder swap** (Section 3), four call sites

### Excluded

- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Tables 8-12, 8-13, Table 8-4's starred residue, ILLEGAL — future
  batches
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326) — Decision 1. R0325's Research record,
finding F-10 (Table 8-11). R0343's placeholder reservation discipline
and R0345's word-or-long constraint on the successor.

---

# 6. Outputs

- 19 dispatch rows publishing real `EXACT` timing data — **Table 8-11
  closed**.
- The placeholder-swap obligation discharged, with a successor chosen
  to survive until the campaign's final batch.
- 76 new checks (38 exposure + 38 cross-check), all first-run clean.
- Zero regressions; `include/aminds/am_cpu.h` untouched.

---

# 7. Deliverables

```
tests/machine/
    test_cpu_timing_multiprecision.c   (NEW — 38 checks)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b14;
                                         plus the disclosed swap)
    test_cpu_timing_exposure.c         (the disclosed swap, 3 call sites)

src/machine/
    am_cpu.c    (19 constants, 19 publish calls, 19 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_multiprecision executable + verify wiring)

releases/R0348_CPU_Instruction_Timing_Multiprecision/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 8. Acceptance Criteria

R0348 is complete when:

- all 19 real access shapes are measured, not assumed, and the
  all-match result is recorded as a finding rather than silence;
- the placeholder swap is preceded by an actual Gate 4 failure, and the
  successor satisfies the word-or-long constraint with its reason
  recorded in the test itself;
- 23,105 checks before this Release; 23,181 after — exactly 76 new;
- `check_no_dynamic_allocation.sh` passes;
- the Section 7 zero-diff list is empty.

---

# 9. Observable Result

`ADDX.L −(A1),−(A0)` now publishes `{ EXACT, 30, 5, 2 }`;
`CMPM.L (A0)+,(A1)+` publishes `{ EXACT, 20, 5, 0 }`; `ABCD D1,D0`
publishes `{ EXACT, 6, 1, 0 }`. Each really performs exactly the
documented access. Before this Release all 19 read
`{ UNAVAILABLE, 0, 0, 0 }`.

---

# 10. Validation

- **Host-Side Automated Validation:** see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 11. Gate Evaluation

- **Gate 0 — Release Planning** (Opus). Surveyed all 19 handlers for
  real access; confirmed the surface against the table's own "—"
  pattern; selected the placeholder successor against the word-or-long
  constraint and for maximum longevity. Not escalated.
- **Gate 1 — Specification Approval** (Opus): this document plus the
  three `specs/` files.
- **Gate 2 — Architecture Review**: not run. Section 2.4 records why.
- **Gate 3 — Implementation Readiness** (Opus, main session):
  implementation, then Gate 4 before the swap to observe the failure.
- **Gate 4 — Dual-Layer Validation** (Opus; Host-Side; Target N/A):
  clean out-of-tree build, before and after the swap.
- **Gate 5 — Release Freeze** (Opus).

---

# 12. Out of Scope

Everything in Section 4's Excluded list.

---

# 13. Next Release

**Table 8-12 (Miscellaneous)** — 65 rows, the campaign's largest
remaining table. It carries R0326 Sec 8.3's **third and last**
quarantined cell: **RTR, printed 20(2/0)**, which that section judges
*semantically impossible* — RTR must read at least four words (opcode,
CCR word, PC high, PC low), so `r = 2` cannot be right — with proposed
value **20(5/0)**, matching RTS's 16(4/0) zero-idle pattern plus the
CCR word. That will be **X-C5**, and unlike MOVEM's two it is flagged
on semantic grounds rather than column-pattern grounds, so its
corroboration should come from the handler's own read count.

Table 8-12 also holds the six ANDI/EORI/ORI-to-CCR/SR forms deferred
from R0334, and R0326's noted-but-unflagged asymmetry between MOVE to
CCR 12(1/0) and MOVE to SR 12(2/0) — to be rolled out as printed with
the asymmetry noted, per that section's own instruction.

After it: Table 8-13 (MOVEP, 4 rows), Table 8-4's starred residue
(MULU/MULS/DIVU/DIVS, 43 rows, Class M — **and the batch that finally
retires the `MULU.W (An)` placeholder**), and ILLEGAL.

---

# 14. Release Directory Structure

```
releases/
└── R0348_CPU_Instruction_Timing_Multiprecision/
    ├── R0348_CPU_Instruction_Timing_Multiprecision.md
    ├── specs/
    │   ├── instruction_timing_multiprecision_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/README.md
    ├── host/validation_report_template.md
    ├── target/NOT_APPLICABLE.md
    ├── docs/README.md
    └── src/README.md
```
