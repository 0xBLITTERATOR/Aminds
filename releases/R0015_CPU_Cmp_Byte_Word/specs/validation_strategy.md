# Technical Specification — Validation Strategy
Release: R0015_CPU_Cmp_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` (extended, 75 new checks, 116 total in
this suite) — same dependency-free `[PASS]`/`[FAIL]` style, per size
(`.B`/`.W`):

- register-unchanged assertions come first and are the most prominent
  (destination, source, then the full poison test) - the defining
  property, mirroring CMP.L's own R0012 emphasis;
- register-field extraction both directions (verified via flags, since
  nothing is stored);
- source's stale upper bits don't affect the comparison (read-only, so
  there is no "destination preserved" idiom needed - nothing is ever
  written);
- N/Z at the narrow width's own boundaries;
- **V/C boundary matrix per size** (4 cases each), reused from
  `sub_semantics_bw.md`'s already-verified values, independently
  re-checked via script rather than trusted by inheritance;
- **X unaffected** at each width, both starting states (set/clear) -
  not "mirrors C" the way SUB's tests read;
- system byte unaffected;
- same-register (`D3,D3`) always-equal, modifies-nothing case;
- misdecode regression: a CMPA.W-shaped opcode does not match CMP.W
  (CMP.B has no equivalent - CMPA.B doesn't exist); CMPM's opmode-100
  exclusion not re-tested per size (established once for CMP.L,
  applies structurally to every size sharing the mask shape);
- determinism / repeatability.

Plus one cross-size test (`test_cmp_size_field_discriminates_b_w_l`,
adapted for CMP's "nothing is ever stored" shape - checks flags per
size instead of a stored value).

**Two pre-existing tests are updated, not added fresh**:
`test_cmp_does_not_misdecode_cmp_b_shaped_opcode` and
`_w_shaped_opcode` now assert `CMP.B/W D0,D0` sets `Z` and modifies
nothing at all, instead of `AM_ERROR_OPCODE_NOT_IMPLEMENTED` - the
third occurrence of the pattern R0013 established.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

The eleven OTHER pre-R0015 test files require **zero source edits** -
verified via `git diff --stat` showing no changes.
`test_cpu_cmp.c` itself shows a diff - **expected and documented**,
same category R0013/R0014 established. R0012's other 20 test
functions remain textually present, unmodified in logic (only the
`cmp_opcode` helper's call sites were mechanically renamed to
`cmp_l_opcode`).

Total: 712 checks passing across all twelve suites (637 pre-existing
+ 75 new).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0015 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 13th consecutive Release.

## Boundary-value hand verification

Both boundary matrices (byte and word) in `cmp_semantics_bw.md` were
independently re-derived via a short Python script during Gate 4,
confirming the test suite's expected values before the suite was
trusted.
