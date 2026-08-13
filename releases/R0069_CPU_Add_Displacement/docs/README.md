# R0069 — Release-Specific Documentation

R0069 introduces **no new ADR** — the 66th consecutive Release
reaching this determination (after R0006 through R0068), reasoned
fresh against Manifest §7.5's actual bar.

## Why a genuinely new mechanism (with an extension word, for the
first time in ADD's own history) still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16` then `am_memory_read32`, both
   already existing since R0004/R0008. A handler calling two Memory
   primitives in sequence is not a new interaction shape; MOVE's own
   R0037 already established this exact composition.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.

`read_address_register` (R0025) is reused completely unchanged; the
extension-word-plus-effective-address computation is reused unchanged
from MOVE's own R0037 formula — a data-flow-level reuse of
already-proven pieces, not a new subsystem relationship.

## MILESTONE THIS RELEASE ESTABLISHES

R0069 opens ADD's own FOURTH addressing-mode mechanism, Displacement,
at `.L` size, read direction only — mirroring MOVE's own R0037
establishment pattern, and the first ADD mechanism to need an
extension word.

See `specs/add_di_dn_semantics.md` for the full instruction-semantics
treatment.
