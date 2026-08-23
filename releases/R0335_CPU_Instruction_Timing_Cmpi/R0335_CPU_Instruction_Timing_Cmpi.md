# Release R0335
## CPU Instruction Timing — Data Batch B7, Third Slice (CMPI)

**Release ID:** R0335
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — eleventh Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0335 is batch B7's own third slice, attaching Table 8-5's "CMPI" row
to all 24 CMPI.B/W/L dispatch rows. Named as the next slice in R0334's
own Section 15. No new mechanism, no new CPU state, no ADR.

---

# 2. Architectural Rationale

CMPI shares R0333/R0334's own single-register-field opcode convention
and standalone `op #,Dn` column, but its own `op #,M` column is
genuinely different: CMPI only ever compares against memory, it never
writes back — the same "compare never stores" shape CMP itself had at
Table 8-4 (R0332/B6). This Release's own Gate 0 confirmed this
directly against `handle_cmpi_b_ai`: a real `am_memory_read8` against
the destination, with **no** corresponding `am_memory_write8` anywhere
in the handler — `w=0` throughout, for every form at every size.
CMPI's own `op #,M` base (`8(2/0)` at B/W, `12(3/0)` at L) is
correspondingly much smaller than ADDI's own memory-destination base
(`12(2/1)` at B/W, `20(3/2)` at L), consistent with performing no
write and requiring fewer bus cycles overall.

This Release's own Gate 0 also confirmed CMPI's own Long `op #,Dn`
value is `14(3/0)` — re-read directly from the primary source text,
not assumed to match ANDI's own `14(3/0)` from R0334 just because both
values coincide. The coincidence is recorded as an observed fact only:
no primary-source statement connecting ANDI's and CMPI's own Long
register-direct costs was found, and No Fabricated Knowledge (Manifest
Sec 6.4) forbids offering an unsupported explanation for why they
happen to match.

CMPI's own handler count was also surveyed directly rather than
assumed to mirror ADDI/SUBI/ANDI/EORI/ORI's own 8-mode grid: it
matches exactly (8 modes × 3 sizes = 24 handlers, no more, no fewer),
confirming CMPI carries no addressing-mode restriction beyond what
Table 8-5's own row already implies.

---

# 3. Engineering Goal

Attach real, doubly-verified `n(r/w)` data to all 24 CMPI.B/W/L
dispatch rows, flip their row gates, and prove both that the composed
data matches Table 8-5 and that a representative sample of the
handlers' actual bus cycles — covering every addressing mode, spread
across sizes, with the read-only claim explicitly confirmed — match
what is published.

---

# 4. Scope

### Included

- 24 `static const am_cpu_timing_cell_t` constants: 3 standalone
  `op #,Dn` values (CMPI at B/W/L) and 21 `Table 8-5 op #,M base +
  Table 8-1 EA` compositions (all with `w=0`, the read-only shape)
- 24 `timing_publish_cell(...)` calls, 24 row-gate flips
- New suite `tests/machine/test_cpu_timing_cmpi.c`: all 24 forms
  (48 checks)
- A representative-sample extension of
  `test_cpu_timing_access_count.c` (`test_match_rows_b7c`), 9 forms
  (18 checks) — every addressing mode covered at least once, spread
  across sizes, confirming the read-only (`w=0`) claim against real
  bus behaviour

### Excluded

- MOVEQ, ADDQ, SUBQ — the remaining Table 8-5 mnemonics, later
  B7-family slices
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Table 8-5's CMPI row and Table 8-1. R0332's own read-only composition
shape (CMP/CMPA at Table 8-4), R0333's own register-field convention,
both reused directly.

---

# 6. Inputs

- M68000 User's Manual, Table 8-5's "CMPI" row and Table 8-1 in full,
  transcribed in F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).
- `handle_cmpi_b_ai`, `handle_cmpi_b_dn`'s own actual source code —
  the primary evidence this Release's own read-only claim was
  confirmed against.

---

# 7. Outputs

- 24 forms publishing real, doubly-verified `EXACT` timing data — CMPI
  reaches 100% timing-data coverage of its own existing dispatch-table
  surface.
