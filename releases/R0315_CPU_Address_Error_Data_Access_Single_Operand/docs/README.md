# R0315 — Release-Specific Documentation

R0315 introduces **no new ADR** - reuses ADR-0011 unchanged.

## A tooling bug caught before it compounded

This Release's own most significant event was not the 112 call sites
it converted, but the conversion script bug it found and fixed first.
Because the session's own scratchpad state was lost between turns,
the script had to be re-derived from scratch at this Release's own
Gate 0 - and during that re-derivation, CLR's own multi-line trailing
comment was noticed by inspection before the script was run against
anything. Rather than assume the re-derived script matched the
original's own behavior, it was proven correct on a scratch copy
FIRST (per this project's own standing discipline for any script or
mechanism touching many call sites at once), which is precisely what
surfaced the gap. Because CLR was going to be converted in THIS
Release regardless, the fix cost nothing extra in scope - but the
re-scan of R0311-R0314's own already-frozen work was not optional:
had the multi-line-comment shape appeared in an EARLIER family (ADD,
AND, or the immediate mnemonics), those Releases would have shipped
with a silent, unconverted call site, discoverable only by exactly
this kind of proactive re-scan. Finding zero such cases is a genuine
data point, not an assumption - the re-scan was run, not skipped.

## Why this matters for the rest of the campaign

Every remaining slice (shift/rotate, CMP/MOVEA/ADDA/SUBA/CMPA, MOVEM's
own helpers, etc.) will be converted with the SAME now-corrected
script. This Release's own fix is therefore not just a one-off patch
for CLR - it protects every future batch in the campaign from the
same class of silent miss.

## Gate Model Policy

Sonnet throughout, per Concurrent Release Protocol rule 11 - a script
bug fix within an established, non-architectural mechanism does not
constitute "genuinely new architecture or CPU state" under rule 13.

See `specs/data_access_alignment_semantics.md` for the full bug
description and the re-scan's own methodology.
