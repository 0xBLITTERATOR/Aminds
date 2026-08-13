# R0063 — Release-Specific Documentation

R0063 introduces **no new ADR** — the 58th consecutive Release
reaching this determination (after R0006 through R0062), reasoned
fresh against Manifest §7.5's actual bar.

## Why this Release still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read32`, already existing since R0004.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.

## The key confirmation this Release provides

`write_address_register` (R0029) was reused unchanged at a genuinely
new (ADD's own) call site, alongside `read_address_register` (already
confirmed mnemonic-agnostic at R0059). Both of MOVE's own auto-modify
helpers are now confirmed reusable across a mnemonic boundary, not
just within MOVE's own ten mechanisms — the same "helpers built once,
reused unchanged at new roles" pattern this project's own Precedent
Library has tracked since early MOVE Releases, now extended past
MOVE's own file for the first time.

See `specs/add_pi_dn_semantics.md` for the full instruction-semantics
treatment.
