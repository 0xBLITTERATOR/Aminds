# Technical Specification — Validation Strategy
Release: R0056_CPU_Move_PC_Relative_Indexed_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 64 new tests, 112
new checks, 2087 total checks in this suite), 32 tests x 2 sizes,
covering:

- basic effective-address fetch at byte/word size relative to
  `(pc+2) + index + disp8`
- a dedicated test proving the base is EXACTLY `pc+2`, reusing R0053's
  own overlap idiom (adapted: the narrow read lands on the extension
  word's own high byte at byte size, its own full value at word size)
- destination's own stale upper bits preserved
- data-register and address-register index roles, each at both W and
  L size, with R0041's own directed-failure contrast idiom reused
- positive and negative 8-bit displacement (sign-extension re-verified)
- index register left unchanged (read-only)
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full isolation (`poison_registers`)
- A7-as-index in both user and supervisor mode, at each size
- TWO distinct failure-point tests per size: extension-word read
  failing, effective-address read failing
- misdecode regression against EIGHT prior sibling rows per size:
  R0027 (plain indirect), R0031 (postincrement), R0035
  (predecrement), R0039 (displacement), R0043 (indexed), R0047
  (Absolute Short), R0051 (Absolute Long), and R0054 (PC-relative
  Displacement) — the project's first nine-sibling non-collision proof
  against the byte/word-READ sibling set
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`, using a per-iteration INDEX REGISTER value (reusing R0055's
  own field-range lesson) so all four instructions correctly reach the
  SAME shared target address despite `pc` itself changing each
  iteration

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates only).

Total checks freshly enumerated by direct per-suite execution: 3933
across all twenty suites (2087 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0056 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0056 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 51st consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read8`/`read16`
unchanged, both already existing since R0027.

## The property requiring hand-verification beyond automated testing

Re-confirmed, rather than assumed, that PC-relative Indexed's own
first byte-sized Release introduces no new machinery — checked the
actual facts (am_memory_read8/read16 already exist; the mixed
A7-aliasing case is size-independent) rather than pattern-matching
R0054's own "no new mechanism" conclusion, reached for a DIFFERENT
mechanism, before writing any implementation code.

## Test-authoring bug caught and fixed during Gate 4 (not a production
bug)

The dedicated "base is exactly pc+2" test at byte size initially
asserted the wrong byte value from the deliberately-overlapping
extension word (`0x00` instead of the correct `0x08`, since
`am_memory_write16`'s own big-endian storage puts the extension word's
high byte, not its low byte, at the effective address when index and
displacement are both zero). Caught on first test run (1 check
failed) and fixed by tracing the actual byte offset explicitly rather
than assuming which byte would land there.
