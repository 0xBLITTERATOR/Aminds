# R0298 — CHK.W Dy,Dx Semantics

## Encoding

`CHK.W Dy,Dx`: `0100 xxx 110 000 yyy`, base `0x4180`, MASK `0xF1F8`
(the same Dn,Dn shape ADD/SUB/AND/OR/ADDX/SUBX/ABCD/SBCD already use).
CHK is always word-sized on real MC68000 hardware — no `.L` form
exists until 68020+, architecturally out of this project's own target
scope.

Occupies opmode `110` in the `0100 xxx ooo mmmrrr` row LEA's own
opmode `111` already occupies.

## Semantics

```
value = (int16_t)(Dx & 0xFFFF)
bound = (int16_t)(Dy & 0xFFFF)

if value < 0:
    N = 1
    trap(vector 6)
elif value > bound:
    N = 0
    trap(vector 6)
else:
    pc += 2   # genuine no-op; N/Z/V/C untouched
```

`trap(vector 6)` reuses `am_cpu_raise_exception` verbatim, pushing the
address of the instruction AFTER CHK (matching TRAP's/TRAPV's own
convention).

## CCR

| Field | No trap | Trap (value<0) | Trap (value>bound) |
|-------|---------|------------------|----------------------|
| N | untouched | SET | CLEARED |
| Z | untouched | untouched | untouched |
| V | untouched | untouched | untouched |
| C | untouched | untouched | untouched |
| X | never affected (any case) |

This codebase's own documented resolution of the Motorola manual's
"Undefined" status for `N` (in the no-trap case) and `Z`/`V`/`C` (in
all cases): rather than compute an arbitrary deterministic value, this
Release leaves them exactly as they were, extending `X`'s own explicit
"Not affected" rule to every field the manual does not actually define
for the outcome that occurred.

## Comparison with R0293's ABCD/SBCD/NBCD Resolution

R0293 faced a similar "Undefined" question for `N`/`V` and chose to
compute a deterministic value on every execution, because ABCD/SBCD/
NBCD's own CCR update happens unconditionally regardless of outcome —
some value must be written every time. CHK's own control flow is
different: it has a genuine "sometimes nothing happens" branch (the
in-bounds case), so "leave it alone" is a coherent, available option
that was never available to ABCD/SBCD/NBCD. Both resolutions are
internally consistent; which one applies depends on whether the
instruction's own control flow has a true no-op branch.

## Full Atomicity

`N` is computed into a local variable first. It is committed to `sr`
only immediately before calling `am_cpu_raise_exception`, and if that
call fails (e.g. the push itself fails due to an `ssp` too small),
BOTH `pc` and `sr` are restored to their pre-instruction values —
the same "cpu completely untouched on failure" invariant every
fallible handler in this codebase honors.
