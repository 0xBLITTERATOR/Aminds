# Technical Specification — Validation Strategy
Release: R0256_CPU_Bit_Manipulation_Immediate_Memory_Ea

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Four files EXTENDED IN PLACE (not forked), same dependency-free
`[PASS]`/`[FAIL]` style as every prior suite. Each mnemonic receives
12 new tests (2 per submode × 6 submodes):

- **Post-Increment/Pre-Decrement**: basic test (correct bit operation,
  `An` updated by 1 only after success) + bit-number extension-word
  failure test.
- **Displacement/Indexed/Absolute Short/Absolute Long**: basic test
  using DELIBERATELY DIFFERENT numeric values for the bit number and
  the addressing computation, positively proving the two-extension-
  word ordering (a swapped-order implementation would produce a wrong
  bit number, a wrong address, or both) + bit-number extension-word
  failure test.

30 checks per mnemonic, 120 new checks total across 48 new tests.
NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Why the DI/IX/AW/AL tests use deliberately mismatched numeric values

R0255's own AI-only tests could use "natural" values (the same number
appearing in multiple roles) because AI has no addressing extension
word to confuse with the bit-number word. This Release's own DI/IX/AW/
AL tests deliberately choose a bit number and an addressing value that
are NUMERICALLY DIFFERENT and would produce a WRONG result if
conflated - e.g. bit number `2` with displacement `16`: reading these
in the wrong order, or reading the same word twice for both purposes,
would produce an address of `An + 2` (wrong) or a bit number derived
from `16` (wrong), either of which is observably different from the
correct result. This is the specific test design that closes the gap
R0255's own documentation explicitly flagged as unproven.

## Address planning

Opcode addresses use a fresh sequential range (`0x2E0-0x338`) within
each file, continuing directly from that file's own R0255 range.
Destination byte addresses use a LOW region (`0x10`-`0x24`) distinct
from both the opcode range and R0253's/R0254's/R0255's own `0x300`
region - chosen specifically to keep the opcode area (which itself
spans multiple extension words per test, up to `pc + 8` for AL) and
the destination-byte area from ever numerically overlapping within a
single test, even though each test's own fresh `am_memory_t` instance
already guarantees no CROSS-test interference regardless. Bit-number
extension-word failure tests reuse the project's own established
`0x3FE` opcode-placement convention.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for all 24 of this Release's
own new opcode values BEFORE writing any code.

## Regression validation

Every pre-R0256 test file OTHER than the four Bit Manipulation files
requires **zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0256 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_btst`/`test_cpu_bchg`/`test_cpu_bclr`/`test_cpu_bset` are
extended in place, not forked — only the `verify` target's own
`COMMENT` acceptance-range wording updated.

## MILESTONE: full-suite regression confirms Bit Manipulation's own complete coverage

The `verify` target's own full run, executed after this Release's own
changes, exercises Bit Manipulation across BOTH bit-number sources and
ALL EIGHT destination modes (Dn plus all seven Memory `<ea>` submodes)
together for the first time as a completed family - zero regressions
observed.
