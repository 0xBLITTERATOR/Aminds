# Technical Specification — Validation Strategy
Release: R0018_CPU_Logical_Eor_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` (extended in place, 77 new checks, 118
total in this suite) — new `.B`/`.W` sections mirroring the file's own
R0017 (`.L`) structure, each led by the same two role-reversal-focused
tests EOR.L had, adapted for narrow width:

- **`test_eor_b_writes_to_ea_register_not_dn_register`** /
  **`test_eor_w_writes_to_ea_register_not_dn_register`** and
  **`test_eor_b_field_order_is_not_accidentally_symmetric`** /
  **`test_eor_w_field_order_is_not_accidentally_symmetric`** - manually
  traced by hand during Gate 4, confirming that swapping
  `reg_src`/`reg_dst` in either handler would make these fail, not
  silently pass.
- basic XOR value correctness, `Dn` (source) unchanged, source's stale
  upper bits don't leak into the narrow computation, destination's
  stale upper bits preserved on write, register-field extraction both
  directions, full isolation (`poison_registers`)
- same-register (`Dn` field == `<ea>` field) - always exactly zero at
  each width
- N/Z at narrow-result boundaries; V and C unconditionally cleared
  (single test per size); X unaffected both starting states; system
  byte unaffected
- misdecode regressions: CMPM.B-shaped (`0xB108`) and CMPM.W-shaped
  (`0xB148`) opcodes are both rejected, not misdecoded
- determinism / repeated-execution reproducibility, per size
- one cross-size test (`test_eor_size_field_discriminates_b_w_l`)
  confirming the three sibling `0xF1F8`-shaped masks never
  cross-dispatch

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## The cross-mnemonic correction to `test_cpu_cmp.c`

`test_cmp_does_not_misdecode_opmode_100_shaped_opcode` (constant
`OPCODE_CMP_OPMODE_100_SHAPE = 0xB100`) is updated in place: same test
name, same constant name, new assertion. Previously asserted
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` and a full `memcmp`-based
unchanged-state check (correct through R0012-R0017, before EOR.B
existed). Now asserts `AM_OK`, `D0`'s low byte becomes
`0x00000000`, and `Z` is set - `EOR D0,D0` at byte width, the same
self-XOR-to-zero fact `test_eor_b_same_register_source_and_destination_always_zeroes`
proves in `test_cpu_eor.c`, now confirmed independently from CMP's own
test file too. Net effect: 2 checks removed, 3 checks added (+1 net),
119 total in that suite. This is the session's first cross-mnemonic
occurrence of the "own regression opcode now real" pattern - see
`logical_eor_semantics_bw.md` for the full derivation.

## Regression validation

All thirteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_eor.c` (planned extension) and `test_cpu_cmp.c` (planned,
predicted cross-mnemonic correction) show diffs, each for a distinct,
documented reason - not conflated into one undifferentiated "test
changes" bucket.

Total: 918 checks passing across all fifteen suites (800 pre-existing
+ 77 new EOR.B/W checks + 1 net corrected check in `test_cpu_cmp.c`).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0018 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 16th consecutive Release.

## The properties requiring hand-verification beyond automated testing

Per this Release's own Verification plan, `reg_src`/`reg_dst`'s role
assignment in both `handle_eor_b_dn_dn` and `handle_eor_w_dn_dn` was
traced by hand against each size's own role-reversal tests during Gate
4, confirming both would fail (not silently pass) if the roles were
swapped - the same discipline EOR.L's own Gate 4 applied (R0017),
repeated independently at each new width rather than assumed to carry
over automatically from the `.L` case.
