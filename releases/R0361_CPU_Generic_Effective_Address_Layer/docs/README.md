# R0361 — Release-Specific Documentation

The 68000 defines an operand once. This release says it once.

## What the reviews changed, and what they got wrong

Gate 2 ran two independent architecture reviews, the second blind by
construction (both launched in parallel, neither able to see the
other). Both returned PASS WITH CONDITIONS; the merged union of 15
conditions is applied in ADR-0017. The architecture survived intact —
what did not survive was four of the ADR's own justifications, and
that distinction is the point of running the gate at all.

The most consequential find was invisible to the first pass: **the ADR
contradicted itself** on whether the layer commits register side
effects or hands them back "pending" for the caller to apply. Those are
two different CPUs. The pending reading breaks both of R0360's frozen
assertions about `MOVE.L (An)+,(An)+`, because the destination address
would then be computed from an un-incremented register. Two competent
implementers would have shipped different machines from the same
document.

But reviews are evidence, not verdicts, and two of their findings did
not survive checking:

- **Pass 1's proposed timing invariant is wrong as written.** It
  charges a memory destination as if it were read; run over the tables
  it reports 168 false violations out of 216 and would have installed a
  broken check into the test suite. Corrected — the destination
  contributes only its own extension-word reads — it reproduces 215 of
  216 cells.
- **Pass 2 was right where this release was wrong.** It reported 62
  frozen timing constants where this release's own Gate 1 evidence
  claimed 60. The 60 was an extraction artefact: two definitions are
  column-aligned and the pattern demanded a single space. Re-run
  tolerantly: 62, all matching.

Both corrections are recorded in the ADR rather than quietly applied.

## The one number nobody may write down

`MOVE.L (d16,PC),(xxx).L` is printed 32(5/2) in Table 8-3. The additive
structure of the table says 32(6/2), the access pattern agrees, and
research finding F-10 flagged the cell as transcription-suspect four
releases before this one existed. Every piece of evidence points the
same way — and ADR-0014 still forbids writing the number down, because
a structural argument is not a page image.

So the model does not write it down. That single dispatch row carries
`publishes_timing = 0` and publishes UNAVAILABLE: the disclosed-absence
mechanism the project built in R0326 for precisely this case, used here
for the first time in 1,394 rows. 279 cells EXACT, one honest gap, and
the quarantine stays open for whoever obtains the page image.

Getting this right cost nothing and would have been easy to get wrong:
the evidence document's first issue *did* publish the number, and the
blind review caught it.

## The regression proof that mattered

The 62 retired handlers' assertions were the argument for replacing
them rather than running two code paths. Before migrating anything,
Gate 3 ran the new layer against the untouched test corpus: **exactly
12 checks failed, in exactly the six test functions predicted at Gate
2, and nothing else.** No seventh assertion expired. `test_cpu_move`
still reports exactly 2,293 passing checks, unchanged.

And then the check no internal test substitutes for: R0359's two real
compiled binaries, not rebuilt, executed through the rewritten MOVE
path and produced **identical output at identical step counts and
identical colour-clock totals** — 85 steps / 757 CCK and 224,517 steps
/ 1,026,552 CCK. A generic layer that reproduces a quarter-million
instructions of real compiled code cycle-for-cycle is a different
quality of evidence from a suite of hand-written cases.

## What is registered rather than solved

The ADDX/ABCD family implements the *opposite* side-effect convention —
all-or-nothing commit, where MOVE commits per operand. Both are in
force in the same file. R0361 does not touch it (§6.5) and registers it
as §24.3 debt: the next release to revisit that family settles it
against a primary source. Naming it is the difference between debt and
a landmine.
