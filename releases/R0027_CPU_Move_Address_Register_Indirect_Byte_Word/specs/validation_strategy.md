# Technical Specification — Validation Strategy
Release: R0027_CPU_Move_Address_Register_Indirect_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 60 new checks,
220 total in this suite), 17 tests per size (34 total):

- basic fetch-and-store correctness at each size; the address register
  itself proven unchanged
- the two-sided partial-width write: destination's stale upper bits
  proven preserved at each size
- N/Z boundaries (computed from the narrow fetched value, not the full
  post-write register); V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full register isolation (`poison_registers`, with the source address
  register overridden to a valid address so the read succeeds)
- A7 aliasing, verified in BOTH user mode (`usp`) and supervisor mode
  (`ssp`), at each size
- a failed Memory read (out-of-range address), confirmed via full
  `memcmp` to leave `cpu` completely unmodified, at each size
- misdecode regression at each size: a source-mode-`001` (Address
  Register Direct) opcode is rejected, not misdecoded as this
  Release's own mode-`010` indirect fetch
- determinism, and reproducibility across four instructions reading
  from the same address into different destination registers, at each
  size

NULL/uninitialized-argument handling for `am_memory_read8`/`write8`
not duplicated in `test_cpu_move.c` - the bounds-check shape mirrors
`am_memory_read16`/`write16`'s own already-covered pattern, and is
exercised indirectly through this Release's own read-failure tests.

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c` (planned extension, same mnemonic) shows a diff.

Total checks freshly enumerated by direct per-suite execution: 2066
across all twenty suites (220 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0027 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0027 code, including the new
`am_memory_read8`/`write8` primitives.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 25th consecutive Release.

## The property requiring hand-verification beyond automated testing

Per this Release's own Verification plan, `am_memory_read8`/`write8`'s
own bounds check (`address >= AM_MEMORY_INTERIM_SIZE`) was hand-traced
during Gate 4 against the boundary case (`AM_MEMORY_INTERIM_SIZE - 1`
must succeed, `AM_MEMORY_INTERIM_SIZE` must fail), confirming it is
neither off-by-one nor mistakenly copied from the 16/32-bit versions'
own overflow-aware comparison (`address + N < address`), which is
unnecessary for a single-byte access since there is no multi-byte span
that could overflow `uint32_t` arithmetic. This mirrors the same
"don't just trust that it compiles and passes" discipline R0025 and
R0026 each applied to their own new correctness-critical properties.
