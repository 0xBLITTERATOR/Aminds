# Technical Specification — Validation Strategy
Release: R0019_CPU_Logical_And_Or_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` and `tests/machine/test_cpu_or.c`
(each extended in place, 77 new checks per file, 113 total in each) —
new `.B`/`.W` sections mirroring each file's own R0016 (`.L`)
structure:

- basic AND/OR value correctness, source unchanged, source's stale
  upper bits don't leak into the narrow computation, destination's
  stale upper bits preserved on write, register-field extraction both
  directions, full isolation (`poison_registers`)
- same-register (destination field == source field) - "value no-op,
  not a flags no-op" at each narrow width, same framing as the `.L`
  form's own test
- N/Z at narrow-result boundaries; V and C unconditionally cleared
  (single test per size); X unaffected both starting states; system
  byte unaffected
- misdecode regressions: the existing `0xC0C0` (MULU.W-shaped, AND) /
  `0x80C0` (DIVU.W-shaped, OR) opcode is re-confirmed rejected at each
  new size, since the opmode value alone (not size) determines the
  exclusion
- determinism / repeated-execution reproducibility, per size
- one cross-size test per file (`test_and_size_field_discriminates_b_w_l`,
  `test_or_size_field_discriminates_b_w_l`) confirming the three
  sibling `0xF1F8`-shaped masks never cross-dispatch - AND's own uses
  an all-ones destination (its absorbing identity, isolating exactly
  the source's own slice at each width); OR's own uses a
  zero-seeded destination (its own identity element), the complement
  design choice

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## No cross-mnemonic correction (confirmed, not merely assumed)

Unlike R0018, no other test file requires any correction. Verified via
`grep` across all `tests/machine/*.c` for `0xC000`/`0xC040`/`0x8000`/
`0x8040` before implementation began - no collision found. See
`logical_and_or_semantics_bw.md`.

## Regression validation

All thirteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_and.c` and `test_cpu_or.c` (both planned extensions) show
diffs.

Total: 1072 checks passing across all fifteen suites (918
pre-existing + 77 new AND.B/W checks + 77 new OR.B/W checks).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0019 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 17th consecutive Release.

## The property requiring hand-verification beyond automated testing

Per this Release's own Verification plan, the partial-width read/write
shape (source's stale upper bits discarded, destination's stale upper
bits preserved) was sanity-traced by hand for `handle_and_b_dn_dn`
during Gate 4, confirming the same discipline ADD.B/W's own Gate 4
applied (R0013). No boundary-matrix hand-verification is needed here
the way ADD/SUB/CMP each required - V/C are unconditionally cleared,
not data-dependent, for every AND/OR size.
