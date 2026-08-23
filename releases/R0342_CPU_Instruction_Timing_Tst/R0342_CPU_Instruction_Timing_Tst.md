# Release R0342
## CPU Instruction Timing — Data Batch B8, Fifth and Final Slice (TST)

**Release ID:** R0342
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — eighteenth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0342 is batch B8's own fifth and final slice, attaching Table 8-6's
"TST" row to all 24 TST dispatch rows (8 addressing modes × 3 sizes).
This closes Table 8-6 entirely — every mnemonic in the table now
publishes real timing data across its own existing dispatch surface
(Scc's own missing memory forms, disclosed at R0341, remain the one
standing exception, a CPU-architecture gap outside this milestone's
own scope). TST is also this campaign's first genuinely NEW
composition shape: its own Memory base equals its own Register value
at every size, with no "double for Long" pattern — the first
single-operand mnemonic in Table 8-6 whose memory form costs no more
than its register form beyond the addressing-mode's own EA time.

---

# 2. Gate 0 — Composition Shape, Confirmed Before Any Constant Was Written

## 2.1 What Table 8-6 documents

| Instruction | Size | Register | Memory |
|---|---|---|---|
| TST | Byte, Word, Long | 4(1/0) | 4(1/0)+ |

Unlike every other Table 8-6 mnemonic this campaign has attached
(CLR/NEG/NEGX/NOT/NBCD all double their Register value from `4(1/0)`
to `6(1/0)` and their Memory base from `8(1/1)+` to `12(1/2)+` at
Long; TAS is Byte-only), TST prints exactly the same `4(1/0)` /
`4(1/0)+` pair at every size — no doubling, and Memory equals Register
exactly, both consequences of TST performing no write at all.

## 2.2 What the code shows

`handle_tst_b`, `handle_tst_l` (register forms) were read in full:
both read `cpu->d[reg]` directly (no `am_memory_*` call at all beyond
the dispatcher's own opcode fetch), compute N/Z, and advance `pc` by 2
— identical shape at every size, confirming the register form's own
size-invariant `4(1/0)`.

`handle_tst_b_ai`, `handle_tst_l_al` (memory forms, representative of
the 7-mode × 3-size grid) were read in full: each issues exactly ONE
`am_memory_read8`/`data_read32` call for the destination, computes
N/Z, and never writes. `handle_tst_l_al` in particular confirms the
Long memory form performs no extra access beyond the addressing
mode's own EA fetch — the same one-read shape as the Byte form,
consistent with the printed row's own lack of a Long-doubling bump.

## 2.3 Composition

```
if mode == "reg":
    n, r, w = (4, 1, 0)   # identical at every size
else:
    base = (4, 1, 0)       # TST Memory base, identical to Register
    ea = Table8-1[mode][size in {"b","w"} ? "Byte,Word" : "Long"]
    n = base.n + ea.n; r = base.r + ea.r; w = 0
```

Table 8-1's own EA-time table is the same shared table reused
unchanged since R0328 (ADD), most recently cross-validated at
R0338-R0340. No new EA data was transcribed for this Release — every
addition was independently re-derived (Section 2.4) and matched
against the already-established codebase constants exactly.

## 2.4 Double-entry verification

All 24 cells were computed two independent ways before any
implementation code was written:

1. A hand-typed Table 8-1 dictionary (the same EA times documented in
   the M68000 manual and already used at R0328/R0338-R0340), composed
   with TST's own `(4, 1, 0)` base.
2. TST's own EA additions re-derived by regex-parsing R0338's own
   already-Gate-4-verified `k_timing_clr_*` constants directly from
   `am_cpu.c` and subtracting CLR's own printed base (`(8,1,1)` at
   Byte/Word, `(12,1,2)` at Long) — a path that reuses no hand-typed
   EA table at all, cross-checking the *codebase's own already-proven*
   EA data instead of the manual's.

Both paths produced byte-for-byte identical results across all 24
cells. See this Release's own `specs/instruction_timing_tst_semantics.md`
for the full table.

## 2.5 Verdict

