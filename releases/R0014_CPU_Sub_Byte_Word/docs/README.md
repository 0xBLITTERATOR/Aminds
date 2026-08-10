# R0014 — Release-Specific Documentation

R0014 introduces **no new ADR** — the 9th consecutive Release reaching
this determination (after R0006 through R0013), each reasoned fresh
against Manifest §7.5's actual bar rather than assumed from precedent.

The dispatch mechanism (ADR-0007) is untouched: two more rows,
mechanically the same "N+1th row" every Release since R0005 has added.
Combining three previously-separate idioms (two-sided partial-width
read/write, widen-for-flags-only N/Z, and real V/C/X computation - now
at the narrower width itself, using SUB.L's own formulas) in one
handler body is a data-flow/instruction-semantics detail
(`specs/sub_semantics_bw.md`), not an architectural boundary change.
No existing boundary moves: ADR-0005/ADR-0006/state ownership (Sec
15.6) all unaffected, same reasoning as R0013.

ADR-0007 already settles "no shared/branching handlers" for
`handle_sub_b_dn_dn`/`handle_sub_w_dn_dn`/`handle_sub_l_dn_dn`'s
independence - not a new decision this Release makes.

## A planned correction, same category R0013 established

`tests/machine/test_cpu_sub.c`'s two misdecode-regression tests for
opcodes `0x9000`/`0x9040` had their premise ("not yet implemented")
invalidated by this Release's own new opcodes - the exact same
situation R0013 hit for `test_cpu_add.c`'s `0xD000`/`0xD040`. Both
tests are updated in place (same names, same purpose, new assertion),
following R0013's own precedent, which itself was modeled on
`test_cpu_swap.c`'s R0007 update. The new assertion here is
particularly clean: `SUB.B/W D0,D0` is always exactly zero regardless
of D0's value, a sharper and more mechanically obvious fact than
ADD.B/W's self-doubling case (R0013) or SUB.L's own same-register
case (R0011) restated at narrower widths.

See `specs/sub_semantics_bw.md` for the full instruction-semantics
treatment, including both hand-verified boundary matrices (byte and
word) and the "no adjacency hazard" argument (SUBA has no byte form at
all; its word form lives at a different opmode).
