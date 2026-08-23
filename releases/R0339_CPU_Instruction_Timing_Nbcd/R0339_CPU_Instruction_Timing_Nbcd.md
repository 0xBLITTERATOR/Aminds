# Release R0339
## CPU Instruction Timing — Data Batch B8, Second Slice (NBCD)

**Release ID:** R0339
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — fifteenth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0339 is batch B8's own second slice, attaching Table 8-6's "NBCD" row
to all 8 NBCD dispatch rows. Named as the simplest remaining Table 8-6
option in R0338's own Section 15. No new mechanism, no new CPU state,
no ADR.

---

# 2. Architectural Rationale

NBCD is Byte-only (`Register`=`6(1/0)`, `Memory`=`8(1/1)+` — a single
size, no B/W/L split at all) and shares R0338's own CLR/NEG/NEGX/NOT
shape exactly: the bare handler name (`handle_nbcd`, no suffix) is the
Register form, and its own memory forms perform a real destination
read followed by a real write — confirmed directly against
`handle_nbcd_ai`, whose own real bus-access count (`r=2` including the
implicit opcode fetch, `w=1`) matches the composed cell exactly for
every mode tested. NBCD's own BCD (packed decimal) arithmetic —
computing a ten's-complement subtraction with extend-flag borrow — is
irrelevant to timing data; only the bus-access shape matters, and that
shape is identical to CLR's own.

This Release's own Gate 0 confirmed the handler count directly: 8
handlers total (`handle_nbcd` plus `handle_nbcd_ai` through
`handle_nbcd_al`, 7 memory modes), matching Table 8-6's own two-column
row exactly, with no extra or missing forms.

---

# 3. Engineering Goal

Attach real, doubly-verified `n(r/w)` data to all 8 NBCD dispatch
rows, flip their row gates, and prove both that the composed data
matches Table 8-6 and that the handlers' actual bus cycles — measured
exhaustively, given the small scope — match what is published.

---

# 4. Scope

### Included

- 8 `static const am_cpu_timing_cell_t` constants: 1 standalone
  `Register` value and 7 `Table 8-6 Memory base + Table 8-1 EA`
  compositions
- 8 `timing_publish_cell(...)` calls, 8 row-gate flips
- New suite `tests/machine/test_cpu_timing_nbcd.c`: all 8 forms
  (16 checks)
- An exhaustive extension of `test_cpu_timing_access_count.c`
  (`test_match_rows_b8b`, all 8 forms, 16 checks) — not a sample,
  given the small scope

### Excluded

- Scc, TAS, TST — the remaining Table 8-6 mnemonics, later B8-family
  slices (TST in particular now carries a placeholder obligation from
  R0338's own disclosed correction — see R0338's own Section 15)
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Table 8-6's NBCD row and Table 8-1. R0338's own composition mechanism
and bare-size register-form naming convention, reused directly.

---

# 6. Inputs

- M68000 User's Manual, Table 8-6's "NBCD" row and Table 8-1 in full,
  transcribed in F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).
- `handle_nbcd`, `handle_nbcd_ai`'s own actual source code — the
  primary evidence this Release's own composition formula was
  confirmed against.

---

# 7. Outputs

- 8 forms publishing real, doubly-verified `EXACT` timing data — NBCD
  reaches 100% timing-data coverage of its own existing dispatch-table
  surface.
- 32 new checks across the two new/extended suites (16 exposure + 16
  cross-check).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`,
  and the test tree.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_nbcd.c             (NEW FILE — 8-form exposure suite)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b8b, all 8 forms)

src/machine/
    am_cpu.c    (8 constants, 8 publish calls, 8 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_nbcd executable + verify wiring)

releases/R0339_CPU_Instruction_Timing_Nbcd/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 9. Acceptance Criteria

R0339 is complete when:

- all 8 forms publish `kind == EXACT` with the correct `n(r/w)`,
  verified: (1) two independently-implemented computation paths over
  Table 8-6's NBCD row and Table 8-1, zero disagreement across all 8
  cells; (2) direct inspection of `handle_nbcd_ai` confirming the
  real-read-then-write memory-form shape;
- the access-count cross-check covers all 8 forms exhaustively;
- all pre-existing suites pass unchanged (21,378 checks before this
  Release; 21,410 after — the difference is exactly 32 new checks: 16
  exposure + 16 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty, including
  `include/aminds/am_cpu.h`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 32, all passing. Given
`NBCD (A0)` executed, `cpu.last_instruction_timing` now reads
`{ EXACT, 12, 2, 1 }` — the composed `Memory` value for `(An)` — where
before this Release it read `{ UNAVAILABLE, 0, 0, 0 }`. NBCD now
reaches 100% timing-data coverage of its own existing dispatch-table
surface.

---

# 11. Validation

- **Host-Side Automated Validation:** the two suites of Section 9, the
  full regression, and the static allocation check — see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). Confirmed NBCD's own
  8-handler shape, confirmed the real-read-then-write memory shape
  against `handle_nbcd_ai`'s own body, before writing any spec text or
  constant. No new architecture, no new CPU state; not escalated.
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_nbcd_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run, same reasoning
  as R0327-R0338 — this is a data-attachment question resolved by
  primary-source and code inspection, not an architectural one.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first. Both suites passed on their first run —
  16/16 and 16/16.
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

**Batch B8, third slice — TAS.** TAS is also Byte-only, sharing the
same bare-register-form/`_ai`-suffix handler-naming pattern already
confirmed this campaign (`handle_tas`, `handle_tas_ai`, ... 8 handlers
total). Its own `Memory` cost is unusually high (`14(2/1)+`, well
above CLR/NEG/NOT/NBCD's own `8(1/1)+`), consistent with the 68000's
own documented indivisible read-test-and-set bus cycle — but this must
be verified against `handle_tas_ai`'s own real bus-access pattern
before assuming the explanation: does TAS's own handler perform MORE
real accesses than NBCD's own 1-read-1-write shape (a genuine
difference in bus behaviour), or the same access count with a larger
documented `n` only (the "`n` differs, `r`/`w` does not" pattern this
campaign has now documented at least four times)? After TAS: Scc
(deserving its own dedicated slice pending the condition-outcome
escalation question flagged at R0338) and TST (now carrying a
placeholder-swap obligation from R0338's own disclosed correction —
find and confirm a new still-gated-0 mnemonic before implementing
TST's own rows, per R0338's own Section 15).

---

# 16. Release Directory Structure

```
releases/
└── R0339_CPU_Instruction_Timing_Nbcd/
    ├── R0339_CPU_Instruction_Timing_Nbcd.md
    ├── specs/
    │   ├── instruction_timing_nbcd_semantics.md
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
