# R0039 — Release-Specific Documentation

R0039 introduces **no new ADR** — the 34th consecutive Release
reaching this determination (after R0006 through R0038), reasoned
fresh against Manifest §7.5's actual bar.

## Why the byte/word second wave still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read8`/`read16`, both already existing.
2. **The opcode dispatch table (ADR-0007).** Two more rows, decoded
   the same way every prior row has been.

## The "first byte-sized Release in its own family" question, answered
by reasoning rather than pattern

Two prior precedents exist for what a mechanism's own FIRST byte-sized
Release can do: R0027 (plain indirect) introduced `am_memory_read8`
for the first time in the project; R0031 (postincrement) introduced
the real A7 byte-size stack-alignment exception. Both are real
instances of "first byte-sized Releases introduce new machinery." It
would be a mistake to either (a) blindly apply that pattern here and
assume R0039 must introduce something new, or (b) blindly apply
R0037/R0038's own recent "no new mechanism" streak and assume it
doesn't — either conclusion without checking the actual facts would be
pattern-matching, not reasoning.

Checked explicitly: does Displacement addressing need a new Memory
primitive at byte size? No — `am_memory_read8` already exists (R0027).
Does it have an A7 byte-size exception? No — confirmed in R0037/R0038
that An is only ever READ for Displacement addressing at any width,
never written back, so no stack-alignment concern exists at all. Both
of the specific NEEDS that drove R0027's and R0031's own new machinery
are simply absent for Displacement addressing. The correct conclusion,
reached by checking the facts rather than the shape of the precedent,
is that R0039 introduces nothing new — a three-way combination of
R0037's own extension-word mechanism, already-existing Memory
primitives, and R0009's own partial-width write idiom.

## "First vs. mirror," a variant confirmed

R0025/R0029/R0033/R0037 (each mechanism's OWN first instruction)
introduced new machinery. R0026/R0030/R0034/R0038 (each mechanism's
own write-direction mirror) did not. R0027/R0031 (byte-size second
waves for mechanisms with real hardware-specific narrow-width
behavior) DID introduce new machinery. R0039 (a byte-size second wave
for a mechanism with NO narrow-width-specific behavior) does NOT — the
determining factor is never "which numbered slot in the sequence,"
it's "does this specific mechanism have an unmet need at this specific
width," checked fresh every time.

See `specs/move_di_dn_semantics_bw.md` for the full instruction-
semantics treatment.
