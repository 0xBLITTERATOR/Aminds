# Release R0349
## CPU Instruction Timing — Data Batch B15 (Table 8-12, Miscellaneous)

**Release ID:** R0349
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — twenty-fifth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

**Model actually in force (Gate Model Policy rule 14):** **Opus**, set
by Francesco at the CLI — a recorded deviation from rule 11's Sonnet
default, his choice, not a self-escalation.

---

# 1. Purpose

R0349 attaches Table 8-12's 64 rows plus ILLEGAL — 65 dispatch rows,
the campaign's largest remaining table. It settles the **last**
quarantined cell R0326 left (X-C5), **explains** an asymmetry R0326
noticed but could not account for, and surfaces a genuine
**inconsistency inside this model's own CPU implementation**.

---

# 2. X-C5 — the last quarantined cell, settled from the code

R0326's frozen `specs/instruction_timing_semantics.md` Sec 8.3 listed
four cells. Three are now discharged (Table 8-3's at a prior batch,
MOVEM's two as X-C3/X-C4 at R0347). The fourth is RTR, and its flag was
different in kind from the others:

> **new finding, this Gate 0:** semantically impossible — RTR must read
> at least four words (opcode, CCR word, PC high, PC low); r = 2 cannot
> be right. 20(5/0) matches RTS's 16(4/0) zero-idle pattern plus the CCR
> word.

MOVEM's two cells were flagged on **column-pattern** grounds. This one
was flagged on **meaning** — and that made it settleable directly from
the implementation rather than by analogy:

| | Documented | Real (measured) |
|---|---|---|
| RTS | 16(4/0) | (3/0) — −1 |
| RTE | 20(5/0) | (4/0) — −1 |
| RTR, **printed** 20(2/0) | (2/0) | **(4/0)** — real *exceeds* documented by 2 |
| RTR, **registered** 20(5/0) | (5/0) | (4/0) — **−1, like its siblings** |

`handle_rtr` performs exactly the four word-equivalent reads R0326
argued it must (opcode, CCR word, and a 32-bit PC read counting two).
The printed cell would have the model performing *more* bus cycles than
documented — impossible under prefetch, which raises the documented
count above the real one. The registered value puts RTR on precisely
the same −1 footing as RTS and RTE.

**X-C5** is registered with value `20(5/0)` and publishes
`kind == CONVENTION`. As at R0347, the page image was not obtained —
the session cannot — and Sec 8.3's alternative route was taken. That is
stated, not glossed.

---

# 3. The MOVE to CCR / MOVE to SR asymmetry, explained

R0326 flagged this and deliberately declined to quarantine it:

> Table 8-12 prints MOVE to CCR as 12(1/0) beside MOVE to SR 12(2/0);
> the asymmetry is odd, but the cell is arithmetically and semantically
> possible, so it rolls out as printed, with its batch noting the
> asymmetry.

Measurement across all 24 forms turns "odd" into "explained":

- **MOVE to CCR matches this model exactly at every one of its 12
  addressing modes.**
- **MOVE to SR is one read higher than the model at every one of its
  12.**

The difference is behavioural, not typographic. MOVE to SR can change
the S and T bits, so real hardware refills the prefetch queue after it;
MOVE to CCR touches only the condition codes and does not. The printed
asymmetry records a real hardware distinction — which is why R0326 was
right not to quarantine it, and why this batch can now say so with
evidence rather than merely repeating the note.

MOVE to SR's 12 forms therefore join **X-P13**.

---

# 4. S-4 / X-P14 — an inconsistency inside this model

MOVE from SR to memory documents `8(1/1)`: one read, one write. That is
the read-modify-write shape CLR shares, and R0338 confirmed this model
implements it for CLR — `handle_clr_w_ai` performs a real
`data_read16` into a variable named `discarded`, with a source comment
citing real hardware.

`handle_move_sr_dest_ai` does **not**. It writes without reading the
destination first. All seven memory forms behave the same way.

So the deficit here is **not** prefetch and not a manual artefact: it is
an inconsistency between two handlers in this codebase that document the
same bus shape. Folding it into X-P13's S-1 wording would have recorded
a false cause, so it is registered separately:

- **S-4** (disclosed simplification): MOVE from SR to memory does not
  perform the documented destination read, unlike CLR which does.
- **X-P14** (exception-list entry): 7 forms, uniform −1 read, writes
  identical, with its own helper naming the real cause and the CLR
  contrast.

**Recorded as a CPU-implementation matter, not fixed here.** Making
`handle_move_sr_dest_*` read before writing is CPU-architecture work,
outside a timing-data batch's scope (Manifest Sec 6.5) — the same
treatment Scc's missing memory forms received at R0341. It is entered in
the milestone state file's gaps registry.

---

# 5. Two publication-placement findings, both caught by tests

**TRAPV.** The publish landed on the trap path first. Table 8-12's
TRAPV row `4(1/0)` documents the **no-trap** case; the trap case is
Table 8-14's own entry, published centrally. Gate 4 caught it, and the
call was moved into the V-clear branch with the trap path left
deliberately unpublished.

**CHK — the more interesting one.** All eleven CHK handlers tail-call a
shared `chk_check_bounds`. Publishing before the tail call looked
elegant: in bounds the value stands (Table 8-12's row is "CHK (No
Trap)"), out of bounds the central publisher overwrites it. Gate 4
disagreed — a **frozen R0326-era test** asserts that CHK leaves the CPU
byte-for-byte unchanged on the *failure* path, and
`last_instruction_timing` is part of `am_cpu_t`. Publishing early broke
that invariant.

The fix was structural: `chk_check_bounds` now takes the timing cell and
publishes only on the in-bounds branch. Nothing is published on the trap
path (central publisher owns it) or the failure path (the invariant
holds). That is a signature change to a file-local static helper, made
because the helper is the only place that knows the outcome — not for
convenience.

---

# 6. Scope

### Included

- 64 `static const am_cpu_timing_cell_t` constants — **63 `EXACT`, 1
  `CONVENTION`** (X-C5, RTR)
- 64 publish calls; `chk_check_bounds` extended by one parameter and
  publishing on its in-bounds branch
- 65 row-gate flips — the 64 above plus **ILLEGAL**, whose cost is Table
  8-14's Illegal Instruction entry `34(4/3)` published centrally, so it
  needs a gate and no constant
- New suite `tests/machine/test_cpu_timing_miscellaneous.c` (128 checks)
- `test_cpu_timing_access_count.c` extended with `test_match_rows_b15`
  (36 forms + ILLEGAL), `test_miscellaneous_prefetch_exception_list`
  (21 forms, X-P13) and
  `test_move_from_sr_missing_read_exception_list` (7 forms, X-P14) plus
  a new helper — 101 checks
- Registration of X-C5, X-P13, X-P14, S-4

### Excluded

- **Fixing S-4** — CPU-architecture work, recorded not repaired
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- **No placeholder swap** — `MULU.W (An)` untouched
- Table 8-13, Table 8-4's starred residue — future batches
- Raspberry Pi 4 / bare-metal target work

---

# 7. Dependencies

ADR-0014 (Accepted, R0326) — Decision 1, Decision 5's Classes C and P,
and **Sec 8.3's quarantine**, whose last entry this Release discharges.
R0325's Research record, finding F-10 (Table 8-12). R0338's CLR
read-before-write finding (the contrast that identifies S-4).

---

# 8. Outputs

- 65 dispatch rows publishing real timing data — **Table 8-12 closed**,
  and **R0326 Sec 8.3's quarantine list fully discharged**.
- X-C5, X-P13, X-P14 and S-4 registered.
- 229 new checks (128 exposure + 101 cross-check).
- Zero regressions; `include/aminds/am_cpu.h` untouched;
  `test_cpu_timing_exposure.c` untouched.

---

# 9. Acceptance Criteria

R0349 is complete when:

- X-C5 is settled from the handler's own read count rather than by
  analogy, with the page-image limitation stated;
- the MOVE to CCR / MOVE to SR asymmetry is explained by measurement,
  not merely re-noted;
- S-4 is attributed to the CLR contrast rather than folded into S-1,
  and recorded as a CPU-implementation gap rather than repaired;
- both publication-placement errors are caught by tests rather than by
  inspection, and the CHK fix preserves the frozen unchanged-on-failure
  invariant;
- 23,181 checks before this Release; 23,410 after — exactly 229 new;
- `check_no_dynamic_allocation.sh` passes;
- the zero-diff list is empty.

---

# 10. Observable Result

`RTR` now publishes `{ CONVENTION, 20, 5, 0 }` while really performing
`(4/0)`. `MOVE CCR,(A0)` publishes `{ EXACT, 16, 2, 0 }` and performs
exactly that. `MOVE SR,(A0)` publishes `{ EXACT, 12, 2, 1 }` while
performing `(1/1)` — X-P14. `CHK` in bounds publishes
`{ EXACT, 10, 1, 0 }`; out of bounds the central entry replaces it.
Before this Release all 65 read `{ UNAVAILABLE, 0, 0, 0 }`.

---

# 11. Validation

- **Host-Side Automated Validation:** see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Opus). Settled X-C5 from
  `handle_rtr`'s own read count; measured all 65 forms and explained
  the MOVE to CCR/SR asymmetry; identified S-4 by contrast with R0338's
  CLR finding. Not escalated.
