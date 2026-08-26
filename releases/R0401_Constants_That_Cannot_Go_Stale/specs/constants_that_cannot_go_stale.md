# Specification — Figures That Describe the System

## S-1 — A figure describing the system is computed or asserted, never transcribed

R0387's S-5 generalised: *a dropped case leaves the denominator, so
every percentage above it is quietly wrong.* A transcribed figure fixes
today and goes wrong silently tomorrow.

**Correcting a stale figure without changing how it is produced leaves
the class open.** That is why this release's headline number is how many
figures became computed or asserted, not how many were corrected.

## S-2 — One place owns a figure; prose refers to it

The dispatch counts live in `test_cpu_dispatch_index.c`, which asserts
them exactly so that adding a row fails the build. Comments elsewhere
**point there** rather than restating.

Restating is what produced six copies of `44,944`, three of `1,394`
and one derived `20,592` that nobody noticed had gone wrong.

## S-3 — Distinguish an invariant from data

The dispatch table's row **count** is data: it moves, and a test owns
it. The **cap** the row+1 encoding imposes is an invariant: it is a
property of the design and cannot move without the design moving.

**Data is asserted by a test; an invariant is asserted by the
compiler.** Putting the two in one sentence, as the old comment did, is
what let a moving number hide inside a fixed claim.

## S-4 — Never print a computed figure beside a transcribed one

The benchmark printed `rows` from `sizeof()` beside a literal
`44,944`. **This is worse than printing neither**: the true number
lends the false one its credibility, and a reader has no way to tell
which is which.

## S-5 — A program that names a release will be wrong nearly always

`amcheck` printed `R0001_Project_Foundation` for four hundred
releases. A program reports what it can **attest** - what it measured -
and points at the state file for where the project stands.

## S-6 — An absent oracle is stated unconditionally

`verify` names which oracles it exercised and which it did not, printed
whether or not the missing one is present, without failing and without
searching for it. A green run that silently omits the oracle which found
most of the project's real defects is a misleading green run.
