# Release R0341
## CPU Instruction Timing — Data Batch B8, Fourth Slice (Scc)

**Release ID:** R0341
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — seventeenth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0341 is batch B8's own fourth slice, attaching Table 8-6's "Scc" row
to all 16 Scc dispatch rows (one per M68000 condition code). This
Release's own Gate 0 was run under an explicit "burden of proof
reversed" protocol (Francesco's own instruction): assume ADR-0014's
existing Classes are sufficient for Scc, and only escalate if that
assumption demonstrably breaks. **Outcome A: the assumption holds.**
No new mechanism, no new CPU state, no ADR, no Gate 2 escalation.

---

# 2. Gate 0 — Burden of Proof (Reversed)

## 2.1 What Table 8-6 documents

| Instruction | Size | Register | Memory |
|---|---|---|---|
| Scc | Byte, False | 4(1/0) | 8(1/1)+ |
| | Byte, True | 6(1/0) | 8(1/1)+ |

`n` **varies by outcome** in the Register column (4 vs 6, a 2-clock
difference); `r`/`w` do **not** vary (`(1/0)` both times). The Memory
column is identical for both outcomes (`8(1/1)+`).

## 2.2 What the code shows

All 16 condition handlers (`handle_st`, `handle_sf`, `handle_shi`,
`handle_sls`, `handle_scc`, `handle_scs`, `handle_sne`, `handle_seq`,
`handle_svc`, `handle_svs`, `handle_spl`, `handle_smi`, `handle_sge`,
`handle_slt`, `handle_sgt`, `handle_sle`) were read in full. Every one
evaluates its own condition into a boolean and delegates to a single
shared function, `resolve_scc(cpu, opcode, condition_true)`, which:

```c
reg = (uint8_t)(opcode & 0x07u);
byte_result = condition_true ? 0xFFu : 0x00u;
cpu->d[reg] = (cpu->d[reg] & 0xFFFFFF00u) | byte_result;
cpu->pc += 2u;
return AM_OK;
```

`resolve_scc` performs **zero memory access of any kind**, regardless
of `condition_true` — the only effect of the outcome is which *value*
gets written to the register (`0xFF` vs `0x00`), never how many bus
cycles occur. Real access is always `r=1` (the dispatcher's own opcode
fetch), `w=0`, for **both** outcomes.

**A second, larger finding, beyond the original question:**
`resolve_scc` contains no addressing-mode branching at all — it only
ever computes a Dn-direct destination. Cross-checked against
`k_opcode_table`: all 16 Scc dispatch rows use `MASK = 0xFFF8`
(register-only; the addressing-mode field is fixed, not variable), and
**no `handle_s<cc>_ai`/`_al`/`_aw`/`_di`/`_ix`/`_pd`/`_pi` handler
exists anywhere in this codebase, for any of the 16 conditions.**
Table 8-6's own Memory column (`8(1/1)+`) has no dispatch row to
attach to at all — not a timing gap, a genuine, pre-existing
CPU-implementation gap (Scc's own memory-destination addressing modes
are simply not decoded).

## 2.3 Matching against ADR-0014's Classes

- **Class M (tabulated maxima):** does not fit. Scc's own two Register
  values are not "worst case, <10% spread" figures like DIVU/MULU —
  they are two genuine, exact, mutually exclusive outcomes.
- **Class P (documented counts the no-prefetch model does not
  reproduce):** does not fit. There is no divergence between
  documented and real `r`/`w` to disclose — both outcomes' own real
  access (`1/0`) match their own documented `r`/`w` (`1/0`) exactly.
  Class P exists for cases where the *same* documented cell disagrees
  with real access; here there is no disagreement at all, once the
  correct one of the table's own two cells is selected.
- **Class C (numbered conventions):** does not fit either, in the
  strict sense used for STOP/Address-Error (both of which override a
  cell that is impossible or unknowable). Scc's own printed row is
  neither — both values are directly usable as printed.

**None of the three Classes is actually needed**, because Scc's own
situation is not a divergence-resolution question at all — it is an
**outcome-dependent EXACT publication**, the same mechanism this
milestone's own R0326 proof set already established and exercises for
Bcc (taken/not-taken), STOP (supervisor/user-mode), and DIVU
(success/overflow vs. divide-by-zero): select the correct one of a
small, fixed set of pre-computed constants, at the point of
publication, based on the CPU's own real evaluated state. This
Release simply extends that already-proven, already-approved pattern
to a fourth instruction family.

