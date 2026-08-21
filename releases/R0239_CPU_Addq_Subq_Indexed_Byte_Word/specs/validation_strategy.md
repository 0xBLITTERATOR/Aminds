# Technical Specification — Validation Strategy
Release: R0239_CPU_Addq_Subq_Indexed_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`test_cpu_addq.c` extended with 31 new checks (368 total),
`test_cpu_subq.c` extended with 31 new checks (365 total) - same
dependency-free `[PASS]`/`[FAIL]` style as every prior suite. Per
mnemonic:

- returns OK, `pc` advances by exactly 4 at both byte and word width;
- basic result written back to the effective address, narrow-width
  stale bits preserved outside the touched byte/word;
- **the address-register-as-index proof at byte width**: A3 correctly
  serves as the index;
- BOTH the base register AND the index register are completely
  unchanged after execution at byte width - no auto-modify at all;
- N/Z boundary tests at each width;
- V and C never both set, re-confirmed at byte width for this
  mechanism;
- X mirrors C at word width;
- system byte unaffected;
- A7's own usp/ssp aliasing, exercised in BOTH roles (base register,
  index register) and BOTH privilege modes;
- extension-word read failure leaves `cpu` completely unchanged at
  byte width;
- a dedicated non-collision regression confirming the `.L`-size
  Indexed shape (R0238's own real opcode) still decodes through its
  own 32-bit-wide handler;
- determinism / repeated-execution reproducibility at word width,
  confirming both `cpu` state and resulting memory content.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Address-collision risk addressed PROACTIVELY, continuing R0235's/R0236's/R0237's/R0238's own discipline

Every test address in this Release was chosen from a pre-planned,
strictly separated opcode+extension-word range (`0x270`-`0x350`) and
data range (`0x360`+) before any test was written. Zero
test-authoring bugs resulted.

## Proactive cross-file check: zero collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own four new opcode values BEFORE writing any code,
continuing R0229-R0238's own established discipline.

## Regression validation

Every pre-R0239 test file requires **zero source edits** EXCEPT
`test_cpu_addq.c` and `test_cpu_subq.c` (each extended with a new test
section, no existing tests modified) - verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0239 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`, and `CMakeLists.txt`.
