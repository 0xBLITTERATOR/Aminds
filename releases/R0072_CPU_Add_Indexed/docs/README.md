# R0072 — Release-Specific Documentation

R0072 introduces **no new ADR** — the 70th consecutive Release
reaching this determination (after R0006 through R0071), reasoned
fresh against Manifest §7.5's actual bar.

## Why a genuinely new addressing mode (with a structurally different
extension-word format) still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16`/`read32`, both already existing
   since R0004/R0008.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.

`read_address_register` (R0025) and MOVE's own R0041 brief-extension-
word decode are reused completely unchanged — a data-flow-level reuse
of already-proven pieces, not a new subsystem relationship, even
though the extension-word's own internal format differs structurally
from Displacement's simple 16-bit field.

## MILESTONE THIS RELEASE ESTABLISHES

R0072 opens ADD's own FIFTH addressing-mode mechanism, Indexed, at
`.L` size, read direction only — mirroring MOVE's own R0041
establishment pattern.

See `specs/add_ix_dn_semantics.md` for the full instruction-semantics
treatment.