## 2.4 Verdict

**Outcome A.** ADR-0014's existing publication mechanism (dynamic
per-outcome `EXACT` selection, already proven for Bcc/STOP/DIVU) is
sufficient for Scc's own Register-direct form. No Class needed, no
new mechanism, no new CPU state, no Gate 2 escalation. Proceeding
routine, Sonnet, main session (Gate Model Policy rule 11).

The Memory-column gap (Section 2.2) is a **scope boundary**, not an
architectural question this Release resolves — see Section 4.

---

# 3. Engineering Goal

Attach real timing data to all 16 Scc dispatch rows by selecting the
correct one of two pre-computed constants inside `resolve_scc`, based
on the real evaluated `condition_true`; prove both outcomes' real
access matches their own documented cell exactly, exhaustively, for
every one of the 16 conditions.

---

# 4. Scope

### Included

- 2 `static const am_cpu_timing_cell_t` constants:
  `k_timing_scc_dn_false` (4,1,0), `k_timing_scc_dn_true` (6,1,0)
- 1 `timing_publish_cell(...)` call inside `resolve_scc` (selecting
  dynamically between the two constants), covering all 16 conditions
  through the shared function
- 16 row-gate flips (all 16 Scc dispatch rows)
- New suite `tests/machine/test_cpu_timing_scc.c`: all 30 reachable
  forms (16 conditions × 2 outcomes, minus ST's own unreachable
  "false" and SF's own unreachable "true" — real hardware forces those
  two conditions unconditionally) — 60 checks
- `test_cpu_timing_access_count.c` extended with `test_match_rows_b8d`:
  all 30 reachable forms, exhaustively (60 checks)

### Excluded

- Scc's own Memory-column forms (7 addressing modes × 16 conditions) —
  **no dispatch row exists for any of them; implementing new
  addressing-mode decoding for Scc is CPU-architecture work, not
  timing-data attachment, and is explicitly out of scope for this
  batch (Smallest Correct Change, Manifest Sec 6.5)**
- TST — the last remaining Table 8-6 mnemonic, a later B8-family slice
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Table 8-6's Scc row. R0326's own proof-set precedent for
outcome-dependent `EXACT` publication (Bcc, STOP, DIVU).

---

# 6. Inputs

- M68000 User's Manual, Table 8-6's "Scc" row, transcribed in F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).
- All 16 `handle_s<cc>` functions and `resolve_scc`'s own actual
  source code — the primary evidence this Release's own Gate 0 finding
  (zero memory access, no addressing-mode dispatch, register-direct
  only) was confirmed against.
- `k_opcode_table`'s own 16 Scc entries — confirmed `MASK = 0xFFF8`
  (register-only) for every one, and the absence of any memory-form
  Scc handler.

---

# 7. Outputs

- 16 dispatch rows publishing real `EXACT` timing data, dynamically
  selected per real evaluated outcome — Scc's own Register-direct form
  reaches 100% timing-data coverage. The Memory column remains
  entirely unaddressed, disclosed as a pre-existing CPU-implementation
  gap, not a timing-data gap.
