# R0317 — Release-Specific Documentation

R0317 introduces **no new ADR** - reuses ADR-0011 unchanged.

## A simpler structural case, correctly recognized as such

Every prior slice in this campaign had at least one read-modify-write
handler, so every prior test file included a "trap fires before any
write" assertion. This family has no write direction at all - CMP's
own comparison and MOVEA's/ADDA's/SUBA's/CMPA's own address-register
operations never touch Memory beyond the single source read. This
Release's own test file reflects that honestly: no "before any write"
assertions appear, because there is no write for the trap to precede.
Documenting the absence explicitly (rather than writing a vacuous or
misleading test) matches this project's own discipline of stating
what genuinely differs about each slice rather than mechanically
reusing the previous Release's own test shape.

## Gate Model Policy

Sonnet throughout, per Concurrent Release Protocol rule 11.

See `specs/data_access_alignment_semantics.md` for the single-read
shape this family contributes.
