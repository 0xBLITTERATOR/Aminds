# R0313 — Release-Specific Documentation

R0313 introduces **no new ADR** - reuses ADR-0011 unchanged.

## A repeated pattern needs less explanation each time, not more

R0311 established the mechanism. R0312 proved it generalizes beyond
the simplest addressing mode (plain AI) to forms involving an
extension-word read. R0313 applies the exact same proven transform to
a new mnemonic pair with no new addressing-mode variety and no new
CCR-interaction question (the wrapper never touches CCR logic at
all). Per this project's own established documentation discipline
(state explicitly when a family-closing or repeated-pattern Release
needs no new argument, rather than silently omitting the discussion),
this Release's own documentation is deliberately shorter than R0312's
own - there is no new question to answer, only a mechanical repeat to
record.

## Gate Model Policy

Sonnet throughout, per Concurrent Release Protocol rule 11 - reuses
an established pattern, introduces no new architecture or CPU state.

See `specs/data_access_alignment_semantics.md` for the wrapper
mechanism (unchanged from R0311/R0312) and the pre-existing
`handle_and_w_pcdi_dn` gap noted but not filled by this Release.