- 66 new checks across the two new/extended suites (48 exposure + 18
  cross-check).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`,
  and the test tree.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_cmpi.c             (NEW FILE — 24-form exposure suite)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b7c, 9-form sample)

src/machine/
    am_cpu.c    (24 constants, 24 publish calls, 24 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_cmpi executable + verify wiring)

releases/R0335_CPU_Instruction_Timing_Cmpi/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 9. Acceptance Criteria

R0335 is complete when:

- all 24 forms publish `kind == EXACT` with the correct `n(r/w)`,
  verified: (1) two independently-implemented computation paths over
  Table 8-5's CMPI row and Table 8-1, zero disagreement across all 24
  cells; (2) direct inspection of `handle_cmpi_b_ai` confirming the
  read-only `op #,M` shape (no `am_memory_write8` anywhere in the
  handler);
- CMPI's own handler count is confirmed to match the expected 8-mode
  × 3-size grid exactly, with no addressing-mode restriction beyond
  what Table 8-5's own row already implies;
- the access-count cross-check covers every CMPI addressing mode at
  least once, spread across sizes, confirming `w=0` throughout against
  real bus behaviour;
- all pre-existing suites pass unchanged (20,896 checks before this
  Release; 20,962 after — the difference is exactly 66 new checks:
  48 exposure + 18 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty, including
  `include/aminds/am_cpu.h`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 66, all passing. Given
`CMPI.L #1,D0` executed, `cpu.last_instruction_timing` now reads
`{ EXACT, 14, 3, 0 }` — the standalone `op #,Dn` value — where before
this Release it read `{ UNAVAILABLE, 0, 0, 0 }`. CMPI now reaches 100%
timing-data coverage of its own existing dispatch-table surface.

---

# 11. Validation

- **Host-Side Automated Validation:** the two suites of Section 9, the
  full regression, and the static allocation check — see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). Confirmed CMPI's own
  24-handler shape (exact match to the 8-mode × 3-size grid, no
  restriction, no extras), confirmed the read-only `op #,M` shape
  against real handler code, confirmed CMPI's own Long `#,Dn` value
  against the primary source text directly (not assumed to match
  ANDI's own coincidentally-identical value), before writing any spec
  text or constant. No new architecture, no new CPU state; not
  escalated.
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_cmpi_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run, same reasoning
  as R0327-R0334 — this is a data-attachment question resolved by
  primary-source and code inspection, not an architectural one.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first. Both suites passed on their first run —
  48/48 and 18/18.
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

**Batch B7, fourth slice — MOVEQ, or ADDQ/SUBQ.** Table 8-5's own
remaining two mnemonic groups are both genuinely different shapes from
every mnemonic this campaign has attached so far. MOVEQ is a
single-form mnemonic (`4(1/0)`, Long only, one dispatch row) with **no
extension word at all** — its own "immediate" is the low byte of the
opcode word itself (bits 7-0), a fundamentally different mechanism
from every ADDI-family mnemonic's own separate immediate extension
word(s); this makes MOVEQ the simplest possible next slice (one
constant, one form) if Francesco or a future session wants a quick
win, or it can be folded into whatever slice reaches it. ADDQ/SUBQ
carry a 3-bit "quick" immediate embedded directly in the opcode word
(no extension word for the immediate itself, though the EA may still
need its own), and a real `op #,An` column this campaign has not yet
seen from Table 8-5 (`CMPI`, `ADDI`, `ANDI`, `EORI`, `ORI`, `SUBI` all
print "—" there) — carrying its own footnote, "`*` as printed in the
source; word-size only for An", meaning ADDQ/SUBQ's own quick-add to
an address register is restricted to Word size even though the table's
own printed value sits in a row also covering Long — this restriction
must be read and understood, not assumed, before any ADDQ/SUBQ
constant is written. Given the shape difference between MOVEQ and
ADDQ/SUBQ, B7's own next Gate 0 should pick one, not both.

---

# 16. Release Directory Structure

```
releases/
└── R0335_CPU_Instruction_Timing_Cmpi/
    ├── R0335_CPU_Instruction_Timing_Cmpi.md
    ├── specs/
    │   ├── instruction_timing_cmpi_semantics.md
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
