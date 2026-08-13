# R0071 — Release-Specific Documentation

R0071 introduces **no new ADR** — the 68th and 69th consecutive
Releases (one count per direction) reaching this determination (after
R0006 through R0070), reasoned fresh against Manifest §7.5's actual
bar.

## Why re-confirming "no exception applies" at a narrower width still
doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read8`/`read16`/`write8`/`write16`, all
   already existing since R0027/R0028.

2. **The opcode dispatch table (ADR-0007).** Unaffected — four more
   rows, decoded the same linear-scan way every prior row has been.

No new helper is introduced or reused with new semantics — the byte/
word handlers simply narrow the width of the already-proven `.L`
Displacement shape, with no auto-modify arithmetic to reconsider.

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own Displacement mechanism is fully complete
at all three sizes, both directions — the FOURTH ADD addressing-mode
mechanism to reach that state (after plain Address Register Indirect,
Postincrement, and Predecrement).

See `specs/add_di_dn_semantics_bw.md` for the full instruction-
semantics treatment.
