# Specification — Side-Effect Commit Order

Normative for R0371. Implements ADR-0019.

## S-1 — The rule

An addressing mode's register side effect — `-(An)` predecrement,
`(An)+` postincrement — is committed **as part of computing the
effective address**, before the memory access that uses it.

It is **not** conditional on that access succeeding, and it is never
rolled back: not by its own access failing, and not by a later failure
in the same instruction.

## S-2 — Ownership

Each operand owns its own side effect. If the source access faults, the
source register is already committed and the destination register is
untouched — the destination's address was never computed.

ADR-0017's evaluation order is unchanged: the source operand is fully
evaluated, side effect included, before the destination's effective
address is computed.

## S-3 — The address used is the computed one

The access uses the address the mode computed, not a re-read of the
register. For `-(An)` these are the same value; for `(An)+` they are
not, and the access must use the **pre-increment** address. Committing
earlier must not change which address is accessed.

## S-4 — Why this is a contained change, and how that is verified

Committing before or after a **successful** access is
indistinguishable: the access uses an address computed before either
commit, and every later step of the instruction — including the
destination's own address computation, per S-2 — already ran after the
commit under both orderings.

The change is therefore observable **only when an access faults**.

This is not merely asserted; it is what makes the verification tractable
and it must be checked as follows:

- Every existing non-faulting assertion in the repository must continue
  to hold **unchanged**. A release implementing S-1 that has to weaken
  or edit a non-faulting test has either found a counterexample to this
  paragraph or introduced a defect, and must stop and say which.
- The reference-vector agreement figures for non-faulting cases must not
  move.

## S-5 — Scope

`ea_commit_side_effect` is the single helper. Its two call sites in
`ea_read` and `ea_write` move to before the access.

Outside the layer, every handler that computes an address with a side
effect and then performs its own access commits before that access. At
the time of writing that is the eight `-(Ay),-(Ax)` handlers — `ABCD`,
`SBCD`, and `ADDX`/`SUBX` at all three sizes.

**Any handler outside this list that computes a side-effecting address
and accesses it is in scope and must be brought to S-1**; the list is a
statement of what exists, not a limit on the rule.

## S-6 — Disclosure

The Authorized source does not state the register file's contents at an
Address Error. S-1 is therefore a **convention over manual-silent
behaviour**, adopted because the R0367 corpus is unanimous across 1,086
relevant cases with zero counterexamples.

It carries ADR-0019's falsifying trigger: a bus-level hardware trace, or
a Motorola statement about register state at an address error, showing
the side effect absent.
