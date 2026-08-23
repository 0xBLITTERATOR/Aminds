# Release R0346
## CPU Instruction Timing — Data Batch B12 (Table 8-10: JMP, JSR, LEA, PEA)

**Release ID:** R0346
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — twenty-second Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

**Model actually in force (Gate Model Policy rule 14):** **Opus**, set
by Francesco at the CLI — a recorded deviation from rule 11's Sonnet
default, his choice, not a self-escalation.

---

# 1. Purpose

R0346 attaches Table 8-10's JMP, JSR, LEA and PEA rows — 28 forms,
seven control addressing modes each. It **deliberately excludes MOVEM**,
the table's fifth mnemonic, for reasons given in Section 2.

---

# 2. Gate 0 — Scope: Why MOVEM Is Not in This Release

Table 8-10 covers five mnemonics, and it would have been natural to
take all 56 rows at once. Gate 0 found two reasons not to.

**First, MOVEM's cost is register-count-dependent** (`12+4n`, `12+8n`,
`8+4n`, `8+8n`, with `n` the number of registers in the mask). That is
the second instance of the computed-`n` shape R0343 established for
shifts — ADR-0014 Decision 4 names `12+4n` explicitly alongside `6+2n`,
so the provision is approved — but it needs its own verification of how
the mask is counted, and MOVEM adds a direction axis (register→memory
vs memory→register) with different printed cells and different legal
addressing modes per direction.

**Second, and decisively, MOVEM owns two transcription-flagged cells.**
R0326's own frozen specification quarantines them
(`specs/instruction_timing_semantics.md` Sec 8.3):

| Cell | Printed (F-10) | Anomaly | Proposed convention |
|---|---|---|---|
| MOVEM.L M→R, (An)+ | 12+8n(3+n/0) | every neighbouring long cell has 2n reads | 12+8n(3+2n/0) |
| MOVEM.W M→R, (d16,PC) | 16+4n(4n/0) | F-10 itself notes "evidently (4+n/0)" | 16+4n(4+n/0) |

Sec 8.3's rule is explicit: *"These cells may not be attached by any
batch until the User's Manual page image confirms them, or — if the
image is unobtainable — until the batch registers a numbered convention
with the proposed value below."* R0326 also states, in its proof-set
exclusions, that **"MOVEM (its batch owns the flagged cells and the
mask-popcount formula)"**.

So MOVEM's batch must either produce page-image confirmation or
register two numbered conventions. That is an architectural
record-keeping act of its own, and bundling it behind 28 unrelated
fixed-cell rows would bury it. Splitting follows Manifest Sec 6.5
(Smallest Correct Change) and the campaign's own slice precedent
(B7 ran five slices, B8 ran five).

**JMP/JSR/LEA/PEA carry none of that**: fixed cells, no formula, no
flagged cells, one uniform surface of seven control addressing modes.

---

# 3. Gate 0 — The 28 Rows

## 3.1 Surface

| Mnemonic | Modes | Rows |
|---|---|---|
| JMP | `ai`, `di`, `ix`, `aw`, `al`, `pcdi`, `pcix` | 7 |
| JSR | same | 7 |
| LEA | same | 7 |
| PEA | same | 7 |

Control addressing modes only — no `(An)+`, no `−(An)` — exactly the
columns Table 8-10 prints for these four, and exactly what the dispatch
table holds.

## 3.2 Each cell is COMPLETE

Unlike Tables 8-4 through 8-8, Table 8-10's cells already include the
effective-address time. Nothing is composed with Table 8-1 here, and no
double-entry EA derivation was needed or performed — the values are
transcribed directly.

## 3.3 Measured against the real bus: 24 match, 4 diverge

Every one of the 28 handlers was surveyed programmatically for its real
access shape before any constant was written:

| Form | Documented | Real | |
|---|---|---|---|
| JMP `(An)` | 8(2/0) | (1/0) | **−1 read** |
| JMP `(d8,An,Xn)` | 14(3/0) | (2/0) | **−1 read** |
| JMP `(d8,PC,Xn)` | 14(3/0) | (2/0) | **−1 read** |
| JSR `(An)` | 16(2/2) | (1/2) | **−1 read** |
| all other 24 | — | — | match exactly |

The deficit is uniform (one read) and its cause is S-1's fetch-ahead:
the documented count includes a prefetch of the branch target that this
model does not perform. Recorded as a single new exception-list entry,
**X-P11**, listing the four forms — the same treatment X-P7 gave TAS's
seven memory forms.

LEA and PEA match at every mode, which makes sense: neither transfers
control, so neither has a target to prefetch.

## 3.4 A printed asymmetry, noted rather than quarantined

Table 8-10 prints JMP `(d8,An,Xn)` as **14(3/0)** and JSR `(d8,An,Xn)`
as **22(2/2)**. JSR does strictly more work than JMP — same effective
address, plus a return-address push — yet documents **fewer** reads.
The same holds at `(d8,PC,Xn)`.

This is odd, and Gate 0 considered whether it belonged in R0326's
transcription-flagged quarantine. It does not: the cell is
arithmetically and semantically possible (the two mnemonics may simply
account for prefetch differently), and the F-10 research record — which
did flag two MOVEM cells in this very table — did not flag it. Adding a
flag now would be inventing suspicion the primary-source record does
not carry.

