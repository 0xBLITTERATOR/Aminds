# R0327 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)

Every figure below was produced by the orchestrating session re-running
the configure, build and suites itself, in a clean out-of-tree build
directory (`build_gate4_r0327`, removed after use), not copied from an
implementation agent's report — this Release was implemented directly
by the orchestrating session (an ordinary, proven-pattern data batch,
per the Gate Model Policy's own Sonnet default), so this is a
second, independent verification pass rather than a first one.

## Build

```
$ rm -rf build_gate4_r0327
$ cmake -S . -B build_gate4_r0327 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0327 --target verify             # rc 0
```

Clean configure and build from scratch: **0 `warning:` lines, 0
`error:` lines**, under the `-Wall -Wextra -Werror` configuration
established in R0001.

## Full Regression

- **19,602 `[PASS]`, 0 `[FAIL]`.**
- **92 suite "ALL CHECKS PASSED" banners.**
- `rc 0`.

**19,408 (R0326's own baseline) + 194 new checks = 19,602.** The 194 is
152 (`test_cpu_timing_move`, 76 forms × 2 checks) plus 42
(`test_match_rows_b1`, 21 forms × 2 checks) — matching the Release
Document's Section 9 exactly.

Both new/extended suites passed on their first run: **no test-authoring
bug was found or corrected** in either. The one change to a frozen test
(`test_cpu_timing_exposure.c`'s example-form swap) was necessary and is
fully disclosed (Release Document Section 4; `specs/validation_strategy.md`).

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_cpu.h include/aminds/am_memory.h \
    src/machine/am_memory.c include/aminds/am_chipset.h \
    src/machine/am_chipset.c include/aminds/am_timing.h \
    src/machine/am_timing.c include/aminds/am_machine.h \
    src/machine/am_machine.c include/aminds/am_status.h \
    src/hal/ src/bootstrap/
(empty)
```

Confirmed empty, including `include/aminds/am_cpu.h` — this batch adds
no field, no type, no declaration; only `am_cpu.c`'s existing constants,
handlers and dispatch table gain content.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Double-entry verification, re-confirmed

The two independently-derived transcriptions of Tables 8-2/8-3 (a
hand-typed dictionary and a separate regex parse of the same markdown
source) were diffed against each other before either was used to
generate code: **zero disagreements across all 76 rows.** Re-verified
at Gate 4 by re-running the same diff.

## Access-count cross-check, re-confirmed

All 21 representative forms in `test_match_rows_b1` report `expect_match`
— actual bus cycles equal the published documented counts, for every
addressing-mode family this batch attached. No divergence found for any
MOVE/MOVEA form (`specs/accuracy_classification.md`).

## Result

**PASS.** 76 of the 76 MOVE.B/W/L and MOVEA.W/L dispatch rows R0326
left un-attached now publish real, double-entry-verified `EXACT` timing
data. Bare-Metal Target Validation is Not Applicable (see
`target/NOT_APPLICABLE.md`): nothing is wired, `include/aminds/am_cpu.h`
and every other subsystem are at zero diff, and the published values
have no effect on the machine's timeline until ADR-0015 charges them.
