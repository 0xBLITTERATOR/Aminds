# Technical Specification — Validation Strategy
Release: R0263_CPU_Cmp_Address

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### New file: `tests/machine/test_cpu_cmpa.c`

Same dependency-free `[PASS]`/`[FAIL]` style as every prior suite,
mirroring `test_cpu_adda.c`'s own R0262 structure closely, adapted for
a compare rather than an accumulate. Per size (`.W`, `.L`):

- **One basic-correctness test per source addressing form** (12 per
  size), each confirming `AM_OK`, correct `pc` advancement, and — the
  genuinely different assertion from ADDA/SUBA — that An is UNCHANGED.
- **sign_extends_negative_source_before_comparing** (`.W` only):
  confirms the SOURCE is sign-extended, using the N flag as the
  differentiator (a wrong zero-extension would produce a visibly
  different N outcome).
- **flags_computed_at_full_32_bit_width_not_16_bit** (`.W` only): the
  one genuinely new question this Release answers — an operand pair
  (`An = 0x00020000`, source `= 0x0001`) where a 16-bit-only
  computation would wrongly diverge (N=1, C=1) from the correct
  32-bit one (N=0, C=0).
- **v_flag_boundary** (both sizes): reuses CMP's own already-
  established boundary (`0x7FFFFFFF` vs `-1`, giving V=1, C=1, N=1),
  proving CMPA reuses CMP's own formula rather than inventing a new
  one.
- **pi_same_register_ordering** (`.W` only, representative of the
  mechanism at both sizes): the same-register ordering question,
  proven with operand values where a wrong pre-adjusted ordering would
  produce a visibly different C-flag outcome than the correct
  post-adjusted one.
- **does_not_write_back**: An is byte-for-byte identical before and
  after, using an operand pair whose difference is nonzero (ruling out
  "coincidentally unchanged because the difference was zero").
- **targets_correct_register_only**: full-register-file isolation via
  poisoning, confirming NO register is written except SR.
- **a7_source_and_destination_aliasing**: both directions, both
  privilege modes.
- **does_not_misdecode_&lt;sibling-size&gt;_shape_or_ordinary_cmp**:
  sibling size decodes through its own handler (proven via an operand
  pair engineered so a misdecode produces a DIFFERENT equality
  outcome, not just a different but still-nonequal result); an
  ordinary CMP.W Dn,Dn-shaped opcode still sets flags (CMP's own real
  effect), not CMPA's own.
- **is_deterministic_across_instances**: standard comparison.

91 checks across 36 tests (21 for `.W`, including its own four extra
tests; 15 for `.L`).

### Thirty-four pre-existing tests updated in place across two files

`test_cpu_cmp.c` (12 tests) and `test_cpu_eor.c` (22 tests), each
using `OPCODE_CMPA_L_SHAPE`/`OPCODE_CMPA_W_SHAPE` (`0xB1C0`/`0xB0C0`),
identified via direct constant-value matching. Updated via the same
programmatic transformation approach R0261/R0262 already established:
`AM_OK` returned, `cpu.pc == before.pc + 2u` confirming genuine
execution. Since every affected test constructs `CMPA.L/W D0,A0` on a
freshly-initialized (all-zero-register) `cpu`, the update additionally
asserts Z is now set (0 - 0 = 0) and that neither `A0` nor `D0` was
written.

**Discovery note**: Gate 0 research correctly predicted `test_cpu_cmp.c`
would need updating (12 tests, matching its own prediction exactly),
but did not surface `test_cpu_eor.c`'s own 22 equivalent tests. These
were found only after fixing `test_cpu_cmp.c` and re-running `verify`,
which is what revealed `test_cpu_eor.c`'s own previously-hidden
failures — the same "chained COMMAND early-exit hides later failures"
lesson R0262 already documented, recurring here in a different form
(this time hiding an entire SECOND file Gate 0's own research had not
even flagged as a candidate, not just a sibling file already known to
share the same opcode-constant pattern).

## Address planning

`test_cpu_cmpa.c`'s own `.W` and `.L` sections reuse the SAME address
range (`0x100-0x250`) within their own size section, mirroring
`test_cpu_adda.c`'s own established per-size sectioning convention.

## Regression validation

Every pre-R0263 test file OTHER than `test_cpu_cmp.c`/`test_cpu_eor.c`
requires **zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0263 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: one new build target

`test_cpu_cmpa` is a genuinely new executable — `add_executable`/
`target_link_libraries`/`add_test` entries added, plus the `verify`
target's own `COMMAND`/`COMMENT`/`DEPENDS` wiring updated.