It is therefore rolled out **as printed**, with the asymmetry noted
here, in the source comment and in the test file — precisely the
treatment R0326 gave the MOVE to CCR / MOVE to SR asymmetry
(Sec 8.3's closing paragraph: *"flagged but not suspect enough to
quarantine … it rolls out as printed, with its batch noting the
asymmetry"*).

## 3.5 Verdict

Fixed cells, existing mechanism, one new Class P entry using the
existing framework and the existing `expect_recorded_difference`
helper. No new Class, no new mechanism, no new CPU state, no ADR, no
Gate 2 escalation.

---

# 4. Scope

### Included

- 28 `static const am_cpu_timing_cell_t` constants
- 28 `timing_publish_cell(...)` calls, each on the **success path only**
  — JSR and PEA push to the stack and can end in an Address Error, and
  a trapped execution's cost belongs to the entry, published centrally
  (X-C2/X-P5)
- 28 row-gate flips
- New suite `tests/machine/test_cpu_timing_jmp_jsr_lea_pea.c` (56 checks)
- `test_cpu_timing_access_count.c` extended with `test_match_rows_b12`
  (24 forms) and `test_table_8_10_prefetch_exception_list` (4 forms,
  X-P11) — 52 checks

### Excluded

- **MOVEM (28 rows)** — its own Release, for the reasons in Section 2
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- **No placeholder swap** — `CMPM.W (An)+,(An)+` (Table 8-11) untouched
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326) — Decision 1 and Class P. R0325's Research
record, finding F-10 (Table 8-10). R0326's own Sec 8.3 quarantine list
(the reason MOVEM is deferred) and its `expect_recorded_difference`
helper, reused unchanged.

---

# 6. Outputs

- 28 dispatch rows publishing real `EXACT` timing data.
- One new exception-list entry, X-P11, covering four forms.
- 108 new checks (56 exposure + 52 cross-check), all first-run clean.
- Zero regressions; `include/aminds/am_cpu.h` untouched;
  `test_cpu_timing_exposure.c` untouched.

---

# 7. Deliverables

```
tests/machine/
    test_cpu_timing_jmp_jsr_lea_pea.c  (NEW — 56 checks)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b12 +
                                         test_table_8_10_prefetch_exception_list)

src/machine/
    am_cpu.c    (28 constants, 28 publish calls, 28 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_jmp_jsr_lea_pea executable + verify wiring)

releases/R0346_CPU_Instruction_Timing_Jmp_Jsr_Lea_Pea/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 8. Acceptance Criteria

R0346 is complete when:

- the MOVEM deferral is justified against R0326's own quarantine text,
  not merely asserted as convenient scoping;
- all 28 real access shapes are measured, not assumed, and the four
  divergences are recorded as X-P11 with both halves asserted;
- the JMP/JSR asymmetry is disclosed and deliberately *not* flagged,
  with the reason given;
- 22,749 checks before this Release; 22,857 after — exactly 108 new;
- `check_no_dynamic_allocation.sh` passes;
- the Section 7 zero-diff list is empty.

---

# 9. Observable Result

`LEA (d16,An),An` now publishes `{ EXACT, 8, 2, 0 }`;
`PEA (xxx).L` publishes `{ EXACT, 20, 3, 2 }`; `JSR (An)` publishes
`{ EXACT, 16, 2, 2 }` while really performing `(1/2)` — the difference
recorded as X-P11. Before this Release all 28 read
`{ UNAVAILABLE, 0, 0, 0 }`.

---

# 10. Validation

- **Host-Side Automated Validation:** see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 11. Gate Evaluation

- **Gate 0 — Release Planning** (Opus). Read R0326's Sec 8.3 quarantine
  before scoping and found MOVEM's two flagged cells, which set the
  split; surveyed all 28 handlers programmatically for real access;
  assessed the JMP/JSR asymmetry against the quarantine criteria and
  deliberately declined to flag it. Not escalated.
- **Gate 1 — Specification Approval** (Opus): this document plus the
  three `specs/` files.
- **Gate 2 — Architecture Review**: not run. Section 3.5 records why.
- **Gate 3 — Implementation Readiness** (Opus, main session).
- **Gate 4 — Dual-Layer Validation** (Opus; Host-Side; Target N/A):
  clean out-of-tree build; both suites first-run clean.
- **Gate 5 — Release Freeze** (Opus).

---

# 12. Out of Scope

Everything in Section 4's Excluded list.

---

# 13. Next Release

**MOVEM (Table 8-10's remaining 28 rows).** That Release must, before
attaching anything:

1. **Settle the two transcription-flagged cells** — either against the
   User's Manual page image, or by registering two numbered
   conventions with R0326's own proposed values
   (`12+8n(3+2n/0)` and `16+4n(4+n/0)`). The session cannot obtain the
   page image, so the convention route is the expected one, and the
   conventions must be numbered in sequence after X-C2.
2. **Verify how the register mask is counted** against the real MOVEM
   handlers before assuming `12+4n` composes — the second computed-`n`
   axis, provided for by ADR-0014 Decision 4.
3. Handle the **direction asymmetry**: `_er_` (memory→register) has 8
   legal modes including PC-relative, `_re_` (register→memory) has 6
   including `−(An)`; the printed cells differ per direction.

---

# 14. Release Directory Structure

```
releases/
└── R0346_CPU_Instruction_Timing_Jmp_Jsr_Lea_Pea/
    ├── R0346_CPU_Instruction_Timing_Jmp_Jsr_Lea_Pea.md
    ├── specs/
    │   ├── instruction_timing_jmp_jsr_lea_pea_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/README.md
    ├── host/validation_report_template.md
    ├── target/NOT_APPLICABLE.md
    ├── docs/README.md
    └── src/README.md
```
