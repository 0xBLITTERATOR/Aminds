# R0351 — Technical Specification: Table 8-4's Starred Residue

Release: R0351_CPU_Instruction_Timing_Mul_Div
Authority: ADR-0014 (Accepted, R0326) — Decision 1, Decision 4's
computed formulas, and **Decision 5's own open clause**, which reserves
the MULS/MULU classification decision for this batch.

## 1. Objective

Attach the 43 remaining Table 8-4 rows and complete the data rollout.

## 2. Scope

| Family | Rows | Kind |
|---|---|---|
| MULU (11 modes) | 11 | `EXACT`, formula |
| MULS (11 modes) | 11 | `EXACT`, formula |
| DIVU (10 memory modes; Dn attached at R0326) | 10 | `MAXIMUM` |
| DIVS (11 modes) | 11 | `MAXIMUM` |
| | **43** | |

## 3. The classification decision

ADR-0014 Decision 5 places MULS/MULU in Class M *"unless their batch
adopts the documented exact formula"*. F-10 records that formula
completely:

> "38+2n clocks where n is defined as: MULU: n = the number of ones in
> the `<ea>`; MULS: n = concatenate the `<ea>` with a zero as the LSB;
> n is the resultant number of 10 or 01 patterns in the 17-bit source;
> i.e., worst case happens when the source is $5555."

Nothing needs guessing, so Manifest Sec 6.4 is satisfied and Sec 7.3
decides: Historical Fidelity first — publish `EXACT`.

**DIVU/DIVS stay `MAXIMUM`.** The source gives them no formula, only
*"less than 10% difference between the best- and worst-case timings"*.
Deriving one would fabricate.

## 4. Formula and cell reconcile

| | Worst case | n | 38+2n | Printed |
|---|---|---|---|---|
| MULU | `$FFFF` | 16 | 70 | 70(1/0)+* |
| MULS | `$5555` | 16 | 70 | 70(1/0)+* |

Two different counting rules converging on exactly the printed starred
maximum is the check that formula and cell describe the same
instruction. The suite also asserts the cross values — MULU at `$5555`
is 54, MULS at `$FFFF` is 40 — proving the rules are genuinely distinct.

## 5. Composition

```
MULU/MULS:  n = (38 + Table8-1[mode].n) + 2 * count(source)
            r = 1 + Table8-1[mode].r      w = 0
DIVU:       n = 140 + Table8-1[mode].n    r = 1 + Table8-1[mode].r
DIVS:       n = 158 + Table8-1[mode].n    r = 1 + Table8-1[mode].r
```

MULU/MULS reuse the six-coefficient `am_cpu_movem_timing_t` R0347
introduced. Its name still says MOVEM because renaming it would touch
R0347's 28 constants and 28 call sites — incidental refactoring inside a
feature Release, which Manifest Sec 6.5 forbids. A future Release with a
reason to touch that code may generalise the name.

## 6. Why the finish helpers changed shape

All four families tail-call a shared `*_w_finish`, and `divu_w_finish`
has published `MAXIMUM` since R0326 using the **register** cell. Its own
comment anticipated this batch: *"the ten gated-0 `<ea>` sibling forms
that also reach it are masked by the dispatcher's backstop until their
own batch lands."*

Flipping gates alone would therefore have published the register cell
for memory forms — wrong by the EA term. Each helper now takes its
form's cell as a parameter. `mulu_w_finish`/`muls_w_finish` additionally
receive the formula struct and the source word they already hold, so the
count is computed where the operand lives.

Same structural reasoning as R0349's `chk_check_bounds`: the shared core
is the only place that knows the outcome, so it is the only correct
place to publish.

## 7. The placeholder's retirement

See the Release Document Section 3. The four call sites were rewritten
rather than retargeted because no un-attached form remains to retarget
to.

## 8. Error contract

Unchanged from ADR-0014.

## 9. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