- **Gate 1 — Specification Approval** (Opus): this document plus the
  three `specs/` files.
- **Gate 2 — Architecture Review**: not run — no new mechanism. The
  `chk_check_bounds` signature change is a file-local static helper
  taking one more parameter, made to satisfy a frozen invariant.
- **Gate 3 — Implementation Readiness** (Opus, main session).
- **Gate 4 — Dual-Layer Validation** (Opus; Host-Side; Target N/A):
  clean out-of-tree build; caught two publication-placement errors
  (Section 5), both corrected and re-verified.
- **Gate 5 — Release Freeze** (Opus).

---

# 13. Out of Scope

Everything in Section 6's Excluded list.

---

# 14. Next Release

**Table 8-13 (MOVEP)** — 4 rows, the campaign's smallest remaining
table. Word Register→Memory 16(2/2), Memory→Register 16(4/0); Long
24(2/4) and 24(6/0). Verify the alternating-byte transfer's real access
shape before assuming the composition.

After it: **Table 8-4's starred residue** — MULU/MULS/DIVU/DIVS, 43
rows, Class M (`kind == MAXIMUM`), the campaign's final data batch and
**the one that retires the `MULU.W (An)` placeholder**. Then the rollout
is complete and only the bus-wiring Release (ADR-0015) remains, which is
architectural work requiring Francesco's approval, not a data batch.

---

# 15. Release Directory Structure

```
releases/
└── R0349_CPU_Instruction_Timing_Miscellaneous/
    ├── R0349_CPU_Instruction_Timing_Miscellaneous.md
    ├── specs/
    │   ├── instruction_timing_miscellaneous_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/README.md
    ├── host/validation_report_template.md
    ├── target/NOT_APPLICABLE.md
    ├── docs/README.md
    └── src/README.md
```
