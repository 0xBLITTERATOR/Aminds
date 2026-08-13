# R0079 — Release-Specific Documentation

R0079 introduces **no new ADR** — the 78th consecutive Release
reaching this determination (after R0006 through R0078), reasoned
fresh against Manifest §7.5's actual bar.

## Why the write-direction mirror still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read32` twice then `write32` once, all
   already-existing primitives (since R0004/R0008/R0009) composed the
   same three-operation way R0076 already established for Absolute
   Short's own write direction.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.

## The "how many fallible operations" question, resolved by direct
inspection rather than assumption

Gate 0 explicitly checked whether the write direction's own
fallible-operation count is three (matching R0076's own Absolute-
Short-write finding) rather than assuming it transfers automatically.
Direct inspection of MOVE's own `handle_move_l_dn_al` (R0050) showed
MOVE's own write direction has only TWO fallible operations (address
word, then a plain write) — MOVE never reads the destination's own old
value first, since it's a pure overwrite. ADD's own read-modify-write
semantic (established since R0060) is what adds the third operation
here — a fact specific to ADD's own instruction semantics, not
inherited from MOVE's own Absolute Long precedent. The count of three
was therefore confirmed by combining R0060's own already-established
read-modify-write shape with R0078's own address formula, not by
assuming R0076's own count transfers merely because both are
mode-111 write directions.

## The MASK-shape question, re-confirmed at a SECOND mode-111 sub-form

R0076 already established that ADD's own MASK shape stays unchanged
between read and write direction at Absolute Short, unlike MOVE's own
structurally different write-direction shape. R0079 re-confirms this
holds identically at Absolute Long too: `AM_CPU_OPCODE_ADD_L_DN_AL_MASK
= 0xF1FF`, unchanged from R0078's own read-direction mask — because
ADD's own single-`<ea>`-field opcode format (Dn always in bits 11-9,
`<ea>` always in bits 5-3/2-0, only opmode changing) is a property of
ADD's own encoding in general, not specific to any one sub-form.

## MILESTONE THIS RELEASE ESTABLISHES

R0079 closes ADD's own Absolute Long mechanism completely at `.L`
size, both directions — the SEVENTH ADD addressing-mode mechanism to
reach that state (after plain Address Register Indirect,
Postincrement, Predecrement, Displacement, Indexed, Absolute Short).

See `specs/add_dn_al_semantics.md` for the full instruction-semantics
treatment.
