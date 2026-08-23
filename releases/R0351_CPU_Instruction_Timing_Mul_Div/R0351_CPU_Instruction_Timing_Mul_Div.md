# Release R0351
## CPU Instruction Timing — Data Batch B17 (Table 8-4's Starred Residue)
### The instruction-timing data rollout's final batch

**Release ID:** R0351
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — twenty-seventh Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

**Model actually in force (Gate Model Policy rule 14):** **Opus**, set
by Francesco at the CLI — a recorded deviation from rule 11's Sonnet
default.

---

# 1. Purpose

R0351 attaches Table 8-4's starred MULU/MULS/DIVU/DIVS residue — 43
rows — and **completes the instruction-timing data rollout**. All 1164
dispatch rows now publish; none reads `UNAVAILABLE`.

---

# 2. Gate 0 — the decision this batch owned

ADR-0014 Decision 5 defines Class **M** and names its members, with one
clause left open for exactly this Release:

> **M** — tabulated maxima published as `MAXIMUM` (DIVS/DIVU; the
> starred Table 8-8 long forms; **MULS/MULU unless their batch adopts
> the documented exact formula**).

So the batch had to choose, and the choice was not free-form. F-10
records the formula in full:

> "38+2n clocks where n is defined as: MULU: n = the number of ones in
> the `<ea>`; MULS: n = concatenate the `<ea>` with a zero as the LSB;
> n is the resultant number of 10 or 01 patterns in the 17-bit source;
> i.e., worst case happens when the source is $5555."

**Both definitions are complete.** Nothing needs guessing, so Manifest
Sec 6.4 raises no objection, and Sec 7.3's priority order — Historical
Fidelity ahead of everything else — settles it: MULU and MULS publish
**`EXACT`**, with `n` computed per execution from the real source
operand.

**DIVU and DIVS do not get the same treatment**, and deliberately so.
The source offers them no formula, only *"less than 10% difference
between the best- and worst-case timings"*. Inventing one would be
fabrication; they stay Class M and publish `MAXIMUM`.

## 2.1 The arithmetic check that the formula and the cell agree

A documented formula and a documented maximum have to be reconcilable,
or one of the two readings is wrong. They are:

| | Worst case | n | 38+2n | Printed cell |
|---|---|---|---|---|
| MULU | `$FFFF` (sixteen ones) | 16 | **70** | 70(1/0)+* |
| MULS | `$5555` (named in the source) | 16 | **70** | 70(1/0)+* |

Both converge on exactly the starred maximum, from two different
counting rules. Both are asserted in the suite, and the tests also
assert the *other* value for each — MULU at `$5555` gives 54, MULS at
`$FFFF` gives 40 — so the two formulas are shown to be genuinely
different rather than accidentally interchangeable.

## 2.2 What R0326 had already arranged

`divu_w_finish` has published `MAXIMUM` since R0326's proof set, and
its own source comment predicted this batch precisely:

> "Published from here, not from the handlers, because this shared core
> is the only place that distinguishes the three outcomes; **the ten
> gated-0 `<ea>` sibling forms that also reach it are masked by the
> dispatcher's backstop until their own batch lands.** The '+' word
> effective-address term of both cells is 0 for the Dn-source form
> R0326 attaches."

That is why flipping gates alone would have been wrong: the memory
forms reach the same shared core but need the **composed** cell, not
the register one. All four `*_w_finish` helpers therefore take their
form's cell as a parameter — the same structural fix R0349 applied to
`chk_check_bounds`, and for the same reason: the shared core is the only
place that knows the outcome.

---

# 3. The placeholder retires with no successor — a rewrite, not a swap

Since R0326 this campaign has always kept one deliberately un-attached
opcode as a live demonstration that the row gate really masks missing
data. It moved six times: `MOVE.L (An),Dn` → `CLR.W` → `TST.W` →
`ASL.W (An)` → `CMPM.W (An)+,(An)+` → `MULU.W (An)`.

This Release attaches the last gated-0 row. **There is no seventh
placeholder, because there is nothing left un-attached** — 1164 of 1164.

Gate 4 was run before touching the tests and failed as predicted. The
four call sites were then **rewritten**, not retargeted:

- `test_an_unattached_form_reports_unavailable` →
  `test_the_rollout_posture_has_ended`, asserting that the
  longest-serving placeholder now publishes `EXACT 42(2/0)` — the MULU
  formula at n=0 composed with Table 8-1's `(An)` word EA time.
