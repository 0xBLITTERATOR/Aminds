# Technical Specification — Validation Strategy
Release: R0260_CPU_Test_Operand

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

New file `tests/machine/test_cpu_tst.c`, same dependency-free
`[PASS]`/`[FAIL]` style as every prior suite. Each of the three sizes
receives a battery mirroring CLR's/NOT's own established structure,
adapted for TST's own read-only, non-write-back semantics:

- **returns_ok_and_advances_pc**: basic `AM_OK` + `pc += 2`.
- **does_not_modify_the_destination**: a distinctive register pattern
  (`0x12345678`) checked byte-for-byte identical after execution — the
  single most important property this Release establishes.
- **sets_n_and_z_from_the_tested_width_only**: confirms N/Z reflect
  only the size-appropriate slice.
- **sets_z_when_the_tested_slice_is_zero_even_if_untested_bits_are_
  not** (`.B`/`.W` only, since `.L` tests the entire register and has
  no "untested bits" case): a deliberately adversarial value where the
  tested slice is zero but the surrounding bits are not, positively
  ruling out a full-32-bit-test bug.
- **clears_v_and_c_unconditionally**: poisoned V/C beforehand,
  confirmed cleared after.
- **leaves_x_unaffected** (`.B` only, representative of all sizes
  since the mechanism is identical): poisoned X beforehand, confirmed
  unchanged after.
- **leaves_system_byte_unaffected**: the standard Trace/Supervisor/IPL
  preservation check.
- **targets_correct_register_only**: full-register-file poison-and-
  isolate check, confirming the tested register itself is unchanged
  AND no other register is touched.
- **does_not_misdecode_&lt;sibling-size&gt;_shapes**: confirms adjacent
  size-field values still decode to their own real effect. The `.B`
  battery additionally confirms the memory-destination form (mode
  field != 0) is correctly rejected with `AM_ERROR_OPCODE_NOT_
  IMPLEMENTED`, not misdecoded as the Dn-direct form, mirroring CLR's
  own R0006 equivalent test.
- **is_deterministic_across_instances**: the standard two-independent-
  instance byte-for-byte comparison.

63 checks across 28 tests total (10 for `.B`, 9 for `.W`, 9 for `.L`
— `.B`'s own extra count reflecting its own additional X-unaffected
and memory-destination-rejection tests, representative of all three
sizes and not repeated per size to avoid redundant coverage of an
identical mechanism).

## Address planning

Each size's own battery reuses the SAME address range (`0x10-0xD0`)
within its own size section, following CLR's/NOT's own established
convention of per-size sections with independent, non-overlapping
address usage within `test_cpu_tst.c`.

## Regression validation

Every pre-R0260 test file requires **zero source edits** — verified
via `git diff --stat` (only the new `test_cpu_tst.c` is added).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0260 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: one new build target

`test_cpu_tst` is a genuinely new executable (new mnemonic, new file,
matching CLR's/NOT's own R0006 precedent) — `add_executable`/
`target_link_libraries`/`add_test` entries added, plus the `verify`
target's own `COMMAND`/`COMMENT`/`DEPENDS` wiring updated to include
it.
