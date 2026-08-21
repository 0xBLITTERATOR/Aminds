# Technical Specification — Validation Strategy
Release: R0262_CPU_Add_Sub_Address

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### New files: `tests/machine/test_cpu_adda.c`, `tests/machine/test_cpu_suba.c`

Same dependency-free `[PASS]`/`[FAIL]` style as every prior suite,
mirroring `test_cpu_movea.c`'s own R0261 structure closely. Per size
(`.W`, `.L`), per mnemonic:

- **One basic-correctness test per source addressing form** (12 per
  size), each confirming `AM_OK`, correct `pc` advancement, and the
  correct accumulated/subtracted value.
- **sign_extends_negative_source_before_adding/subtracting** (`.W`
  only): confirms the SOURCE, not the result, is sign-extended.
- **pi_same_register_for_source_and_destination** (`.W` only,
  representative of the mechanism at both sizes): the genuinely new
  same-register ordering question, proven with an explicit
  POST-adjusted-base expected value.
- **sets_no_flags**: an operand pair that WOULD set flags under the
  ordinary (non-address) sibling's own rule, confirmed to leave every
  CCR bit untouched.
- **targets_correct_register_only**: full-register-file isolation.
- **a7_source_and_destination_aliasing**: both directions, both
  privilege modes.
- **does_not_misdecode_&lt;sibling-size&gt;_shape_or_ordinary_&lt;add/sub&gt;**:
  sibling size decodes through its own handler; an ordinary ADD.W/
  SUB.W Dn,Dn-shaped opcode still sets flags (ADD's/SUB's own real
  effect), not ADDA's/SUBA's own.
- **is_deterministic_across_instances**: standard comparison.

95 checks across 35 tests each (19 for `.W`, including its own two
extra tests; 16 for `.L`).

### Fifty pre-existing tests updated in place across two files

`test_cpu_add.c` (25 tests using `OPCODE_ADDA_{W,L}_SHAPE`,
`0xD0C0`/`0xD1C0`) and `test_cpu_sub.c` (25 tests using
`OPCODE_SUBA_{W,L}_SHAPE`, `0x90C0`/`0x91C0`) each had every one of
their own `AM_ERROR_OPCODE_NOT_IMPLEMENTED`-asserting tests
constructing these exact opcodes identified via direct constant-value
matching (not function-name matching, since several of
`test_cpu_add.c`'s own tests carry a misleading "misdecode_movea" name
from a historical copy-paste), then updated via the same programmatic
transformation approach R0261 already established for
`test_cpu_move.c`: `AM_OK` returned, `cpu.pc == before.pc + 2u`
confirming genuine execution.

**Discovery note**: the first `cmake --build build --target verify`
run after implementing the handlers surfaced 50 failures, all from
`test_cpu_add.c` — but the underlying `verify` target's own chained
`COMMAND` sequence stops at the FIRST nonzero-exit-code command, which
meant `test_cpu_sub.c`'s own equivalent 50 failures were silently
HIDDEN behind `test_cpu_add.c`'s own earlier failure in the chain and
did not appear in that first run's own output at all. This was
recognized before concluding the fix was complete: `test_cpu_add.c`
was fixed and rebuilt individually first, confirming it passed in
isolation, THEN the full `verify` chain was re-run, which is what
revealed `test_cpu_sub.c`'s own previously-hidden failures for a
second, separate fix pass. Recorded here so a future Release facing a
similar multi-file regression doesn't assume "verify only showed one
file's failures" means "only one file was affected."

## Address planning

Each file's own `.W` and `.L` sections reuse the SAME address range
(`0x100-0x250`) within their own size section, mirroring MOVEA's own
established per-size sectioning convention.

## Regression validation

Every pre-R0262 test file OTHER than `test_cpu_add.c`/`test_cpu_sub.c`
requires **zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0262 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: two new build targets

`test_cpu_adda`/`test_cpu_suba` are genuinely new executables —
`add_executable`/`target_link_libraries`/`add_test` entries added for
both, plus the `verify` target's own `COMMAND`/`COMMENT`/`DEPENDS`
wiring updated. The verify-target echo strings avoid literal `<ea>`
from the start ("all source ea forms"), proactively applying the
lesson R0261 had to apply reactively.
