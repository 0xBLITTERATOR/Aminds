# Technical Specification — Validation Strategy
Release: R0077_CPU_Add_Absolute_Short_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 48 new tests, 86
new checks, 1658 total checks in this suite), covering, per handler:

- basic sum (read direction) / write-back preserving the destination's
  own upper bits (write direction)
- source register unchanged (write direction) / destination's own
  upper bits preserved (read direction)
- full isolation, including confirming every A register, including A7
  (usp/ssp), is completely untouched — no register operand at all
- N/Z boundaries, one representative V/C overflow quadrant per size
  (per the project's own established byte/word-wave economy — the
  full four-quadrant matrix stays at the `.L`-establishing release,
  R0075/R0076), X mirrors C
- system byte unaffected
- TWO distinct failure-point tests per handler: the extension-word
  read failing, and the effective-address read/write failing after the
  extension word already succeeded
- misdecode regression against R0061's/R0062's own byte/word
  plain-indirect rows, R0075's/R0076's own `.L` absolute-short rows,
  and each other's own new sibling rows within this Release
- determinism

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the NINETEENTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5584
across all twenty suites (1658 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0077 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0077 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read8`/`read16`/`write8`/`write16`
unchanged, all already existing since R0004/R0008/R0009/R0027.

## The property requiring hand-verification beyond automated testing

That narrowing R0075's/R0076's own `.L`-size Absolute Short shape to
byte/word widths introduces no new register-read requirement at any
size was confirmed by direct inspection of the resulting handler
bodies — each is a straightforward width-narrowing of the already-
proven `.L` shape, with no register read to reconsider.

## Test-authoring bugs this time: TWO, caught and fixed during Gate 4

Both `_source_read_failure_...`/`_destination_read_failure_...`
byte-sized tests initially used extension-word address `0x03FF`, a
copy-paste artifact from the `.L`-size version's own out-of-range
literal - `0x03FF` is actually the LAST valid byte offset in this
project's own 1024-byte interim Memory, so the byte read SUCCEEDED
rather than failing as intended. Fixed by using `0x0400` (genuinely
one past the end) for both. Full detail in the Release Document's own
Section 9 and `../docs/README.md`.
