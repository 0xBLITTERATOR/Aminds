# R0302 — Release-Specific Documentation

R0302 introduces **no new ADR**. Two more `k_opcode_table` rows,
reusing the already-proven dispatch mechanism (ADR-0007) unchanged.

## A genuinely new mechanism, still no new ADR

MULU.W/MULS.W introduce the first width-widening result in this
codebase's own history (16-bit x 16-bit -> 32-bit), which is a
data-flow detail specific to these two handlers, not a change to the
CPU-Memory interaction shape, the dispatch mechanism, or any other
architectural boundary ADR-0001 through ADR-0009 govern. Reasoned
through explicitly, not assumed from precedent, following the same
discipline every recent Release has applied before concluding "no new
ADR."

## The ninth "own regression opcode now real" correction

Implementing MULU.W at `0xC0C0` collides with `test_cpu_and.c`'s own
`OPCODE_AND_OPMODE_011_SHAPE` regression constant, which had asserted
this exact opcode as "not yet implemented" since R0016. All 49 sites
using that constant share an identical setup (a fresh, zeroed `cpu`),
so `MULU.W D0,D0` always computes `0 * 0 == 0` at those sites — a
genuine value no-op, but `Z` newly becomes set. Corrected via a
Python regex script matching the exact two-CHECK assertion block
across all 49 occurrences uniformly, verified via a full rebuild and
standalone test run before folding the correction into this Release's
own scope.

## Choosing to bundle, not split, MULU and MULS

Per the CPU Release Optimization Protocol's own "batch aggressively
when a pattern is proven" guidance: MULU.W and MULS.W share the
identical width-widening mechanism, differing only in whether the
16-bit operands are read as signed or unsigned before the multiply —
the same class of difference ABCD/SBCD (R0293) and RESET/STOP (R0301)
already bundled successfully. Deliberately NOT bundled with DIVU/DIVS,
which introduce a genuinely distinct trap mechanism, matching the
NEG/NEGX and ADDX/ABCD split precedent.

See `specs/mulu_muls_semantics.md` for the full instruction-semantics
treatment, including the V/C-unconditionally-clear derivation.
