# Technical Specification — Validation Strategy
Release: R0261_CPU_Movea

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### New file: `tests/machine/test_cpu_movea.c`

Same dependency-free `[PASS]`/`[FAIL]` style as every prior suite. Per
size (`.W`, `.L`):

- **One basic-correctness test per source addressing form** (12 per
  size, 24 total): Dn, An, (An), (An)+, -(An), d16(An), d8(An,Xn),
  abs.W, abs.L, d16(PC), d8(PC,Xn), #imm - each confirming `AM_OK`,
  correct `pc` advancement, and the correct value landing in the
  destination An (sign-extended at `.W`). The postincrement/
  predecrement tests additionally confirm the source An's own amount
  of adjustment (2 for `.W`, 4 for `.L`).
- **sets_no_flags**: a ZERO operand (which WOULD set Z under ordinary
  MOVE's own rule) confirmed to leave every CCR bit untouched.
- **targets_correct_register_only**: full-register-file isolation
  check.
- **a7_source_and_destination_aliasing**: A7 as SOURCE in supervisor
  mode reads `ssp`; A7 as DESTINATION in user mode writes `usp` -
  both directions, both privilege modes, in one test.
- **does_not_misdecode_&lt;sibling-size&gt;_shape_or_ordinary_move**: confirms
  the sibling size still decodes through its own handler, and that an
  ordinary MOVE.W Dn,Dn-shaped opcode (destination mode `000`) still
  sets Z (MOVE's own real effect), not MOVEA's.
- **is_deterministic_across_instances**: the standard two-independent-
  instance byte-for-byte comparison.
- **`.W`-only**: `replaces_entire_register_not_just_low_word` - poisons
  the destination An's own upper bits before the move and confirms
  they are NOT preserved, unlike ordinary MOVE.W into Dn.

94 checks across 33 tests total (18 for `.W`, including its own extra
sign-extension/upper-bits test; 17 for `.L`).

### 21 pre-existing tests in `tests/machine/test_cpu_move.c` updated in place

Each of the 21 tests constructing a literal `OPCODE_MOVEA_L_D0_A0`
(`0x2040`) or `OPCODE_MOVEA_W_D0_A0` (`0x3040`) opcode - previously
asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED` - is updated to assert
`AM_OK` and `cpu.pc == before.pc + 2u` (confirming genuine execution,
not rejection). Since every one of these tests calls `am_cpu_init`
immediately before constructing its own `before` snapshot (leaving
`D0` at its own zero-initialized value in every case), a `pc`-
advancement check is the correct, informative distinguishing
assertion - a value-based check (`A0 == 0`) would NOT distinguish
"the instruction executed and moved zero" from "the instruction was
rejected and A0 stayed at its own pre-existing zero," so `pc`
advancement is used instead as the positive proof of execution.

A separate group of 9 similarly-named tests using the DIFFERENT
constants `OPCODE_MOVE_B_RESERVED_D0_A0` (MOVEA.B's own continued
non-existence) and `OPCODE_MOVE_L_AN_DIRECT_SHAPE` (ordinary MOVE's
own still-unimplemented source-An form) were individually confirmed,
by direct reading, to require NO change - both remain correctly
absent after this Release.

## Address planning

`test_cpu_movea.c`'s own `.W` and `.L` sections each reuse the SAME
address range (`0x100-0x250`) within their own size section,
mirroring MOVE's own established per-size sectioning convention.

## Regression validation

Every pre-R0261 test file OTHER than `test_cpu_move.c` requires
**zero source edits** — verified via `git diff --stat`.
`test_cpu_move.c`'s own diff is scoped EXACTLY to the 21 identified
tests, confirmed by direct review of the diff before committing.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0261 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: one new build target

`test_cpu_movea` is a genuinely new executable (new mnemonic, new
file) — `add_executable`/`target_link_libraries`/`add_test` entries
added, plus the `verify` target's own `COMMAND`/`COMMENT`/`DEPENDS`
wiring updated to include it. The verify-target echo string initially
used literal `<ea>` and hit the project's own already-documented CMake
shell-metacharacter issue (angle brackets triggering shell
redirection) at build time - re-encountered reactively despite being a
previously-learned lesson, then immediately fixed by rewording to
`"all source ea forms"` (no angle brackets), matching the established
resolution pattern from prior Releases (e.g. R0241, R0253).
