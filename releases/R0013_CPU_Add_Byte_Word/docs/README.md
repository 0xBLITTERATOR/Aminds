# R0013 — Release-Specific Documentation

R0013 introduces **no new ADR** — the 8th consecutive Release reaching
this determination (after R0006, R0007, R0008, R0009, R0010, R0011,
R0012), each reasoned fresh against Manifest §7.5's actual bar rather
than assumed from precedent.

The dispatch mechanism (ADR-0007) is untouched: two more rows,
mechanically the same "N+1th row" every Release since R0005 has added.
Combining three previously-separate idioms (two-sided partial-width
read/write, widen-for-flags-only N/Z, and real V/C/X computation - now
at the narrower width itself) in one handler body is a data-flow/
instruction-semantics detail (`specs/add_semantics_bw.md`), not an
architectural boundary change. No existing boundary moves: ADR-0005
(CPU↔Memory direct call) unaffected, ADR-0006 (execution stays
CPU-local) unaffected, state ownership (Sec 15.6) unaffected.

ADR-0007 itself already settles "no shared/branching handlers" for
`handle_add_b_dn_dn`/`handle_add_w_dn_dn`/`handle_add_l_dn_dn`'s
independence - not a new decision this Release makes, just applying
the existing rule (the same shape every size-form handler triple has
followed since MOVE.B/W/L).

## A planned correction, distinct from both R0007's and R0009's own
patterns

`tests/machine/test_cpu_add.c`'s two misdecode-regression tests for
opcodes `0xD000`/`0xD040` had their premise ("not yet implemented")
invalidated by this Release's own new opcodes. This is neither:

- R0009's pure **addition** (R0009 corrected nothing; it only added
  MOVE.B/W's own new test functions to `test_cpu_move.c`), nor
- R0007's **unplanned** correction (`test_cpu_swap.c`'s EXT-opcode
  assumption was discovered false only at Gate 4, an *unrelated*
  mnemonic's test).

It is a **planned correction to this Release's own mnemonic's own
prior test file**, known in advance at Gate 0 (R0010's test file
itself named these opcodes as its own future). The *mechanism* for
fixing it reuses R0007's precedent exactly - update the assertion to
prove the opcode's own real effect, keep the test's name and purpose -
but the timing and ownership are closer to R0009's. Naming this
precisely (rather than folding it into "extension" or treating it as
an unplanned deviation) keeps the repository's history honest about
what changed and why, per Manifest Sec 8.2.

See `specs/add_semantics_bw.md` for the full instruction-semantics
treatment, including both hand-verified boundary matrices (byte and
word) and the "no adjacency hazard" argument (ADDA has no byte form at
all; its word form lives at a different opmode).
