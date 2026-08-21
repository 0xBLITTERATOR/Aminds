# Technical Specification — Validation Strategy
Release: R0275_CPU_Shift_Rotate_Asl_Asr_Address

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_asl.c` and `test_cpu_asr.c` — each extended in place, 14 new tests

Following the CLR/NOT/CMPI-established convention of a full battery
on the richest form (AI) with lighter representative coverage
elsewhere, adapted for the family's own first fallible-Memory shape:

- **AI (full battery)**: basic correctness (with an explicit
  write-back confirmation via a post-execution memory read), the
  mnemonic's own V/C boundary cases reused verbatim on a memory
  destination (ASL: V-and-C-both-set, V-clear-when-sign-stable; ASR:
  sign-extension, V-always-clear), a single fallible destination read
  tested (confirming cpu state completely unchanged on failure), full
  isolation via poisoning, system byte unaffected, does-not-misdecode-
  the-adjacent-direction-bit, determinism. 8 tests.
- **PI/PD/DI/IX/AW/AL**: one basic-correctness test each, each
  confirming the correct effective address, the correct address-
  register side effect where applicable (postincrement/predecrement
  applied AFTER the write succeeds), and the written-back result via
  a post-execution memory read. 6 tests.

14 tests per file, 28 total.

### No pre-existing tests required updating

`grep`'d the entire test tree for all fourteen new MATCH values
before writing any test code: zero collisions with any existing
literal opcode construction.

## Address planning

New ASL.W/ASR.W memory-form tests reuse the identical `0x100`-`0x1D0`
opcode-PC range, with destination memory at `0x300`-`0x314` and
`0x2FE` for the predecrement form — the same range convention every
prior memory-form test file has established, adjusted for word-size
addressing (predecrement is `-2`, not `-4`, since the memory form is
word-only).

## Regression validation

Every pre-R0275 test file OTHER than `test_cpu_asl.c` and
`test_cpu_asr.c` requires **zero source edits** — verified via
`git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0275 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_asl` and `test_cpu_asr` are each extended in place, not
forked — only the `verify` target's own descriptive `COMMENT`/echo
strings were updated to mention the new memory-form coverage.
