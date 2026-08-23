# Release R0350
## CPU Instruction Timing — Data Batch B16 (Table 8-13, MOVEP)

**Release ID:** R0350
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — twenty-sixth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

**Model actually in force (Gate Model Policy rule 14):** **Opus**, set
by Francesco at the CLI — a recorded deviation from rule 11's Sonnet
default.

---

# 1. Purpose

R0350 attaches Table 8-13 — MOVEP, four rows — the campaign's smallest
table.

---

# 2. Gate 0

## 2.1 The four cells

| Size | Register→Memory | Memory→Register |
|---|---|---|
| Word | 16(2/2) | 16(4/0) |
| Long | 24(2/4) | 24(6/0) |

## 2.2 The one thing worth checking: these are BYTE counts

MOVEP transfers **alternating bytes** to or from consecutive odd/even
addresses — two bytes at Word size, four at Long. Every other table in
Section 8 counts word bus cycles, so the printed `r`/`w` here mean
something different from everywhere else in the campaign, and taking
them at face value without checking would have been the easy mistake.

Measured against all four handlers before any constant was written:

| Form | Documented | Real |
|---|---|---|
| MOVEP.W R→M | 16(2/2) | (2/2) — opcode + displacement, then 2 byte writes |
| MOVEP.W M→R | 16(4/0) | (4/0) — opcode + displacement + 2 byte reads |
| MOVEP.L R→M | 24(2/4) | (2/4) — 4 byte writes |
| MOVEP.L M→R | 24(6/0) | (6/0) — 4 byte reads |

All four match. The byte-count reading is confirmed, not assumed.

## 2.3 Verdict

Fixed cells, existing mechanism, nothing disclosed. No Class, no
convention, no ADR, no Gate 2.

---

# 3. Scope

### Included

- 4 `static const am_cpu_timing_cell_t` constants
- 4 `timing_publish_cell(...)` calls after each handler's single
  `cpu->pc +=`
- 4 row-gate flips
- New suite `tests/machine/test_cpu_timing_movep.c` (8 checks)
- `test_cpu_timing_access_count.c` extended with `test_match_rows_b16`
  (8 checks)

### Excluded

- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to the other machine headers/sources, `src/hal/**`
- Any wiring into `am_machine_step`
- **No placeholder swap** — `MULU.W (An)` untouched
- Table 8-4's starred residue — the final batch
- Raspberry Pi 4 / bare-metal target work

---

# 4. Outputs

- 4 dispatch rows publishing real `EXACT` timing data — **Table 8-13
  closed**.
- 16 new checks, first-run clean.
- Zero regressions; `include/aminds/am_cpu.h` untouched.

---

# 5. Acceptance Criteria

R0350 is complete when the byte-count reading is confirmed against the
handlers rather than assumed; all four forms match; 23,410 checks
before and 23,426 after — exactly 16 new; the allocation check passes;
and the zero-diff list is empty.

---

# 6. Observable Result

`MOVEP.L D0,(d16,A0)` now publishes `{ EXACT, 24, 2, 4 }` and really
performs `(2/4)`. Before this Release all four read
`{ UNAVAILABLE, 0, 0, 0 }`.

---

# 7. Validation

- **Host-Side Automated Validation:** see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable.

---

# 8. Gate Evaluation

Gates 0, 1, 3, 4, 5 on Opus, main session. Gate 2 not run — no new
mechanism. Gate 4: clean out-of-tree build, both suites first-run
clean.

---

# 9. Next Release

**Table 8-4's starred residue — MULU, MULS, DIVU, DIVS, 43 rows.** The
campaign's **final data batch**. Class M: the cells are tabulated
maxima (`70(1/0)+*`, `140(1/0)+*`, `158(1/0)+*`), published as
`kind == MAXIMUM` — the second MAXIMUM publication after Table 8-8's
starred long forms. DIVU's own register form is already attached from
R0326's proof set, so verify which rows are already gated 1 before
counting scope.

It also **retires the `MULU.W (An)` placeholder**, and there is no
successor to reserve: after it no gated-0 row remains to stand in for
"not yet attached". The four call sites must therefore be **rewritten**
to assert the attached behaviour rather than swapped — the same
rewrite-not-swap treatment R0345 gave BRA when its own expiry arrived.

After that the data rollout is complete, and only the bus-wiring
Release (ADR-0015) remains — architectural work requiring a new ADR,
Gate 2 Architecture Review and Francesco's approval (Manifest Sec 6.3),
not a data batch.

---

# 10. Release Directory Structure

```
releases/
└── R0350_CPU_Instruction_Timing_Movep/
    ├── R0350_CPU_Instruction_Timing_Movep.md
    ├── specs/ (3 files)
    ├── tests/README.md
    ├── host/validation_report_template.md
    ├── target/NOT_APPLICABLE.md
    ├── docs/README.md
    └── src/README.md
```