Composition matches Table 8-6's own printed row exactly at every one
of the 24 forms, with zero divergence from real handler behaviour
(unlike R0340's own TAS finding). No new Class, no new mechanism, no
new CPU state, no ADR, no Gate 2 escalation. Proceeding routine,
Sonnet, main session (Gate Model Policy rule 11).

---

# 3. Engineering Goal

Attach real timing data to all 24 TST dispatch rows; perform the
mandatory placeholder-swap obligation reserved at R0341 (`TST.W` →
`ASL.W (An)`) across all four affected call sites, confirming both
necessity (an actual Gate 4 failure before the swap) and sufficiency
(`ASL.W (An)` remains gated 0 after this Release); prove all 24 forms'
real access matches their own documented cell exactly, exhaustively.

---

# 4. Scope

### Included

- 24 `static const am_cpu_timing_cell_t` constants (one per
  handler): 3 register-form (`k_timing_tst_{b,w,l}_reg`, all `(4,1,0)`)
  + 21 memory-form (`k_timing_tst_{b,w,l}_{ai,pi,pd,di,ix,aw,al}`)
- 24 `timing_publish_cell(...)` calls, one per handler, inserted
  immediately after each handler's own `cpu->pc +=` line
- 24 row-gate flips (all 24 TST dispatch rows, `0u` → `1u`)
- New suite `tests/machine/test_cpu_timing_tst.c`: all 24 forms,
  exhaustively (48 checks)
- `test_cpu_timing_access_count.c` extended with `test_match_rows_b8e`:
  all 24 forms, exhaustively (48 checks)
- **The disclosed placeholder-swap correction** (Section 7): four
  call sites across `test_cpu_timing_exposure.c` (3) and
  `test_cpu_timing_access_count.c` (1), swapped from `TST.W` to
  `ASL.W (An)` — the successor R0341's own Section 15 reserved in
  advance

### Excluded

- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Table 8-7 (shift/rotate) and every later table — future slices
- Raspberry Pi 4 / bare-metal target work

---

# 5. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Table 8-6's TST row. R0328's own Table 8-1 EA-time composition
mechanism, reused unchanged. R0341's own Section 15 — the `ASL.W (An)`
placeholder reservation this Release now applies.

---

# 6. Inputs

- M68000 User's Manual, Table 8-6's "TST" row, transcribed in F-10.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).
- `handle_tst_b`, `handle_tst_l`, `handle_tst_b_ai`, `handle_tst_l_al`'s
  own actual source code — the primary evidence this Release's own
  Gate 0 finding (size-invariant register cost, no Long-doubling
  anywhere) was confirmed against.
- R0338's own already-Gate-4-verified `k_timing_clr_*` constants,
  reused as the independent second leg of this Release's own
  double-entry EA verification (Section 2.4).

---

# 7. The Disclosed Placeholder-Swap Correction

R0341's own Section 15 reserved `ASL.W (An)`
(`AM_CPU_OPCODE_ASL_W_AI_MATCH = 0xE1D0`, `handle_asl_w_ai`) as TST's
own eventual successor placeholder, following the same recurring
pattern first disclosed at R0327 (`MOVE.L (An),Dn`) and repeated at
R0338 (`CLR.W` → `TST.W`). Per that same "fail first, understand why,
fix, re-verify" discipline (R0338's own `docs/README.md`), this
Release implemented TST's own rows FIRST, then ran Gate 4 in the
clean `build_gate4_r0342` tree BEFORE swapping anything:

- `test_an_unattached_form_reports_unavailable` — **FAILED** (TST.W D0
  now publishes real `EXACT` data, not `UNAVAILABLE`)
- `test_an_unattached_trapped_form_reports_unavailable` — **FAILED**
  (same root cause, the trapped memory form)
- `test_an_unattached_form_is_measured_and_recorded`
  (`test_cpu_timing_access_count.c`) — **FAILED** (same root cause)
- `test_publication_is_deterministic` — did NOT fail (its own
  assertion only checks that two identical CPUs stay identical to
  each other, not any specific `kind`), but its own comment and
  `k_sequence` opcode were stale exactly the way R0338's own precedent
  predicted

All four call sites were swapped to `AM_CPU_OPCODE_ASL_W_AI_MATCH`
(confirmed still gated `0` both before and after this Release's own
implementation — sufficiency), and Gate 4 was re-run in the same
clean tree to confirm the fix: 0 failures, 21,651 checks passing (see
`host/validation_report_template.md`).

---

# 8. Outputs

- 24 dispatch rows publishing real `EXACT` timing data — TST reaches
  100% timing-data coverage of its own dispatch-table surface,
  **closing Table 8-6 entirely** (Scc's own disclosed memory-form gap,
  R0341, is the table's one standing exception, out of this
  milestone's own scope).
- 96 new checks across the two new/extended suites (48 exposure + 48
  cross-check).
- The disclosed placeholder-swap correction (Section 7), necessity and
  sufficiency both confirmed by actual Gate 4 runs, not assumed.
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`,
  and the test tree (with `test_cpu_timing_exposure.c` and
  `test_cpu_timing_access_count.c` both non-empty this time, unlike
  R0341 — the disclosed correction).

---

# 9. Deliverables

```
tests/machine/
    test_cpu_timing_tst.c              (NEW FILE — 24-form exposure suite)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b8e, all 24 forms;
                                         plus the disclosed placeholder swap)
    test_cpu_timing_exposure.c         (the disclosed placeholder swap, 3 call sites)

