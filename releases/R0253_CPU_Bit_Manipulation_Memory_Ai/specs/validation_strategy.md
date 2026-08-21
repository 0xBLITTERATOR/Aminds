# Technical Specification — Validation Strategy
Release: R0253_CPU_Bit_Manipulation_Memory_Ai

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Four files EXTENDED IN PLACE (not forked), same dependency-free
`[PASS]`/`[FAIL]` style as every prior suite:

- `tests/machine/test_cpu_btst.c` — 18 new checks across 8 new tests:
  returns OK/`pc += 2`; Z set/cleared from the memory byte's own bit
  (both directions in one test); bit number modulo 8; N/V/C
  unaffected AND the memory byte itself never modified; the
  destination byte READ failure (BTST's own first fallible operation
  ever); register-field isolation; a two-sided non-collision
  regression against the Dn form; determinism.
- `tests/machine/test_cpu_bchg.c`/`test_cpu_bclr.c`/
  `test_cpu_bset.c` — 18 new checks across 9 new tests each: mirrors
  BTST's own battery, substituting the mnemonic's own write behavior
  (complement/clear/set) with a before/after memory-byte check per
  direction, and the destination-operation failure test confirming
  the read fails BEFORE any write is attempted.

72 new checks total across 35 new tests. NULL/uninitialized-argument
handling not duplicated - already fully covered by
`test_cpu_instruction_cycle.c`.

## Address planning

Opcode addresses continue each file's own existing sequential range
(`0x120-0x1B0`). Destination BYTE addresses use a fresh, deliberately
separate region (`0x00000200`) well clear of any opcode or extension-
word address, since each test constructs a fresh `am_memory_t`
instance - no cross-test interference is possible, but keeping the
destination region visually distinct from the opcode region aids
readability. The destination-read-failure tests use `0x00000400`
(one byte past `AM_MEMORY_INTERIM_SIZE`), matching the project's own
established out-of-bounds test convention.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for this Release's own four new
opcode values BEFORE writing any code.

## Regression validation

Every pre-R0253 test file OTHER than the four Bit Manipulation files
requires **zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0253 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets, one operational fix re-applied

`test_cpu_btst`/`test_cpu_bchg`/`test_cpu_bclr`/`test_cpu_bset` are
extended in place, not forked — only the `verify` target's own
descriptive echo strings were updated. The initial wording used literal
parentheses (`Dn,(An)`), which the shell interpreted as a syntax error
during `verify` - the same class of issue R0241's own `<ea>` lesson
already documented for this project. Fixed by rewording to avoid
parentheses entirely ("Address-Register-Indirect" instead of "(An)"),
re-verified by a clean `verify` run afterward.
