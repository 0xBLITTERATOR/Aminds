# R0328 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)

Every figure below was produced by the orchestrating session re-running
the configure, build and suites itself, in a clean out-of-tree build
directory (`build_gate4_r0328`, removed after use), not copied from an
implementation agent's report — this Release was implemented directly
by the orchestrating session (an ordinary, proven-pattern data batch),
so this is a second, independent verification pass rather than a first
one.

## Build

```
$ rm -rf build_gate4_r0328
$ cmake -S . -B build_gate4_r0328 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0328 --target verify             # rc 0
```

Clean configure and build from scratch: **0 `warning:` lines, 0
`error:` lines**.

## The Gate 3 authoring bug, and how it surfaced (full account)

The first draft of `test_cpu_timing_add.c` (77 forms) reused
`test_cpu_timing_move.c`'s own opcode-construction convention: for a
form named `handle_X_A_B`, place register `A`'s value at bits 11-9 and
`B`'s at bits 2-0, or the reverse depending on which side was "source"
vs "destination" — correct for MOVE, which genuinely swaps those fields
between directions.

The first run reported **12 `[FAIL]`** out of 154 checks, all of the
shape `"<form> executes"` (not a timing mismatch — the instruction
itself failed to execute as intended):

```
[FAIL] add_b_dn_aw executes
[FAIL] add_b_dn_aw publishes 16(3/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(aw)
[FAIL] add_b_dn_pd executes
...
```

Tracing `handle_add_b_dn_ai`, `handle_add_b_dn_pd`, and
`handle_add_b_dn_aw`'s own field-extraction code directly showed the
Dn register is read from bits 11-9 in **every** ADD form, regardless of
whether it plays the source or destination role — the opcode's own
"opmode" bits (fixed by MASK/MATCH) select the direction, not the
register's bit position. Five of the twelve failures (the `pi`/`pd`
forms) had a coincidentally still-in-bounds but wrong effective address
(reading `cpu.a[1]`, left at its zero-initialized default, instead of
`cpu.a[0]`); the other seven (`aw`/`al` forms) produced an opcode whose
low bits no longer matched that row's own `MASK`, so the dispatcher
returned `AM_ERROR_OPCODE_NOT_IMPLEMENTED` instead of routing to the
intended handler at all.

Fixed by correcting the generator (register operand always at bits
11-9, EA's own register always at bits 2-0 — one rule, no swap) and
regenerating the whole file. **Second run: 154/154 `[PASS]`, rc 0.** No
expected timing value was ever touched; the bug was entirely in test
construction. The same fix was applied before generating the 26-form
access-count extension, which passed on its own first run (52/52).

## Full Regression

- **19,808 `[PASS]`, 0 `[FAIL]`.**
- **93 suite "ALL CHECKS PASSED" banners.**
- `rc 0`.

19,602 (R0327's own baseline) + 206 new checks (154 + 52) = 19,808.

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_cpu.h include/aminds/am_memory.h \
    src/machine/am_memory.c include/aminds/am_chipset.h \
    src/machine/am_chipset.c include/aminds/am_timing.h \
    src/machine/am_timing.c include/aminds/am_machine.h \
    src/machine/am_machine.c include/aminds/am_status.h \
    src/hal/ src/bootstrap/ releases/R0327_CPU_Instruction_Timing_Move/ \
    docs/adr/ tests/machine/test_cpu_timing_move.c \
    tests/machine/test_cpu_timing_exposure.c
(empty)
```

Confirmed empty, including `include/aminds/am_cpu.h`.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope change observed, not acted on

`.claude/settings.json` and `CLAUDE.md` were found modified on disk
during this Gate — a versioned, repository-wide model-pin mechanism for
the Machine Timing design phase, made by another process outside this
Release's scope. Not reverted, not bundled into this Release's commits.
See `docs/README.md` for the full disclosure.

## Result

**PASS.** 77 of the 78 ADD.B/W/L and ADDA.W/L dispatch rows (the 78th,
`ADD.W (An),Dn`, already done at R0326) now publish real, triple-
verified `EXACT` timing data, including correct handling of Table
8-4's Long-size register-direct/immediate bump. Bare-Metal Target
Validation is Not Applicable (see `target/NOT_APPLICABLE.md`).