- `test_an_unattached_trapped_form_reports_unavailable` →
  `test_a_trapped_form_publishes_the_entry_it_reaches`. Its old
  assertion (a gated-0 row's central publication stays masked) can no
  longer be exercised, so it becomes the positive fact worth keeping
  permanently: an execution consumed by an Address Error publishes the
  **entry's** cost, `CONVENTION 50(4/7)` — convention X-C2 — because
  every handler in this codebase leaves its own publish off the trapped
  path.
- `test_publication_is_deterministic` — kept; only the comment
  explaining why that opcode was chosen has expired.
- `test_an_unattached_form_is_measured_and_recorded` →
  `test_the_last_placeholder_now_matches`. It used to *measure* a form
  and deliberately assert nothing about a documented cell, because none
  existed. Now the measurement is compared. That single change is the
  campaign in miniature.

This is R0345's rewrite-not-swap treatment applied a second time, and
for the same reason: the subject changed state, so the assertion
follows it rather than moving to a different subject.

---

# 4. Scope

### Included

- 2 new counting helpers, `mulu_source_count` and `muls_source_count`,
  implementing the two documented definitions
- 21 `MAXIMUM` cell constants (DIVU's 10 memory forms, DIVS's 11) —
  DIVU's register cell is R0326's own and is reused, not duplicated
- 22 formula constants for MULU/MULS, reusing the six-coefficient
  `am_cpu_movem_timing_t` R0347 introduced
- Four `*_w_finish` helpers gain their form's cell as a parameter;
  `divs_w_finish` gains publication on both non-zero-divisor outcomes
- 44 call sites updated; **43 row-gate flips**
- New suite `tests/machine/test_cpu_timing_mul_div.c` (96 checks)
- The four placeholder rewrites (Section 3)

### Excluded

- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to the other machine headers/sources, `src/hal/**`
- Any wiring into `am_machine_step` — **that is ADR-0015's work**
- Raspberry Pi 4 / bare-metal target work

---

# 5. Outputs

- 43 dispatch rows attached; **Table 8-4 closed and the data rollout
  complete — 1164 of 1164 rows publish.**
- 97 new checks (96 suite + 1 from the rewrites).
- Zero regressions; `include/aminds/am_cpu.h` untouched throughout the
  entire campaign.

---

# 6. Acceptance Criteria

R0351 is complete when the MULS/MULU choice is made on the documented
formula rather than by default; both worst cases are asserted and shown
to reach the printed 70; DIVU/DIVS stay `MAXIMUM` with the reason
recorded; the placeholder rewrites follow an observed Gate 4 failure;
23,426 checks before and 23,523 after; the allocation check passes; and
the zero-diff list is empty.

---

# 7. Observable Result

`MULS.W D0,D0` with `D0 = $5555` publishes `{ EXACT, 70, 1, 0 }` — the
documented worst case, reached by formula rather than by tabulation.
With `D0 = $FFFF` it publishes `{ EXACT, 40, 1, 0 }`, while `MULU.W`
with the same source publishes `{ EXACT, 70, 1, 0 }`. `DIVS.W (A0),D0`
publishes `{ MAXIMUM, 162, 2, 0 }`. Before this Release all 43 read
`{ UNAVAILABLE, 0, 0, 0 }`.

---

# 8. Validation

- **Host-Side Automated Validation:** see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable.

---

# 9. Gate Evaluation

Gates 0, 1, 3, 4, 5 on Opus, main session. Gate 2 not run — ADR-0014
Decision 5 delegates the MULS/MULU choice to this batch explicitly, and
the computed-`n` mechanism is R0343's and R0347's, already approved.
Gate 4: clean out-of-tree build, run before the placeholder rewrites to
observe the predicted failure.

---

# 10. What Remains in the Milestone

**The data rollout is finished. What is left is not a data batch.**

The bus-wiring Release (**ADR-0015**) must decide the timed bus path:
ADR-0013 Alternatives C's obligations (a)–(i), `am_machine_step`
clauses (ii)–(iii), the even-slot rule (H-3), the interrupt boundary
poll and the STOP state. That is **architectural work** — it needs
research, a new ADR, a Gate 2 Architecture Review and **Francesco's
approval**. Manifest Sec 6.3 is explicit that core architecture is never
modified unilaterally, and the Preface reserves final authority over
architecture and release approval to Francesco.

Two CPU-implementation gaps this campaign surfaced are recorded in the
milestone state file and belong to the CPU Architecture milestone, not
here: Scc's missing memory-form addressing modes (R0341) and S-4,
`handle_move_sr_dest_*`'s missing read-modify-write read (R0349).

---

# 11. Release Directory Structure

```
releases/
└── R0351_CPU_Instruction_Timing_Mul_Div/
    ├── R0351_CPU_Instruction_Timing_Mul_Div.md
    ├── specs/ (3 files)
    ├── tests/README.md
    ├── host/validation_report_template.md
    ├── target/NOT_APPLICABLE.md
    ├── docs/README.md
    └── src/README.md
```
