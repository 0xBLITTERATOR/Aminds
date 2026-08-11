# R0032 — Release-Specific Documentation

R0032 introduces **no new ADR** — the 27th consecutive Release
reaching this determination (after R0006 through R0031). This Release
completes a significant milestone sub-goal (the full read/write ×
byte/word/long matrix for Postincrement addressing) while introducing
no new mechanism at all - the same clean "no new ADR" shape R0028 and
R0030 each already demonstrated for their own matrix-completing
combinations.

## Why closing the postincrement matrix still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected - this Release
   adds no new Memory primitive at all, reusing `am_memory_write8`
   (R0027) and `am_memory_write16` (R0004) exactly as they exist.
2. **The opcode dispatch table (ADR-0007).** Two more rows, decoded
   the same way every prior row has been.

Neither boundary moves, and the A7 byte-size exception's own reuse
(not re-derivation) at a new call site is instruction semantics, not
an architectural decision.

## A second data point for the "first vs. mirror" pattern

R0030's own documentation named a pattern: the first instruction in a
new addressing mode introduces new correctness-critical machinery
(R0025's `read_address_register`, R0029's `write_address_register`,
R0031's `postincrement_byte_amount`), and the instruction completing
that mechanism's own matrix typically does not, because the earlier
machinery already generalizes. R0032 is a THIRD confirmation of this
pattern (after R0028 and R0030) - and additionally demonstrates the
pattern one level deeper: not only does R0032 need no new mechanism,
it also reuses R0031's own EXCEPTION-HANDLING helper
(`postincrement_byte_amount`) at a role (destination register) the
helper was never originally written for, and it works without
modification. This is offered as further confidence that this
project's own "build the helper generally, from the concrete need
that first requires it" discipline (Manifest Sec 4.6) produces code
that holds up under reuse, not just code that happens to work for its
own first caller.

## The postincrement matrix is now fully complete

|          | Read (`(An)+,Dn`) | Write (`Dn,(An)+`) |
|----------|--------------------|----------------------|
| `.L`     | R0029              | R0030                |
| `.B`/`.W`| R0031              | R0032 (this Release)  |

Combined with plain indirect's own already-complete matrix
(R0025-R0028), both addressing-mode mechanisms this project has built
so far are now saturated across every size and direction MOVE
supports. See `specs/move_dn_pi_semantics_bw.md` for the full
instruction-semantics treatment.