- 120 new checks across the two new/extended suites (60 exposure + 60
  cross-check).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`,
  and the test tree.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_scc.c              (NEW FILE — 30-form exposure suite)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b8d, all 30 forms)

src/machine/
    am_cpu.c    (2 constants, 1 publish call inside resolve_scc, 16 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_scc executable + verify wiring)

releases/R0341_CPU_Instruction_Timing_Scc/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 9. Acceptance Criteria

R0341 is complete when:

- the Gate 0 finding (Section 2) is proven, not assumed: Table 8-6's
  own printed row and all 16 handlers' own real code are both read
  directly, and the conclusion (Outcome A, no escalation) follows from
  what was actually observed;
- all 30 reachable forms publish `kind == EXACT` with the correct
  outcome-dependent `n(r/w)`, verified exhaustively against real bus
  behaviour — zero divergence at any form (unlike R0340's own TAS
  finding, this Release finds a clean match, not an exception-list
  entry);
- the Memory-column gap is disclosed explicitly, not silently omitted
  or assumed resolvable within this batch's own scope;
- all pre-existing suites pass unchanged (21,435 checks before this
  Release; 21,555 after — the difference is exactly 120 new checks: 60
  exposure + 60 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 120, all passing. Given
`SEQ D0` executed with `Z` set, `cpu.last_instruction_timing` now
reads `{ EXACT, 6, 1, 0 }`; with `Z` clear, `{ EXACT, 4, 1, 0 }` — both
selected dynamically inside `resolve_scc`, matching Table 8-6's own
two documented values exactly — where before this Release the field
read `{ UNAVAILABLE, 0, 0, 0 }` for either outcome. All 16 conditions
now reach 100% timing-data coverage of their own Register-direct
dispatch surface.

---

# 11. Validation

- **Host-Side Automated Validation:** the two suites of Section 9
  (Deliverables), the full regression, and the static allocation
  check — see `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). Executed under an explicit
  reversed-burden-of-proof protocol (Francesco's own instruction):
  assumed ADR-0014's Classes are sufficient, then proved it by reading
  Table 8-6's own printed row and all 16 handlers' own real code.
  Found: `r`/`w` never vary by outcome (only `n` does), and the
  existing outcome-dependent `EXACT`-selection mechanism (already
  proven for Bcc/STOP/DIVU) applies directly with zero divergence.
  Also found, beyond the original question: no memory-form Scc
  handler exists anywhere in this codebase, a genuine scope boundary
  disclosed in full. No new architecture, no new CPU state; not
  escalated (Outcome A).
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_scc_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not run. Gate 0's own proof
  (Section 2) is the explicit record of why escalation was not
  warranted — Manifest Sec 6.3's own architectural-authority discipline
  is satisfied by demonstrating fit within an already-approved
  mechanism, not by skipping the question.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first. Both suites passed on their first run —
  60/60 and 60/60, confirming Gate 0's own analysis before any test
  executed.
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

# 15. TST Placeholder Reservation (parallel Gate 0, per Francesco's own protocol)

R0338's own disclosed correction left `TST.W` as the current
placeholder opcode in three pre-existing tests
(`test_cpu_timing_exposure.c` ×2, `test_cpu_timing_access_count.c`
×1). Since this Release's own Scc work is Outcome A (routine,
attached), Scc itself is ruled out as TST's own eventual successor —
it is no longer gated 0 once this Release freezes. Surveyed instead:
Table 8-7 (Shift/Rotate)'s own memory-form rows have fixed, non-count-
dependent timing (`8(1/1)+`, since memory-destination shifts are
always by exactly one bit, unlike the Register column's own `6+2n`
count-dependent formula). Confirmed `handle_asl_w_ai`
(`AM_CPU_OPCODE_ASL_W_AI_MATCH = 0xE1D0`) exists, is currently gated
`0`, and requires no count-register setup beyond a single memory
operand — reserved here as TST's own eventual successor placeholder.
**Tests are NOT modified in this Release** — this is a forward
reservation only, recorded in `MACHINE_TIMING_MILESTONE_STATE.md`, to
be applied by whichever future slice actually attaches TST.

---

# 16. Next Release

**Batch B8, fifth and likely final slice — TST.** Table 8-6's own last
remaining mnemonic. Read-only at every size (`Register`=`4(1/0)`,
`Memory`=`4(1/0)+` at both B/W and Long — no "double for Long"
pattern, consistent with performing no write), 24 handlers expected
(8-mode × 3-size grid, already confirmed present: `tst: 24 handlers`).
Carries the placeholder-swap obligation named in Section 15: TST's own
attaching Release MUST swap the three pre-existing tests' own
placeholder from `TST.W` to `ASL.W (An)` (the reservation above) BEFORE
implementing TST's own rows, confirm the three call sites, and
disclose the correction — the same exercise R0327 and R0338 both
already performed for their own predecessors, now due a third time.

---

# 17. Release Directory Structure

```
releases/
└── R0341_CPU_Instruction_Timing_Scc/
    ├── R0341_CPU_Instruction_Timing_Scc.md
    ├── specs/
    │   ├── instruction_timing_scc_semantics.md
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
