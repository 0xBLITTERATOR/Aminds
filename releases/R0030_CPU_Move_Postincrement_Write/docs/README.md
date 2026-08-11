# R0030 — Release-Specific Documentation

R0030 introduces **no new ADR** — the 25th consecutive Release
reaching this determination (after R0006 through R0029). This Release
is the cleanest "no new ADR" case since R0028: it introduces no new
mechanism of its own at all, purely combining two already-proven
pieces (R0026's own write-path discipline, R0029's own
`write_address_register`).

## Why the reverse direction of a new addressing mode still doesn't
need a new ADR

The two candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** This Release's own Memory
   write (`am_memory_write32`) is the SAME pattern R0026's own `MOVE.L
   Dn,(An)` already established. The address register's own post-
   write increment is a CPU-internal state update, not a Memory
   access - no new fact about the CPU-Memory relationship.
2. **The opcode dispatch table (ADR-0007).** One more row, decoded the
   same way every prior row has been.

Neither boundary moves, and unlike R0029 (which introduced
`write_address_register` as a genuinely new correctness-critical
helper), this Release introduces no new helper, no new Memory
primitive, and no new ordering discipline beyond re-applying two
already-independently-verified ones together.

## A pattern now established twice: completing a direction pair with
"no new mechanism"

R0028 completed the plain-indirect matrix's own final combination
(byte/word write) with no new mechanism. R0030 completes the
postincrement pair's own long-size matrix (read R0029, write R0030)
the same way. This is worth naming as a recognizable pattern in this
project's own addressing-mode work: the FIRST instruction in a new
mechanism (R0025 for plain indirect, R0029 for postincrement)
necessarily introduces new correctness-critical machinery; the
instruction that completes that mechanism's own minimal read/write
pair typically does not, because the machinery built for the first
half already generalizes to the second. Future addressing modes
(predecrement, displacement, indexed) can reasonably expect the same
shape: a "first" Release with new machinery, followed by a "mirror"
Release that mostly just proves the machinery composes correctly.

See `specs/move_dn_pi_semantics.md` for the full instruction-semantics
treatment, including the encoding derivation, the correctly-named
Musashi ground truth for this direction, and the explicit "no new
mechanism" confirmation.
