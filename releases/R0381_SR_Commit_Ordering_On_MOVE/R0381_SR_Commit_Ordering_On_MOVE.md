# R0381 — The SR Commit Order on MOVE: the Same Question as R0371

**Status:** FROZEN — **Date:** 2026-08-25
**CPU behaviour changed:** **none.** `git diff` on `src/` and
`include/` is empty.

## 1. Gate 0's first obligation, and its answer

The campaign brief §4.3 gives this release one question to answer before
any other:

> *"This is a **commit-ordering** question, and it is adjacent to — but
> not the same as — the side-effect question R0371 investigated and left
> open. **Gate 0's first obligation is to determine whether it is the
> same question wearing different clothes.** If it is, this release ends
> as R0371 did… That is an acceptable outcome and must be stated as
> acceptable in the release document before the work starts, so that
> finishing empty is not experienced as failure."*

**It is the same question. R0381 ends as R0371 ended.**

## 2. What the brief got backwards, and it matters

§4.3 describes the divergence as: *"the frame carries our CCR `0D` where
the corpus carries `00`: the condition codes are updated before the
faulting access, where the corpus updates them after."*

**It is the other way round.** Measured, our stacked SR equals the
**initial** SR in every diverging case:

```
  op=3080  initial=2416  ours=2416  theirs=2410
  op=3083  initial=A50C  ours=A50C  theirs=A500
  op=308A  initial=850E  ours=850E  theirs=8500
```

**We do not update the flags at all** when the access faults — the
handler returns before `set_nz_flags` is reached. **The corpus updates
them before the fault.** The direction of any fix is therefore the
opposite of the one §4.3 implies, which is why establishing it first
mattered.

## 3. The rule that looked clean

Classifying every faulting MOVE by **which access faulted**:

| | source read faults | destination write faults |
|---|---|---|
| MOVE.w | SR unchanged **839 / 839** | updated 604, unchanged 44 |
| MOVE.l | SR unchanged **869 / 869** | updated 471, unchanged 147 |

The source-read half is **unanimous** and suggests a statable rule:
*MOVE computes its condition codes after reading the source and before
writing the destination.*

Every one of MOVE.w's 44 "unchanged" cases is a **coincidence** — the
computed CCR happens to equal the initial one. **Zero unexplained.**
MOVE.w follows the rule perfectly.

## 4. And where it frays

MOVE.l does not.

Computing the expected CCR from the **true 32-bit source value** — for
register sources, where it can be read exactly — of the 147 unchanged
cases:

| | |
|---|---|
| memory source, not evaluated here | 23 |
| register source, computed CCR **equals** initial (coincidence) | 13 |
| register source, computed CCR **differs** — genuinely not updated | **111** |

**111 cases where the destination write faulted and the flags were
demonstrably not updated.** No discriminator separates them from the 471
where they were: not the source addressing mode, not the number of
prior writes.

*(An earlier pass reported 131 unexplained. That was my own error:
the corpus's `we` transaction is `.w` even for a long — the 68000 writes
a long as two word cycles and faults on the first — so computing N and Z
from a 16-bit value while claiming 32-bit width was wrong. Corrected
here, and recorded rather than quietly fixed, because it is the third
time in this campaign that an analysis error produced a false
counterexample.)*

## 5. Why this is R0371's question

R0371 investigated whether an addressing mode's **register side effect**
commits before or after its access, and found the behaviour split by
**operand size**: `-(An)` at word size commits, at long size it does
not, unanimously within each, with no rule covering both.

R0381 investigates whether the **condition codes** commit before or
after the access, and finds the behaviour split by **operand size**:
MOVE.w follows the rule perfectly, MOVE.l violates it in 111 of 618
destination faults.

**Same shape, same axis, same failure to yield a statable rule.** These
are not two debts. They are one phenomenon — *what a 68000 has already
committed when a group-0 fault is taken* — observed through two
different pieces of state.

That is a more useful characterisation than R0371 could produce alone,
and it is this release's actual deliverable.

## 6. What is NOT concluded

That MOVE.w should be changed on its own. Changing word-size behaviour
to match while leaving long-size behaviour divergent would encode half
of a phenomenon nobody understands, and would make the model internally
inconsistent in exactly the way R0378 showed §4.5's RTR claim was not.

The manual says nothing about condition-code state at a group-0 fault —
consistent with it declaring the stacked PC outright **unpredictable**
(R0378's Gate 0). A single implementation's split-by-size behaviour is
not evidence of an architectural rule.

## 7. The debt, re-registered

ADR-0017's §24.3 debt now reads: **when a group-0 fault is taken, what
has the CPU already committed?** Measured for two kinds of state:

| state | word | long |
|---|---|---|
| `-(An)` register side effect (R0371) | committed | **not** committed |
| MOVE condition codes (R0381) | committed | committed in 471 of 618 |

Resolving it needs what R0371 said it needed and this release confirms:
a bus-level hardware trace, or Motorola microcode documentation. Neither
is available, and adopting one implementation's answer would be
fabricated knowledge (§6.4).

## 8. Verification

- `git diff` on `src/` and `include/`: **empty**.
- `verify`: 25,446 PASS, zero FAIL. MCL68: `ALL_DONE` at 1,611,724.
- The status register divergence count is unchanged at **1,047**, as it
  must be for a release that changes nothing.
