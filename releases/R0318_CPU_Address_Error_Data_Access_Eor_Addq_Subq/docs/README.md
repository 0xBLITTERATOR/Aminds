# R0318 — Release-Specific Documentation

R0318 introduces **no new ADR** - reuses ADR-0011 unchanged.

## Batching two mnemonic families for their shared shape, not their names

EOR and ADDQ/SUBQ have little in common by name or arithmetic, but
this Release batches them together because they share the identifying
property that actually matters for the wrapper conversion: a single
read-modify-write Memory access, with an operand derived by a
mechanism (role reversal / opcode-embedded literal) that has zero
bearing on the wrapper itself. Batching by "what's mechanically
identical for THIS conversion," rather than by mnemonic family
per se, is the same underlying judgment call R0312's own ADD+SUB
pairing and R0313's own AND+OR pairing already made - restated here
for a pairing that is arithmetically LESS related than either of
those, to make explicit that the batching criterion is Memory-access
shape, not mnemonic similarity.

## Gate Model Policy

Sonnet throughout, per Concurrent Release Protocol rule 11.

See `specs/data_access_alignment_semantics.md` for the full
reversed-role and opcode-embedded-count mechanics.
