# R0325 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22
**Gate:** 4 — Dual-Layer Validation (Sonnet; Host-Side only, Target N/A)

Every figure below was produced by the orchestrating session re-running
the build and the suites itself, in a clean build directory, not copied
from the Gate 3 implementation agent's report — this project's standing
"verify before assuming" discipline for a Release that touches the
machine coordinator.

## Build

```
$ cmake -S . -B build_gate4 -DCMAKE_BUILD_TYPE=Debug
$ cmake --build build_gate4 --target verify
```

Clean configure and build from scratch, **zero warnings**, under the
same `-Wall -Wextra -Werror` configuration established in R0001.

## Standalone Test Execution

```
$ ./build_gate4/test_timing_master_clock
=== Aminds R0325 Machine Timing - Master Clock verification ===
...
=== RESULT: ALL CHECKS PASSED ===
$ echo $?
0
```

**127 checks across 19 test functions, all passing on the first run** —
no test-authoring bug was found or corrected in the C suite (the one
authoring bug this Release hit was in the CMake wiring; see below).

```
$ ./build_gate4/test_machine_skeleton
...
=== RESULT: ALL CHECKS PASSED ===
$ echo $?
0
```

R0002's own frozen lifecycle suite still passes with **the same 22
checks in the same 7 functions as before this Release** — only the step
test's wording changed (exact `step_count` counts → monotonic
`timing.cck`), per Gate 2 condition C7.

## Full Regression

```
$ cmake --build build_gate4 --target verify
...
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
$ echo $?
0
```

- **19,296 `[PASS]` lines, 0 `[FAIL]` lines, 0 compiler warnings.**
- **89 `RESULT: ALL CHECKS PASSED` banners.**

**Suite-count convention, stated once here as the milestone state file
asked Gate 4 to settle it:** the `verify` target runs **88 `test_*`
executables** (87 before this Release; `test_timing_master_clock` is the
88th) **plus two scripts** — `tests/verify_repository.sh`, which prints
its own banner, and `tests/check_no_dynamic_allocation.sh`, which prints
a `[PASS]` line but no banner. That is why the banner count is 89 here
and was 88 at R0324, and why R0324's own report said "88 suites". Future
reports should say **"N test executables + 2 scripts"** rather than a
bare suite count.

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_cpu.h src/machine/am_cpu.c \
    include/aminds/am_memory.h src/machine/am_memory.c \
    include/aminds/am_chipset.h src/machine/am_chipset.c \
    include/aminds/am_status.h src/hal/
(empty)
```

Confirmed empty, re-run independently. The 1,165-row opcode dispatch
table and every CPU handler are untouched by this Release.

## No frequency in machine arithmetic

```
$ grep -n "AM_TIMING_CCK_HZ" src/machine/*.c
(no matches)
```

The Hz values appear only at their `#define` site in `am_timing.h` and
in the test that guards their values against silent edits — the
enforceable form of ADR-0013's "no frequency enters the machine"
(Manifest Sec 17.2), replacing a promise with a check.

## ADR-0013 Decision 2 verbatim check

Decision 2's bold definition was extracted from
`docs/adr/0013-cck-master-clock-and-machine-step.md` and from
`am_machine_step`'s doc comment in `include/aminds/am_machine.h`,
whitespace-normalised, and compared: **identical**, as Gate 2's own
Gate 3 conditions required.

## One deviation from the Gate 3 instructions, disclosed

The `verify` echo string specified for the new suite contained
parentheses — `"Running Machine Timing - Master Clock (CCK) - test
suite..."`. CMake's Makefile generator does not escape parentheses in an
`-E echo` recipe line, so `/bin/sh` received an unquoted `(CCK)` and the
whole `verify` target aborted with a syntax error immediately after
`test_cpu_interrupt`. No other echo in the 1,288-line `CMakeLists.txt`
contains parentheses, which is why this had never surfaced. The Gate 3
agent fixed it by using the file's own established punctuation —
`"Running Machine Timing - Master Clock, CCK - test suite..."` — rather
than a backslash escape, which would have been an unexplained constant
under the No Magic Principle (Manifest Sec 7.2). Recorded here rather
than absorbed silently; Francesco may overrule the wording.

## Result

**PASS.** The first Release of the Machine Timing milestone. The virtual
Amiga now measures time in colour clocks: 70,824 `am_machine_step` calls
advance a PAL machine through exactly one historical frame, with the
beam counters returning to the top of the frame, and the CPU, Memory and
Chipset subsystems byte-for-byte unchanged throughout. Bare-Metal Target
Validation is Not Applicable — see `target/NOT_APPLICABLE.md`.
