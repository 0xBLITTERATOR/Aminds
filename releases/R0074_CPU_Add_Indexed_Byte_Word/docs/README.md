# R0074 — Release-Specific Documentation

R0074 introduces **no new ADR** — the 72nd and 73rd consecutive
Releases (one count per direction) reaching this determination (after
R0006 through R0073), reasoned fresh against Manifest §7.5's actual
bar.

## Why re-confirming "no exception applies" at a narrower width still
doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read8`/`read16`/`write8`/`write16`, all
   already existing since R0027/R0028.

2. **The opcode dispatch table (ADR-0007).** Unaffected — four more
   rows, decoded the same linear-scan way every prior row has been.

No new helper is introduced — the byte/word handlers narrow the width
of the already-proven `.L` Indexed shape (R0072/R0073), with no
auto-modify arithmetic to reconsider for either register role.

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own Indexed mechanism is fully complete at
all three sizes, both directions — the FIFTH ADD addressing-mode
mechanism to reach that state at every size, closing ADD's own
addressing-mode surface HALFWAY (five of ten total mechanisms) at
every size each supports.

See `specs/add_ix_dn_semantics_bw.md` for the full instruction-
semantics treatment.
