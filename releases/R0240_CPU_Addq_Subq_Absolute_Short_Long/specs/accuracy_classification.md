# Technical Specification — Accuracy Classification
Release: R0240_CPU_Addq_Subq_Absolute_Short_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0239.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0240 reproduces ADDQ's/SUBQ's own
`#<data>,(xxx).W`/`#<data>,(xxx).L` correct documented *effect*, at
all three sizes, for both mnemonics.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Twelve new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely completed instruction-accuracy surface, and a new mask shape

**ADDQ's/SUBQ's own ENTIRE `<ea>` addressing-mode phase is now
COMPLETE** — all seven mechanisms, at all three sizes, for both
mnemonics.

**`MASK = 0xF1FF` re-confirmed, not assumed** — the first time in
ADDQ's/SUBQ's own history the destination register field is NOT
wildcarded, since Absolute Short/Long have no register operand at
all. Re-derived from direct inspection of EOR's own R0222 constant,
not assumed from the `0xF1F8` pattern used throughout every prior
mechanism.

**`pc += 6` for Absolute Long, a genuinely new value** — re-derived
from `handle_eor_l_dn_al`'s own R0223 source, not assumed to still be
`+= 4` merely because every mechanism since Displacement used that
value.

**A documented, permanent test-coverage limitation**: Absolute
Short's own sign-extension cannot be positively distinguished from
zero-extension by any in-bounds host test, given this project's own
1024-byte flat Memory model — recorded explicitly in
`specs/addq_subq_aw_al_semantics.md` rather than silently omitted or
falsely claimed as covered.

**First Release under the CPU Architecture Release Optimization
Protocol** — twelve handlers batched into one Release, justified by
zero new architecture and reuse of two already-proven CCR idioms.
Zero test-authoring bugs resulted from the larger scope.

## Sec 20.1 / 20.4 — unchanged

Reads and writes through `am_memory_read8`/`read16`/`read32`/`write8`/
`write16`/`write32`, ADR-0005's "CPU↔Memory only" scope unchanged.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

PC-relative and Immediate forms (permanently invalid as a
destination); odd-`pc` Address Error checking.