src/machine/
    am_cpu.c    (24 constants, 24 publish calls, 24 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_tst executable + verify wiring)

releases/R0342_CPU_Instruction_Timing_Tst/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 10. Acceptance Criteria

R0342 is complete when:

- the Gate 0 finding (Section 2) is proven, not assumed: Table 8-6's
  own printed row and the representative handlers' own real code are
  both read directly, and the double-entry EA verification (Section
  2.4) matches exactly;
- all 24 forms publish `kind == EXACT` with the correct `n(r/w)`,
  verified exhaustively against real bus behaviour — zero divergence
  at any form;
- the placeholder-swap correction (Section 7) is disclosed with actual
  before/after Gate 4 evidence, not assumed necessary or sufficient;
- all pre-existing suites pass unchanged (21,555 checks before this
  Release; 21,651 after — the difference is exactly 96 new checks: 48
  exposure + 48 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 9 (minus the two
  disclosed-correction files) is empty.

---

# 11. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 96, all passing. Given
`TST.L (d16,An)` executed, `cpu.last_instruction_timing` now reads
`{ EXACT, 16, 4, 0 }` — matching Table 8-6's own printed `4(1/0)+`
base composed with Table 8-1's own `(d16,An)` Long EA time exactly —
where before this Release the field read `{ UNAVAILABLE, 0, 0, 0 }`.
All 24 TST forms now reach 100% timing-data coverage, and Table 8-6 is
closed.

---

# 12. Validation

- **Host-Side Automated Validation:** the two suites of Section 9
  (Deliverables), the disclosed placeholder-swap before/after
  evidence, the full regression, and the static allocation check —
  see `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 13. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). Confirmed TST's own
  size-invariant, no-Long-doubling composition shape by direct
  inspection of representative handlers before writing any constant;
  computed all 24 cells via double-entry verification, one leg
  hand-typed from Table 8-1, the other re-derived from the codebase's
  own already-verified CLR constants. Zero divergence found. No new
  architecture, no new CPU state; not escalated.
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_tst_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not run. Gate 0's own composition
  proof (Section 2) is the explicit record of why escalation was not
  warranted.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  implementation first, then Gate 4 run BEFORE the placeholder swap
  to observe the predicted failures directly (Section 7) — the same
  "fail first" discipline R0338 established.
- **Gate 4 — Dual-Layer Validation** (Sonnet; Host-Side; Target N/A):
  full regression re-run independently in a clean out-of-tree build,
  both before and after the placeholder swap.
- **Gate 5 — Release Freeze** (Sonnet).

---

# 14. Out of Scope

Everything in Section 4's Excluded list.

---

# 15. Table 8-6 Closure

With this Release, every mnemonic in Table 8-6 (CLR, NEG, NEGX, NOT,
NBCD, TAS, Scc, TST) publishes real timing data across its own
existing dispatch-table surface. The table's own only remaining gap —
Scc's own seven missing memory-form addressing modes — is a
pre-existing CPU-implementation gap disclosed in full at R0341, not a
timing-data omission this milestone owes.

---

# 16. Next Release

**Table 8-7 (Shift/Rotate)** — the campaign's next genuinely new axis.
Its own Register column is COUNT-DEPENDENT (`6+2n`/`8+2n`, similar in
kind to MULU/MULS's own `38+2n` formula already published at R0326),
requiring verification of whether the model's own shift/rotate
handlers compute a variable count the same way before assuming the
formula composes cleanly. `handle_asl_w_ai` (this Release's own
placeholder swap target, Section 7) is no longer available as a future
placeholder once Table 8-7's own Memory forms are attached — whichever
slice attaches ASL's own Memory row inherits the next placeholder-swap
obligation and must reserve a fresh successor in advance, per this
campaign's own now-three-times-repeated discipline.

---

# 17. Release Directory Structure

```
releases/
└── R0342_CPU_Instruction_Timing_Tst/
    ├── R0342_CPU_Instruction_Timing_Tst.md
    ├── specs/
    │   ├── instruction_timing_tst_semantics.md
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
