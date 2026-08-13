# R0068 — Release-Specific Documentation

R0068 introduces **no new ADR** — the 64th and 65th consecutive
Releases (one count per direction) reaching this determination (after
R0006 through R0067), reasoned fresh against Manifest §7.5's actual
bar.

## Why re-confirming an existing exception at a narrower width still
doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read8`/`read16`/`write8`/`write16`, all
   already existing since R0027/R0028.

2. **The opcode dispatch table (ADR-0007).** Unaffected — four more
   rows, decoded the same linear-scan way every prior row has been.

`predecrement_byte_amount` (R0035, file-local to `am_cpu.c`) is reused
completely unchanged at a new (ADD's own) call site — for both a
pure-read handler and, for the first time, a predecrement
read-modify-write handler. This is a data-flow-level reuse of an
already-proven helper, not a new subsystem relationship.

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own Predecrement mechanism is fully complete
at all three sizes, both directions — the THIRD ADD addressing-mode
mechanism to reach that state (after plain Address Register Indirect
and Postincrement).

See `specs/add_pd_dn_semantics_bw.md` for the full instruction-
semantics treatment.
