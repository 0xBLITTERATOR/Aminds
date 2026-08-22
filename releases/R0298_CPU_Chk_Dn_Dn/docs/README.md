# R0298 — Release-Specific Documentation

R0298 introduces **no new ADR**. One more `k_opcode_table` row,
reusing `am_cpu_raise_exception` and TRAP's/TRAPV's own already-
established conventions verbatim.

## Why CHK got the OTHER answer to R0293's own "Undefined" question

R0293's own ABCD/SBCD/NBCD Release established this codebase's first
resolution for architecturally "Undefined" CCR fields: compute a
deterministic value anyway (N from result sign, V unconditionally
cleared), because those instructions' own CCR update happens on every
single execution with no branch that skips it. CHK looks superficially
similar (another "Undefined" field, another judgment call to make) but
its own control flow is genuinely different: the overwhelmingly common
case in real software is the IN-BOUNDS case, where CHK is architecturally
a no-op beyond advancing pc. This gives CHK a real branch that ABCD/
SBCD/NBCD never had, and this Release deliberately takes the OTHER
defensible option available in that branch: leave the CCR completely
alone, extending X's own explicit "Not affected" rule (already used
everywhere in this codebase) to the other three genuinely-undefined-here
fields too. Neither resolution is "more correct" in the abstract - the
right choice depends on whether the instruction's own control flow has
a genuine no-op path, and this Release states that reasoning explicitly
rather than mechanically repeating R0293's own precedent.

## Why only Dy,Dx this Release

CHK's own real hardware source is a general read-only twelve-form
`<ea>`, the same breadth this codebase already proved out for MOVEA/
CMPA. This Release deliberately does NOT attempt all twelve forms at
once: CHK's own underlying MECHANISM (compare a register against zero
and an upper bound, then conditionally trap) had never been built in
this codebase before, so proving it correct on the simplest possible
source (a second data register) first - before extending it across
eleven more addressing-mode variations - follows the same
"register-direct first" discipline nearly every other multi-form
family in this codebase's own history has used (ADD, SUB, AND, OR, CMP
all started as `Dn,Dn`). The remaining source forms are explicitly a
disclosed scope gap for a future batch Release, not a limitation
discovered after the fact.

See `specs/chk_semantics.md` for the full instruction-semantics
treatment, including the CCR-resolution comparison table against
R0293's own choice.
