# R0064 — Release-Specific Documentation

R0064 introduces **no new ADR** — the 59th consecutive Release
reaching this determination (after R0006 through R0063), reasoned
fresh against Manifest §7.5's actual bar.

## Why combining two already-proven mechanisms still doesn't need a
new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read32`/`am_memory_write32`, both already
   existing since R0004.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.

R0060 already proved the read-modify-write handler shape; R0063
already proved the postincrement-on-success ordering. This Release
composes them at the data-flow level — the read-modify-write's own
final write success gates the postincrement, exactly as the project's
own established convention requires — a combination of two
independently-proven pieces, not a new subsystem relationship.

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own Postincrement matrix is fully complete
at `.L` size, both directions — the SECOND ADD addressing-mode
mechanism to reach that state.

See `specs/add_dn_pi_semantics.md` for the full instruction-semantics
treatment.
