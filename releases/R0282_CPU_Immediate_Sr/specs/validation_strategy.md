# Technical Specification — Validation Strategy
Release: R0282_CPU_Immediate_Sr

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_ori.c` — extended in place, 8 new tests

Basic correctness; the full-16-bit-sr differentiator (Trace genuinely
set, unlike the CCR form); immediate-read failure; adjacency against
the CCR-shaped sibling (differs by exactly bit 6) and the
structurally-adjacent ANDI-to-SR sibling; Privilege Violation raised
correctly with full frame verification; confirmation the immediate is
never read when the violation fires; determinism.

### `tests/machine/test_cpu_andi.c` — extended in place, 8 new tests

Same structure as ORI's own, PLUS the dedicated self-demotion test
(`test_andi_sr_can_demote_itself_out_of_supervisor_mode`) — the one
test unique to ANDI among the three mnemonics, since only clearing
Supervisor (not setting it via OR, not toggling it via XOR in a test
that doesn't specifically target that bit) demonstrates the
self-demotion consequence most directly.

### `tests/machine/test_cpu_eori.c` — extended in place, 7 new tests

Same structure as ORI's own (basic, full-sr differentiator, immediate
-read failure, both adjacency tests, Privilege Violation, determinism)
minus the standalone "never reads immediate on violation" test, which
ORI's own file covers once for the whole family's own shared handler
shape.

22 tests total across the three files.

### No pre-existing tests required updating

`grep`'d the entire header/source/test tree for all three new MATCH
values (`0x007C`, `0x027C`, `0x0A7C`) before writing any code: zero
collisions. These are brand-new opcodes with no pre-existing callers,
unlike R0281 (which had to retrofit six pre-existing RTE-calling
tests) or R0280 (which had to relocate a canary opcode).

## Address planning

New SR-immediate tests reuse the `0x100`-range for opcode placement
(matching the file's own CCR section immediately above it) and
`0x300` for the stack-frame region when a Privilege Violation test
needs one, with vector 8's own table entry at `8*4=32` and handler
target `0x400` — the same convention R0281's own tests established.

## Regression validation

Every pre-R0282 test file OTHER than `test_cpu_ori.c`,
`test_cpu_andi.c`, and `test_cpu_eori.c` requires **zero source
edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0282 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds; this Release adds no new integration
point. Gate 4 evidence includes an explicit `git diff` check on both
files, plus `am_status.h`, `am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no changes

No new executables — all three affected files are already-registered
executables; the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT`
lists require no edits.
