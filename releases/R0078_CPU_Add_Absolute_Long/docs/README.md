# R0078 — Release-Specific Documentation

R0078 introduces **no new ADR** — the 77th consecutive Release
reaching this determination (after R0006 through R0077), reasoned
fresh against Manifest §7.5's actual bar.

## Why the second mode-111 sub-form still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read32` twice in sequence, an already-
   existing primitive (since R0008) composed the same way MOVE's own
   R0049 already established. A handler calling the same Memory
   primitive twice for two different purposes (address, then value) is
   not a new interaction shape.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.

## The "how many fallible reads" question, resolved by direct
inspection rather than assumption

Gate 0 initially speculated (recorded in `CPU_MILESTONE_STATE.md` at
R0077's own freeze) that Absolute Long's read direction would need
THREE fallible Memory operations — reasoning by analogy with
Displacement-write/Indexed-write's own three-operation shape. Direct
inspection of MOVE's own `handle_move_l_al_dn` (R0049) corrected this
before any R0078 code was written: a SINGLE `am_memory_read32` call at
`pc+2` reads all four address bytes at once, because
`am_memory_read32` already reads big-endian (most-significant-byte-
first), which is exactly the real MC68000's own convention for two
consecutive 16-bit extension words forming one 32-bit value. No
separate word-order assembly step exists or is needed. This means the
read direction has only TWO fallible operations (address word, then
effective address) — the same count as Displacement's/Indexed's/
Absolute Short's own READ directions, not their WRITE directions'
three-operation shape. The speculation was corrected in this Release's
own Gate 0 before implementation began, the same discipline the
project applied at R0066's own predecrement correction.

## MILESTONE THIS RELEASE ESTABLISHES

R0078 opens ADD's own SEVENTH addressing-mode mechanism, Absolute
Long, at `.L` size, read direction only — the SECOND ADD mechanism
living in MC68000 addressing mode 111 (after Absolute Short,
R0075-R0077), mirroring MOVE's own R0049 establishment pattern.

See `specs/add_al_dn_semantics.md` for the full instruction-semantics
treatment.
