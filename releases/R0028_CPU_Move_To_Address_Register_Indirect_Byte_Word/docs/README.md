# R0028 — Release-Specific Documentation

R0028 introduces **no new ADR** — the 23rd consecutive Release
reaching this determination (after R0006 through R0027), reasoned
fresh against Manifest §7.5's actual bar despite this Release
completing a significant milestone sub-goal (the full read/write ×
byte/word/long matrix for plain Address Register Indirect MOVE).

## Why completing the matrix still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** This Release adds no new
   Memory primitive at all - `am_memory_write8` (R0027) and
   `am_memory_write16` (R0004) are reused completely unchanged. There
   is no new fact about the CPU-Memory relationship to assess.
2. **The opcode dispatch table (ADR-0007).** Two more rows, decoded
   the same way every prior row has been.

Neither boundary moves, and unlike R0025/R0026/R0027 (each of which
introduced a genuinely new mechanism - `read_address_register`, MOVE's
own first Memory write, the first byte-granular Memory primitive,
respectively), this Release introduces **no new mechanism of its own
at all** - it is a pure combination of four already-proven pieces
(R0026's write-path discipline, R0009's source-side narrowing, and
R0025's `read_address_register`, all applied at R0027's own already-
established byte/word Memory primitives). This is the cleanest "no new
ADR" case in the address-register-indirect sub-sequence so far,
reasoned explicitly rather than assumed BECAUSE it completes a matrix
- a milestone moment worth double-checking the ADR question about, not
waved through by momentum.

## Completing a matrix is a testing/documentation milestone, not an
architectural one

The read/write × byte/word/long matrix table in the Release Document
(Section 1) is a planning and documentation device - it makes the
remaining scope of a future addressing mode's own work legible at a
glance (this project's own "documentation is as much the product as
the code" principle, Manifest Sec 7.4/8.2) - not evidence of a new
architectural capability. The underlying mechanism (one dispatch-table
row per exact opcode pattern, ADR-0007) was equally capable of
expressing any one of these six rows from the moment R0008 first
established the pattern; completing the matrix is a scope achievement,
not a capability unlock.

See `specs/move_dn_ai_semantics_bw.md` for the full instruction-
semantics treatment, including the encoding derivation, the correctly-
named Musashi ground truth for this direction (contrasted with R0027's
own citation-precision finding for the opposite direction), and the
explicit confirmation that no new mechanism is introduced.
