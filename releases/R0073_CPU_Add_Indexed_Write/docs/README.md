# R0073 — Release-Specific Documentation

R0073 introduces **no new ADR** — the 71st consecutive Release
reaching this determination (after R0006 through R0072), reasoned
fresh against Manifest §7.5's actual bar.

## Why combining two already-proven mechanisms still doesn't need a
new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16`/`read32`/`write32`, all already
   existing since R0004/R0008.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.

R0060 already proved the read-modify-write handler shape; R0072
already proved the brief-extension-word-first ordering. This Release
composes them at the data-flow level — a combination of two
independently-proven pieces, not a new subsystem relationship.

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own Indexed mechanism is fully complete at
`.L` size, both directions — the FIFTH ADD addressing-mode mechanism
to reach that state.

See `specs/add_dn_ix_semantics.md` for the full instruction-semantics
treatment.
