# ADR-0019 — An addressing mode's side effect commits before its access

- **Status:** **WITHDRAWN** (2026-08-25). Failed Gate 2, and its central
  decision was then **refuted by this project's own broadened
  evidence**. Never implemented; no code was ever written against it.
  Retained as a record of a decision correctly not taken.
- **Date:** 2026-08-25
- **Amends:** ADR-0017 Decision 4 (ratified 2026-08-24)
- **Release:** R0371
- **Supersedes:** nothing

## Why this ADR was withdrawn

Gate 2 returned FAIL with nine blocking findings, one of which (F-7) was
that the evidence covered a single instruction at a single size while
the change would alter the layer serving MOVE, Scc and BTST.

Gathering that broader evidence **refuted Decision 1.** The side effect
does not always commit. It commits in some instruction/mode/size
combinations and not others, unanimously within each, and the split is
**instruction-specific rather than a property of the addressing mode**:
`MOVE.L -(An),Dn` commits on a faulting long read, while
`ADDX.L -(Ay),-(Ax)` does not — same mode, same size, same direction.

A rule stated at the effective-address layer, which is what Decision 1
proposed, cannot express that. Adopting either reading of why the two
differ — real microcode divergence, or a MAME inconsistency — would be
fabricated knowledge (§6.4).

The measured matrix is in
`releases/R0371_Side_Effect_Commit_Investigation/`, and the query that
produces it is committed at `tools/vecquery_sideeffect.py`.

## Gate 2 outcome

**This ADR did not pass its Gate 2 review and is not in force.** Nine
blocking findings; the release returned to Gate 0 and Gate 1. Three of
them were re-verified independently before the verdict was accepted:
"observable only on a fault" is false (the memfault harness makes a
second, non-fault failure channel observable at 1,981 documented sites);
MOVEM supplies a success-path counterexample at the rule's stated scope;
and two figures below were wrong and are corrected in place.

The reviewer judged the *direction* probably correct and supplied a
better argument for it than this draft made: a byte access can never
raise an Address Error, which is exactly why R0370 measured ADDX.B at
100% while ADDX.W sat at 67.32%.

The text below is left standing, corrected, as the starting point for
the redraft — narrowed per the reviewer's recommendation to single-access
operands, with MOVEM's multi-transfer forms explicitly excluded.

## Context

ADR-0017 Decision 4, as ratified, reads:

> *a mode's register side effect is committed by the layer immediately
> after its own memory access succeeds, and is never rolled back by a
> later failure in the same instruction.*

That decision's own scope note recorded that the rule was a
**restatement of what the MOVE handlers already did**, verified without
counterexample, but explicitly *not* universal: four predecrement
handlers implemented the opposite all-or-nothing convention, and the
divergence was registered as §24.3 debt "to be resolved against a
primary source by whichever release next revisits it."

Nothing at the time distinguished the two conventions, because nothing
in the repository could observe a failing access. The R0367 reference
vectors can.

## Decision

**1. The side effect commits before the access, not after.**

An addressing mode's register side effect (`-(An)` predecrement,
`(An)+` postincrement) is committed as part of computing the effective
address, **before** the memory access that uses it. It is not
conditional on that access succeeding, and it is never rolled back.

**2. Each operand owns its own side effect.**

The source operand's side effect is committed when the source address is
computed. If the source access faults, the source register is already
committed and the destination register is untouched, because the
destination's address was never computed.

**3. Nothing else in Decision 4 changes.**

"Never rolled back by a later failure in the same instruction" stands
and is strengthened: it now also holds for a failure of the mode's *own*
access. The source-before-destination evaluation order stands unchanged.

**4. The §24.3 debt is discharged.**

The all-or-nothing convention in the extend/BCD predecrement handlers is
not an alternative reading to be preserved; it is wrong. With R0370's
same-register fix and this decision, all eight are brought to one rule
and ADR-0017's registered divergence is closed.

## Evidence

From the R0367 corpus, `ADDX.W -(Ay),-(Ax)` restricted to cases whose
predecremented address is odd and therefore faults:

- 817 cases; **761 leave the register decremented, 0 leave it
  unchanged**, and 56 are `Ay == A7`, where the supervisor switch makes
  the comparison meaningless. 791 show the group-0 frame (SSP −14).
- Restricted further to a faulting destination with a sound source: the
  destination register is committed in **269/269**, and the source in
  **213/213** once the `A7` supervisor-switch artefact is excluded.

Zero counterexamples in either direction.

## Status of the claim

The Authorized source documents the group-0 frame and the MC68000's
general inability to recover from an address error, but **does not state
the register file's contents at the fault**. It is therefore silent on
this question rather than contradicting it.

This decision is consequently a **disclosed convention over behaviour
the manual does not specify**, adopted because a hardware-derived corpus
is unanimous over **817** relevant cases (the 269 destination-only cases
are a subset of those 817, not an additional sample — the earlier
"1,086" double-counted). It is the same discipline R0370
applied to BCD's undefined domain, and it is recorded as such rather
than presented as documented fact.

**Falsifying trigger:** a bus-level hardware trace, or a Motorola
statement about register state at an address error, showing the side
effect absent. The behaviour would then revert to ADR-0017's original
wording and this ADR would be superseded.

## Consequences

**Observable only on a fault.** If an access succeeds, committing before
or after it is indistinguishable. No non-faulting behaviour changes, and
every existing non-faulting assertion in the repository must continue to
hold — which is how this amendment is verified as contained rather than
sweeping.

**Address-error recovery becomes correctly impossible.** The model now
reproduces the reason the hardware cannot resume: the register file has
already moved when the frame is pushed.

**Implementation is surgical**, because ADR-0017 centralised it: the
single `ea_commit_side_effect` helper is called earlier in `ea_read` and
`ea_write`, and the eight hand-written `-(Ay),-(Ax)` handlers commit
their predecrements before their reads.

## What ratification commits Francesco to

- Amending a decision he ratified on 2026-08-24, in the direction the
  same decision's scope note asked for.
- Accepting a **convention over manual-silent behaviour**, justified by
  an emulator-derived corpus rather than by Motorola documentation —
  with the falsifying trigger above.
- Closing ADR-0017's §24.3 debt on the basis of that convention.
- Leaving unchanged everything the manual does specify: operand
  evaluation order, the A7 byte exception, alignment, and the frame
  format itself.

If he does nothing, the code ships under this ADR marked "Accepted
subject to ratification", as ADR-0015, ADR-0016 and ADR-0017 did before
their own ratification.
