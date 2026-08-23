# Release R0344
## CPU Instruction Timing — Data Batch B10 (Table 8-8, Bit Manipulation)

**Release ID:** R0344
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — twentieth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

**Model actually in force (Gate Model Policy rule 14, no silent
escalation):** **Opus**, set by Francesco at the CLI. Rule 11's default
for an ordinary data batch is Sonnet; CLI selection is Francesco's own
channel and takes precedence, so this is a recorded deviation chosen by
him, not a self-escalation. No subagent was invoked.

---

# 1. Purpose

R0344 attaches Table 8-8 (Bit Manipulation) to all 68 BCHG/BCLR/BSET/
BTST dispatch rows. It is **the first batch since R0326 to publish
`MAXIMUM`, and the first ever to mix `MAXIMUM` and `EXACT` rows within
one release** — a distinction the printed table draws with a single
asterisk, and which this Release had to get right per-cell rather than
per-table.

---

# 2. Gate 0 — Which Cells Are Maxima, and Which Are Not

## 2.1 Table 8-8 as printed

| Instruction | Size | Dynamic, Register | Dynamic, Memory | Static, Register | Static, Memory |
|---|---|---|---|---|---|
| BCHG | Byte | — | 8(1/1)+ | — | 12(2/1)+ |
| | Long | 8(1/0)* | — | 12(2/0)* | — |
| BCLR | Byte | — | 8(1/1)+ | — | 12(2/1)+ |
| | Long | 10(1/0)* | — | 14(2/0)* | — |
| BSET | Byte | — | 8(1/1)+ | — | 12(2/1)+ |
| | Long | 8(1/0)* | — | 12(2/0)* | — |
| BTST | Byte | — | 4(1/0)+ | — | 8(2/0)+ |
| | Long | 6(1/0) | — | 10(2/0) | — |

\* Indicates maximum value; data addressing mode only.

**The asterisks are not uniform.** They cover the Long *register* forms
of BCHG, BCLR and BSET — six cells. **BTST's own Long forms carry no
star**, and its Byte forms carry none either. Reading the footnote as
"all Long forms are maxima" would have overclaimed nothing, but reading
it as "the whole table is starred" would have *under*claimed accuracy
on 62 rows, and publishing BTST's Long forms as `MAXIMUM` would have
been a silent, permanent accuracy regression in the data.

The physical reason is visible in the mnemonics: BCHG, BCLR and BSET
write their destination, and on real hardware the cost depends on the
bit's prior value; BTST only reads, so it has nothing to vary.

## 2.2 The classification was pre-decided, not invented here

ADR-0014 Decision 5 defines Class **M** as "tabulated maxima published
as `MAXIMUM`" and names its members explicitly: "DIVS/DIVU; **the
starred Table 8-8 long forms**; MULS/MULU unless their batch adopts the
documented exact formula." Table 8-8's starred cells were assigned to
Class M at ADR-0014's own Gate 2. This Release applies that decision;
it does not make it. No new Class, no new mechanism, no ADR, no Gate 2.

## 2.3 The dispatch surface matches the table's asymmetry exactly

All 68 handlers were surveyed programmatically:

| Form | Handler shape | Count |
|---|---|---|
| Dynamic, Register (Long) | `_dn_dn` | 4 |
| Static, Register (Long) | `_imm_dn` | 4 |
| Dynamic, Memory (Byte) | 7 modes (+2 PC-rel for BTST) | 30 |
| Static, Memory (Byte) | 7 modes (+2 PC-rel for BTST) | 30 |

Long really is register-only and Byte really is memory-only, in the
code as in the table. BTST alone carries `pcdi`/`pcix`/`imm_pcdi`/
`imm_pcix` — 20 rows against 16 for each of the others — because BTST
alone never writes, so PC-relative destinations are legal for it.

## 2.4 Access-pattern verification, all 68 handlers

| Group | Measured shape |
|---|---|
| Register forms (Long) | no data access; static adds one extension-word read |
| BCHG/BCLR/BSET memory (Byte) | exactly one `read8` + one `write8` |
| BTST memory (Byte) | exactly one `read8`, **no write** |
| Extension words | none for `ai`/`pi`/`pd`; one for `di`/`ix`/`aw`/PC-rel; a `read32` for `al`; static adds one more |

Every handler has exactly one `cpu->pc +=` path.

**Only `n` is a maximum on the starred rows — `r`/`w` are exact
everywhere.** `BCHG.L Dn,Dn` really performs `(1/0)`; `BCHG.L #n,Dn`
really performs `(2/0)`. So all 68 rows, starred or not, are MATCH rows
for the instrumented cross-check.

## 2.5 Double-entry verification

Table 8-1's Byte column was derived two independent ways: hand-typed,
and re-derived by parsing R0332's own already-verified
`k_timing_cmp_b_*_dn` constants with CMP's printed `4(1/0)` base
subtracted out. Both agreed on all nine addressing modes, PC-relative
included. The 68 cells were then composed from those EA times and the
four printed bases.

