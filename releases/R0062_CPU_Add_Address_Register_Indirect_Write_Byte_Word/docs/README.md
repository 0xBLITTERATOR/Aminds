# R0062 — Release-Specific Documentation

R0062 introduces **no new ADR** — the 57th consecutive Release
reaching this determination (after R0006 through R0061), reasoned
fresh against Manifest §7.5's actual bar.

## Why this byte/word write wave still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read8`/`write8`/`read16`/`write16`, all
   already existing since R0028.

2. **The opcode dispatch table (ADR-0007).** Unaffected — two more
   rows, decoded the same linear-scan way every prior row has been.

## Re-confirmed, not assumed: read-modify-write holds at narrower
widths too

R0060's own read-modify-write finding was established at `.L` size.
This Release checked — via Musashi's own C decode logic, not assumed
— that the byte and word forms also use direct narrow read/write
pairs at the effective address, not a wider operation masked down.

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own plain Address Register Indirect matrix
is fully complete — all three sizes, both directions — the FIRST ADD
addressing-mode mechanism to reach that state, mirroring MOVE's own
plain-indirect completion at R0028.

See `specs/add_dn_ai_semantics_bw.md` for the full instruction-
semantics treatment.
