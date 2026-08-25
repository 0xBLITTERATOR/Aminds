# R0371 — Gate 0 Research: when an addressing-mode side effect commits

> **STATUS: superseded by the release document.** This is the ORIGINAL
> Gate 0 record, kept as written (with its arithmetic corrected in
> place) so the reasoning that led to a wrong conclusion stays visible.
>
> Its conclusion — F-2, that the side effect always commits — is
> **refuted**. Broadening the evidence as Gate 2 demanded showed the
> behaviour is instruction-specific: `MOVE.L -(An),Dn` commits on a
> faulting long read and `ADDX.L -(Ay),-(Ax)` does not. See
> `../R0371_Side_Effect_Commit_Investigation.md` §2 and §3 for the full
> matrix, and `gate2_review.md` for the verdict that forced it.
>
> Nothing here was ever implemented.

**Model / effort:** Fable, effort Max (read from the settings in force).

## Origin — a debt ADR-0017 itself instructed us to settle

ADR-0017 Decision 4 established, and Francesco ratified:

> *a mode's register side effect is committed by the layer immediately
> after its own memory access succeeds, and is never rolled back by a
> later failure in the same instruction.*

Its own scope note (U3) recorded that this is **not** universal in the
codebase, named the four BCD/extend predecrement handlers as
implementing the opposite all-or-nothing convention, and said the
divergence

> *is registered as architectural debt under §24.3, to be resolved
> against a primary source by whichever release next revisits it.*

R0370 revisited that family and closed half of the debt (the
same-register double predecrement). This release closes the other half —
and finds that the ratified rule itself is wrong, in a way neither
convention captured.

## F-1 — The measurement

`ADDX.W -(Ay),-(Ax)`, from the R0367 reference corpus, restricted to
cases whose **predecremented address is odd** and therefore faults with
an Address Error:

| | |
|---|---|
| cases | **817** |
| source register left **decremented** in the final state | **761** |
| source register left **unchanged** | **0** |
| neither — `Ay == A7`, see below | **56** |
| cases where SSP moved by exactly 14 (a group-0 frame) | 791 |

**Correction (Gate 2, F-8).** This table first read "761 / 0" with no
third row, which made it look exhaustive when 761 + 0 = 761, not 817.
The missing 56 are every case where `Ay` is `A7`: the exception switches
the processor to supervisor state, so `A7` names USP before the fault
and SSP after, and the comparison is not meaningful. Excluding them
leaves **761 decremented, 0 unchanged**.

Zero. Not "mostly": where the comparison is meaningful, the register is
**never** left unchanged.

Refined to a **subset** of those 817 — the cases where the source access
succeeds and only the **destination** address is odd (269 of them; the
other 548 have an odd source):

| register | committed | not |
|---|---|---|
| destination `Ax` | **269** | 0 |
| source `Ay` | 213 | 0 (after excluding `Ay == A7`) |

The 56 apparent exceptions were an artefact of the analysis, not of the
data: when `Ay` is `A7` the exception switches the processor to
supervisor state, so `A7` names USP before the fault and SSP after.
Excluding that case leaves **213 / 0**.

Worked example (`op=$D149`, `Ay=A1`, `Ax=A0`):

```
A1  AFB8CF05 -> AFB8CF03     predecremented, and $03 is the ODD address that faulted
A0  72635D9B -> 72635D9B     untouched: its own access never happened
ssp 0066077C -> 0066076E     -14: the group-0 frame was pushed
pc  00854CA0 -> 4F7AC24A     vectored
```

## F-2 — What this establishes

**The predecrement is committed BEFORE its access, and survives that
access failing.** Each operand's side effect belongs to its own address
computation, not to its access succeeding.

This is the well-known reason an MC68000 cannot resume from an Address
Error: by the time the fault is taken, addressing-mode side effects have
already altered the register file, and the stacked frame does not record
enough to undo them.

## F-3 — The change is invisible except on a fault

Load-bearing, and the reason this is a contained change rather than a
sweeping one: **if the access succeeds, committing before or after it is
indistinguishable.** No non-faulting case can tell the two apart. The
amendment therefore alters the fault path only, and every existing
non-faulting assertion in the repository must continue to hold
unchanged.

## F-4 — Authority

The Authorized source (MC68000 User's Manual) documents the group-0
exception frame and states that the processor cannot in general recover
from an address error, but it does not spell out the register file's
state at the fault. The manual is therefore **silent on the specific
question**, and does not contradict F-1.

Where the manual is silent and a **MAME-microcode-derived** corpus is
unanimous across **817** cases with zero counterexamples — 269 of which
are the destination-only subset, NOT an additional sample; the earlier
"817 + 269" was a double count (Gate 2, F-8) — this project adopts
the corpus's behaviour as a disclosed convention (the same discipline
R0370 applied to the BCD undefined domain). This is exactly the
"resolved against a primary source" instruction ADR-0017 left, executed
as far as the primary source reaches and disclosed beyond it.

## F-5 — Scope of the implementation

**WITHDRAWN — Gate 2, F-2 and F-3.** This section claimed the change was
confined to ten sites: `ea_read`, `ea_write`, and the eight hand-written
`-(Ay),-(Ax)` handlers.

The real population is **221** hand-written handlers that compute a
side-effecting address and then access it. All 213 unnamed ones
implement the very convention the ADR called wrong, so the release as
scoped would close an 8-site divergence while opening a 213-site one.

Worse, MOVEM must be **excluded rather than included**: its own
documented behaviour (`include/aminds/am_cpu.h:1353`) depends on
deferring the commit to the end of the transfer, and that is a
success-path behaviour, not a fault-path one.

The scope must be redone before this release proceeds.

## F-6 — This also answers an R0367 open question

R0367 recorded 3,655 exception cases across seven families in which
"state agreed on 0" — every case where our model faulted also disagreed
about the resulting state, a total split pointing at a structural cause
rather than many independent bugs. F-1 identifies one such cause. It is
not necessarily the only one, and this release does not claim to close
that debt entirely — only to remove this contributor and re-measure.
