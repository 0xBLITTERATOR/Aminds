# R0058 — Release-Specific Documentation

R0058 introduces **no new ADR** — the 53rd consecutive Release
reaching this determination (after R0006 through R0057), reasoned
fresh against Manifest §7.5's actual bar despite introducing a
genuinely new mechanism-specific fact (unlike the last several byte/
word waves, which introduced nothing new).

## Why the byte-read-width fact still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16`, already existing since R0004.
   Reading a 16-bit word and masking it to a narrower value is
   ordinary instruction semantics; ADR-0005's own contract never
   dictated which Memory primitive width a given handler must use for
   a given MOVE size.

2. **The opcode dispatch table (ADR-0007).** Unaffected — two more
   rows, decoded the same linear-scan way every prior row has been.

## Why this Release genuinely does introduce something new, unlike
its recent siblings

R0047, R0051, R0054, and R0056 (Absolute Short/Long's and both
PC-relative mechanisms' own byte/word waves) each explicitly
re-confirmed "no new mechanism" for their own byte-sized Release. This
Release's own Gate 0 research reached the OPPOSITE conclusion, and
states it plainly rather than defaulting to the recent pattern out of
habit: the byte immediate's own read-width convention (a full 16-bit
`am_memory_read16` masked to the low byte, not a direct
`am_memory_read8`) is a genuinely new mechanism-specific fact,
discovered as a Gate-0 byproduct during R0057's own research and
re-verified fresh here before implementation. It does not cross either
ADR boundary, but it is real new instruction-level behavior, not a
trivial narrowing of an already-proven pattern.

## MOVE's own addressing-mode surface is now 100% complete

With this Release, all ten MOVE addressing-mode mechanisms are
implemented at every size they support. The EXPLICIT SEQUENCING
DECISION's own precondition (in effect since R0044's own freeze) is
satisfied for the first time in the milestone's history. The next
Release should open Gate 0 for the first non-MOVE instruction family's
own `<ea>` support.

See `specs/move_imm_dn_semantics_bw.md` for the full instruction-
semantics treatment.
