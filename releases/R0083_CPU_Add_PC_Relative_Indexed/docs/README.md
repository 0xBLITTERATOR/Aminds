# R0083 — Release-Specific Documentation

R0083 introduces **no new ADR** — the 82nd consecutive Release
reaching this determination (after R0006 through R0082), reasoned
fresh against Manifest §7.5's actual bar.

## Why combining two already-proven mechanisms still doesn't need a
new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16` then `am_memory_read32`, both
   already-existing primitives composed the same way R0072 already
   established for Indexed's own extension-word-plus-effective-address
   shape.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.
   Combining R0072's own index-decode machinery with R0081's own
   program-counter-as-base machinery is a data-flow-level composition
   of two ALREADY-PROVEN mechanisms, not a new subsystem relationship
   or dispatch shape — the exact reasoning MOVE's own R0055 doc
   comment already established, reused here unchanged.

## Why the base value and index decode were reused, not re-derived

Both facts — `cpu->pc + 2` as the base, and the brief extension word's
own bit layout being independent of what the base is — are properties
of PC-relative Indexed addressing IN GENERAL, already independently
re-verified at MOVE's own R0055 against a second, separate Musashi
function (`m68ki_get_ea_pcix`, distinct from `m68ki_get_ea_pcdi`).
Re-deriving them again here would duplicate verification work already
done and already reused successfully at R0081/R0082 for PC-relative
Displacement's own equivalent facts.

## Why this mechanism has no write direction

Reused directly from MOVE's own R0055 finding (itself confirmed fresh
there via Musashi's own opcode table, checked for the absence of any
`pcix`-destination row, not merely assumed to transfer from R0053's
own `pcdi` finding). This is the SECOND ADD addressing-mode mechanism
to permanently break the "read Release later mirrored by write
Release" pattern, after PC-relative Displacement (R0081).

## MILESTONE THIS RELEASE ESTABLISHES

R0083 opens ADD's own NINTH addressing-mode mechanism, PC-Relative
Indexed, at `.L` size, read direction — the ONLY direction this
mechanism will ever have.

See `specs/add_pcix_dn_semantics.md` for the full instruction-
semantics treatment.
