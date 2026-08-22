# R0321 — Release-Specific Documentation

R0321 introduces **no new ADR** - reuses ADR-0011 unchanged. The
decision to defer MOVEM's own helpers is a scoping choice within
ADR-0011's own already-disclosed rollout campaign, not a new
architectural decision requiring its own ADR.

## Recognizing a genuinely different shape, not forcing it into the
## established one

Every prior Release in this campaign could reuse the exact same
in-handler idiom: read/write at a computed address, check `trapped`,
return `AM_OK` immediately if set. MOVEM's own helpers break this
because the trap-signaling point (inside the helper's own loop) is
structurally separated from the pc-advancing point (inside the
CALLING handler, after the helper returns). Forcing the established
`return AM_OK` idiom into the helper itself would silently corrupt
`cpu->pc` for a case that would only surface as a subtle test failure
- or worse, might not surface at all if a test happened not to place
the register-list word at a location where the corruption changed
observable behavior. Recognizing this BEFORE running the script
against these six functions (rather than debugging a wrong result
after the fact) is a direct instance of this project's own "verify
before writing" discipline, applied to a design question rather than
a single fact.

## The campaign's own remaining scope, precisely

After this Release, exactly 7 call sites (MOVEM's own 6 helpers, one
of which - `movem_w_er_transfer` - has 2 call sites for its own
16-register loop... no, more precisely: 6 functions, 7 total
`am_memory_read16/read32/write16/write32` call sites among them, per
the R0312 Gate 0 inventory's own count) remain within the disclosed
871-site scope. The 21 further ambiguous SP-relative sites (PEA/JSR/
BSR/RTS/RTR/RTE/LINK) remain a SEPARATE, still-open scope decision -
not part of the 871 count, and not addressed by this Release.

## Gate Model Policy

Sonnet throughout, per Concurrent Release Protocol rule 11 - a
scoping/deferral decision within an established mechanism is not
"genuinely new architecture" under rule 13.

See `specs/data_access_alignment_semantics.md` for the full MOVEM
deferral argument.
