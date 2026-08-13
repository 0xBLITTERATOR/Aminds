# Technical Specification — Validation Strategy
Release: R0055_CPU_Move_PC_Relative_Indexed

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 32 new tests, 55
new checks, 1975 total checks in this suite), covering:

- basic effective-address fetch relative to `(pc+2) + index + disp8`
- a dedicated test proving the base is EXACTLY `pc+2` (not `pc`, not
  `pc+4`), exploiting the natural overlap between the extension-word
  read and the effective-address read at zero index and zero
  displacement (R0053's own idiom, reapplied)
- data-register and address-register index roles, each at both W and
  L size, with the W/L direct-contrast idiom reused from R0041
  unchanged (same D1/A1 value, only the size bit flipped, expected to
  fail at L size due to landing out of Memory's own range)
- positive and negative 8-bit displacement, confirming sign-extension
  reused from R0041 unchanged
- index register left unchanged (read-only)
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full isolation (`poison_registers`), confirming every A and D
  register (other than the destination and the index) is untouched —
  there is no base register at all
- A7-as-index in both user and supervisor mode, reused from R0041
  unchanged, confirmed fresh for this base/index combination
- TWO distinct failure-point tests: the extension-word read failing,
  and the extension word succeeding but the effective-address read
  failing
- misdecode regression against EIGHT prior sibling rows: R0025 (plain
  indirect), R0029 (postincrement), R0033 (predecrement), R0037
  (displacement), R0041 (indexed), R0045 (Absolute Short), R0049
  (Absolute Long), and R0053 (PC-relative Displacement) — the
  project's first nine-sibling non-collision proof
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`, using a per-iteration INDEX REGISTER value (not displacement
  — see the Gate 4 lesson below) so all four instructions correctly
  reach the SAME shared target address despite `pc` itself changing
  each iteration

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`.

Total checks freshly enumerated by direct per-suite execution: 3821
across all twenty suites (1975 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0055 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0055 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 50th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read16`/`read32`
unchanged, no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

The exact PC-relative base value (`cpu->pc + 2`) and its reuse
unchanged when combined with an index register was verified by reading
Musashi's own `m68ki_get_ea_pcix`/`m68ki_get_ea_ix` implementations
directly before any code was written, confirming `REG_PC` is captured
by value before the extension-word read advances it, and that the
index decode itself never depends on what base it is given.

## Test-authoring bug caught and fixed during Gate 4 (not a production
bug)

The `repeated_n_times_is_reproducible` test's first draft tried to
carry the per-iteration varying offset in the 8-bit signed displacement
field, mirroring R0053's own 16-bit-displacement approach — but the
required offset does not fit `int8_t`'s `-128..127` range at this
project's own test addresses (unlike R0053's own 16-bit displacement,
which easily covered it). Caught on first test run (2 checks failed)
and fixed by carrying the per-iteration varying term in the INDEX
REGISTER instead (a full 32-bit value, set fresh before each
iteration's own execute call), holding the displacement fixed at `0`.
