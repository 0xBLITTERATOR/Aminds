# Technical Specification — Validation Strategy
Release: R0255_CPU_Bit_Manipulation_Immediate_Memory_Ai

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Four files EXTENDED IN PLACE (not forked), same dependency-free
`[PASS]`/`[FAIL]` style as every prior suite. Each mnemonic receives 9
new tests:

- returns OK / `pc += 4`
- correct bit operation at the memory byte (both Z directions for
  BTST; before/after byte value for BCHG/BCLR/BSET)
- bit number modulo 8
- N/V/C unaffected (plus memory-byte-unchanged for BTST)
- bit-number extension-word read failure (isolated via a VALID
  address register, proving the extension-word read itself is what
  fails)
- destination byte read/write failure (isolated via an INVALID
  address register with a VALID extension word, proving the
  destination access fails independently)
- register-field isolation
- a two-part non-collision regression (against the register-bit-
  number AI form, R0253; against the Dn-destination immediate form,
  R0244)
- determinism

17 checks for BTST (9 tests), 16 checks each for BCHG/BCLR/BSET (9
tests each) - 65 new checks total across 36 new tests.
NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Why this Release's own two-failure-point tests differ from R0253's own single-failure-point tests

R0253's own AI submode has exactly one fallible Memory operation (the
destination byte access) - a single failure test sufficed there. This
Release's own four handlers introduce a SECOND fallible operation (the
bit-number extension-word read), so a single failure test could not
distinguish which of the two reads is actually being exercised. Two
dedicated tests, each engineered to isolate ONE of the two failure
points while keeping the other input valid, are required to positively
demonstrate both failure paths exist independently (see
`accuracy_classification.md` for the full argument).

## Address planning

Opcode addresses continue each file's own existing sequential range
(`0x250-0x2D0`). Destination byte addresses reuse the `0x300` region
R0254's own tests already established. Extension-word failure tests
reuse the project's own established `0x3FE` opcode-placement
convention.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for this Release's own four new
opcode values BEFORE writing any code.

## Regression validation

Every pre-R0255 test file OTHER than the four Bit Manipulation files
requires **zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0255 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_btst`/`test_cpu_bchg`/`test_cpu_bclr`/`test_cpu_bset` are
extended in place, not forked — only the `verify` target's own
`COMMENT` acceptance-range wording was updated (R0254 → R0255); the
per-suite echo strings from R0254 already covered this Release's own
additions with no further wording change needed.
