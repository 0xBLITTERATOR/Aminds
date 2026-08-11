# R0033 — Release-Specific Documentation

R0033 introduces **no new ADR** — the 28th consecutive Release
reaching this determination (after R0006 through R0032), reasoned
fresh against Manifest §7.5's actual bar despite being the CPU
Architecture milestone's first Predecrement addressing instruction, a
genuinely new mechanism.

## Why the first Predecrement instruction still doesn't need a new ADR

The two candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** This Release's own Memory
   read (`am_memory_read32`, called from `handle_move_l_pd_dn`) is the
   SAME pattern R0025's own `MOVE.L (An),Dn` already established: CPU
   calling Memory's own public accessor directly. That the ADDRESS
   used is computed via subtraction rather than read as-is is an
   instruction-semantics detail, not a new caller/callee relationship.
2. **The opcode dispatch table (ADR-0007).** One more row, decoded the
   same way every prior row has been.

Neither boundary moves. What IS new - and is documented with real
weight in `specs/move_pd_dn_semantics.md` precisely because it is new
- is the decrement-before-access ordering itself (the mirror image of
postincrement's own access-before-increment) and the explicit warning
against reusing R0031's own `postincrement_byte_amount` for a future
predecrement byte-size exception despite an identical magnitude. Both
are instruction-semantics and code-clarity concerns, not subsystem-
boundary decisions - the same distinction R0025's own `read_address_
register` and R0029's own `write_address_register` were each found not
to cross when THEY were themselves their own milestone's first
instance of a new mechanism.

## A precedent for the whole future addressing-mode line: don't reuse
a same-value helper across opposite mechanisms just because the
numbers match

This Release's own explicit refusal to reuse `postincrement_byte_
amount` for predecrement's own future exception (documented in
`specs/move_pd_dn_semantics.md`) is offered as a durable precedent for
this project's own remaining addressing-mode work: displacement,
indexed, and any future auto-modifying addressing mode may well
produce helpers whose own VALUES happen to coincide with an existing
helper's own values in some case - that coincidence is not, by itself,
grounds for reuse. Reuse is justified when the SEMANTIC role is the
same (as with `read_address_register`/`write_address_register`, which
this Release DOES reuse, because "resolve/commit an An register's own
value, A7-aware" is exactly the same role regardless of which
instruction calls it); it is NOT justified merely because two
unrelated computations happen to agree numerically for a shared
special case.

## Non-collision against two sibling rows: the first data point for a
pattern that will recur

This Release's own dual non-collision test (against R0025's own
plain-indirect AND R0029's own postincrement) is the first instance of
a pattern that will recur with increasing frequency as more addressing
modes accumulate for the same mnemonic: displacement, indexed, and
absolute addressing will each need to prove non-collision against
EVERY prior sibling mode by the time they're each introduced, not just
the most recently added one.

See `specs/move_pd_dn_semantics.md` for the full instruction-semantics
treatment, including the encoding derivation, the ground-truth
citation, and the decrement-before-access proof.