---

# 3. Scope

### Included

- 68 `static const am_cpu_timing_cell_t` constants
- 68 `timing_publish_cell(...)` calls — **62 with
  `AM_CPU_TIMING_KIND_EXACT`, 6 with `AM_CPU_TIMING_KIND_MAXIMUM`**
- 68 row-gate flips
- New suite `tests/machine/test_cpu_timing_bit_manipulation.c`
  (136 checks) — asserts the `kind` as well as the numbers
- `test_cpu_timing_access_count.c` extended with `test_match_rows_b10`
  (136 checks)

### Excluded

- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- **No placeholder swap** — the current placeholder is
  `CMPM.W (An)+,(An)+` (Table 8-11), which this Release does not touch.
  Confirmed by `test_cpu_timing_exposure.c` remaining at zero diff.
- Tables 8-9 onward — future batches
- Raspberry Pi 4 / bare-metal target work

---

# 4. Dependencies

ADR-0014 (Accepted, R0326) — Decision 5's Class M in particular.
R0325's Research record, finding F-10 (Tables 8-1 and 8-8). R0332's
verified CMP.B constants (double-entry leg 2). R0326's own DIVU
precedent for a `MAXIMUM` publication.

---

# 5. Outputs

- 68 dispatch rows publishing real timing data — **Table 8-8 closed**.
- 272 new checks (136 exposure + 136 cross-check), all first-run clean.
- Zero regressions; `include/aminds/am_cpu.h` untouched;
  `test_cpu_timing_exposure.c` untouched.

---

# 6. Deliverables

```
tests/machine/
    test_cpu_timing_bit_manipulation.c   (NEW — 136 checks)
    test_cpu_timing_access_count.c       (extended — test_match_rows_b10)

src/machine/
    am_cpu.c    (68 constants, 68 publish calls, 68 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_bit_manipulation executable + verify wiring)

releases/R0344_CPU_Instruction_Timing_Bit_Manipulation/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 7. Acceptance Criteria

R0344 is complete when:

- the per-cell star mapping is proven against the printed table, not
  generalised from the footnote — six `MAXIMUM`, sixty-two `EXACT`;
- BTST's Long forms are published `EXACT`, with the physical reason
  recorded (BTST never writes);
- the published `kind` is asserted by test, not only the numbers;
- real bus access equals the published `r`/`w` at all 68 forms;
- 22,283 checks before this Release; 22,555 after — exactly 272 new;
- `check_no_dynamic_allocation.sh` passes;
- the Section 6 zero-diff list is empty, `test_cpu_timing_exposure.c`
  included.

---

# 8. Observable Result

`BCHG.L D1,D0` now publishes `{ MAXIMUM, 8, 1, 0 }` — flagged as a
tabulated worst case. `BTST.L D1,D0` publishes `{ EXACT, 6, 1, 0 }`.
`BTST.B D1,(d16,PC)` publishes `{ EXACT, 12, 3, 0 }`. Before this
Release all 68 read `{ UNAVAILABLE, 0, 0, 0 }`.

---

# 9. Validation

- **Host-Side Automated Validation:** see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 10. Gate Evaluation

- **Gate 0 — Release Planning** (Opus). Established the per-cell star
  mapping from the printed table; confirmed Class M membership from
  ADR-0014 Decision 5's own text; surveyed all 68 handlers
  programmatically for the Long/register vs Byte/memory asymmetry and
  the access shapes; double-entry verified Table 8-1's Byte column. Not
  escalated.
- **Gate 1 — Specification Approval** (Opus): this document plus the
  three `specs/` files.
- **Gate 2 — Architecture Review**: not run. Section 2.2 records why —
  Class M and its Table 8-8 membership were decided at ADR-0014.
- **Gate 3 — Implementation Readiness** (Opus, main session).
- **Gate 4 — Dual-Layer Validation** (Opus; Host-Side; Target N/A):
  clean out-of-tree build; both suites passed on their first run.
- **Gate 5 — Release Freeze** (Opus).

---

# 11. Out of Scope

Everything in Section 3's Excluded list.

---

# 12. Next Release

**Table 8-9 (Conditional)** — BRA, BSR and the 16 DBcc forms, 18 rows.
R0326's proof set already attached the 14 Bcc conditions, so that table
stands at 14/32. DBcc's own printed row has **three** outcome-dependent
cells (cc true; cc false with counter not expired; cc false with
counter expired), which is the outcome-dependent EXACT pattern R0341
already established for Scc — three constants rather than two, selected
on real evaluated state. No placeholder swap is due until Table 8-11.

---

# 13. Release Directory Structure

```
releases/
└── R0344_CPU_Instruction_Timing_Bit_Manipulation/
    ├── R0344_CPU_Instruction_Timing_Bit_Manipulation.md
    ├── specs/
    │   ├── instruction_timing_bit_manipulation_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/README.md
    ├── host/validation_report_template.md
    ├── target/NOT_APPLICABLE.md
    ├── docs/README.md
    └── src/README.md
```
