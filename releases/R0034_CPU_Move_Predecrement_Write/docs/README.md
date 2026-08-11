# R0034 — Release-Specific Documentation

R0034 introduces **no new ADR** — the 29th consecutive Release
reaching this determination (after R0006 through R0033). This Release
completes the `.L`-size read/write pair for Predecrement addressing
while introducing no new mechanism at all - the third occurrence of
this clean "no new ADR, no new mechanism" shape (after R0028 and
R0030/R0032), now confirmed for all three addressing-mode mechanisms
this project has built so far.

## Why closing the predecrement `.L` pair still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected - this Release
   adds no new Memory primitive, reusing `am_memory_write32` (R0003)
   exactly as it exists.
2. **The opcode dispatch table (ADR-0007).** One more row, decoded the
   same way every prior row has been.

Neither boundary moves.

## A third data point for the "first vs. mirror" pattern, now
confirmed across every mechanism built so far

R0030's own documentation named a pattern (the first instruction in a
new addressing mode introduces new machinery; the instruction
completing that mechanism's own minimal read/write pair typically does
not) and R0032 confirmed it a second time, one level deeper (reusing
an EXCEPTION-HANDLING helper across roles, not just the address-
register helpers). R0034 confirms the pattern a third time, for the
THIRD distinct addressing-mode mechanism (predecrement, after plain
indirect and postincrement) - strong enough evidence now to treat as
an expected default rather than a coincidence: expect any future
addressing mode's own "close the .L read/write pair" Release to need
no new ADR and no new mechanism, and treat a Release that DOES need
one as the surprising case worth extra scrutiny.

## The `.L` matrix for every addressing mode built so far is complete

|                | Plain Indirect | Postincrement | Predecrement |
|----------------|-----------------|-----------------|----------------|
| Read (`.L`)    | R0025           | R0029           | R0033          |
| Write (`.L`)   | R0026           | R0030           | R0034          |

Byte/word remains complete for plain indirect and postincrement, and
still fully open for predecrement - the natural next scope, per this
Release's own Section 15.

See `specs/move_dn_pd_semantics.md` for the full instruction-semantics
treatment, including the encoding derivation, the correctly-named
Musashi ground truth, and the "no new mechanism" confirmation.
