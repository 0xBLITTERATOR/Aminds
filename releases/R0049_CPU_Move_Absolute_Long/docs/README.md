# R0049 — Release-Specific Documentation

R0049 introduces **no new ADR** — the 44th consecutive Release
reaching this determination (after R0006 through R0048), reasoned
fresh against Manifest §7.5's actual bar.

## Why this Release needs no new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read32`, already existing since R0004.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.
   The handler's own two-sequential-fallible-operation shape
   (address-word read, then effective-address read) is instruction-
   level data flow, not a new dispatch mechanism — the same argument
   R0037's and R0041's own multi-step handlers already established.

## What IS genuinely new, named explicitly rather than glossed over

Two facts, both discovered and verified during Gate 0 rather than
assumed:

1. **A single `am_memory_read32` call correctly forms the 32-bit
   address**, because that primitive's own existing byte order
   (most-significant-byte-first) happens to exactly match the real
   MC68000's own big-endian instruction-stream convention for a value
   spanning two extension words. This was confirmed by reading
   `am_memory.c`'s own implementation directly, not assumed. As a
   direct consequence, this Release's own handler has only TWO
   fallible operations, not three — correcting an initial speculation
   recorded in `CPU_MILESTONE_STATE.md` before this Release's own Gate
   0 began.

2. **`pc += 6`** — the first addressing-mode instruction in this
   project to use this advancement amount (every prior instruction
   used only 2 or 4).

Neither fact required new architecture: both are instruction-level
consequences of Absolute Long's own real encoding, expressed entirely
within one handler's own body using already-existing primitives.

## "First" pattern, at its simplest new-mechanism instance yet

R0025/R0029/R0033/R0037/R0041/R0045 (each mechanism's own FIRST
instruction) each introduced new machinery of varying complexity.
R0049, as Absolute Long's own first instruction, introduces the
LEAST new machinery of any "first" Release except R0045's own Absolute
Short — reusing Absolute Short's own zero-register-operand shape
directly, only widening the extension-word span and dropping the
sign-extension step.

See `specs/move_al_dn_semantics.md` for the full instruction-semantics
treatment.
