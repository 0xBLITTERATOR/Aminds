# R0350 — Release-Specific Documentation

R0350 is four rows, and the only thing worth recording is why they
still needed checking.

## Numbers that mean something different

Every table this campaign has attached counts **word** bus cycles.
MOVEP does not. It transfers alternating bytes to or from consecutive
odd/even addresses — two at Word size, four at Long — and Table 8-13's
`r`/`w` are byte counts.

That is the kind of difference that costs nothing when you notice it
and is invisible when you do not. The printed figures would have been
transcribed correctly either way; what checking establishes is that
they are correct **for the reason the model actually behaves that
way**, rather than by coincidence. MOVEP.L M→R documents six reads: one
opcode, one displacement word, and four bytes. Read as word counts that
would be wrong; read as the mixture it is, it matches the handler
exactly.

All four cells match. Nothing to disclose, nothing to quarantine, no
convention. The batch is small because the table is small, not because
the checking was skipped.

## What comes next is the last one

Table 8-4's starred residue — MULU, MULS, DIVU, DIVS — is the
campaign's final data batch, and it carries two things worth planning
for. It is a Class M batch, so it publishes `MAXIMUM` rather than
`EXACT`. And it retires the `MULU.W (An)` placeholder with **no
successor available**: once it lands, no gated-0 row remains anywhere
to stand in for "not yet attached". The four call sites cannot be
swapped, only rewritten — the same treatment R0345 gave BRA when its
own expiry arrived, and for the same reason: the test's subject has
changed state rather than the test needing a different subject.
