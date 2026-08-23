# R0326 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)

Every figure below was produced by the orchestrating session re-running
the configure, build and suites **itself, in a clean out-of-tree build
directory** (`build_gate4_r0326`), not copied from the Gate 3 agent's
report — this project's standing "verify before assuming" discipline for
a Release that touches the CPU.

## Build

```
$ rm -rf build_gate4_r0326
$ cmake -S . -B build_gate4_r0326 -DCMAKE_BUILD_TYPE=Debug     # rc 0
$ cmake --build build_gate4_r0326 --target verify              # rc 0
```

Clean configure and build from scratch: **0 `warning:` lines, 0 `error:`
lines**, under the `-Wall -Wextra -Werror` configuration established in
R0001. `-Wextra`'s missing-field-initializers is what makes the
1,165-row `publishes_timing` edit compiler-enforced complete.

## Full Regression

- **19,408 `[PASS]`, 0 `[FAIL]`.**
- **91 suite "ALL CHECKS PASSED" banners.**
- `rc 0`.

**19,408 − 112 = 19,296** — byte-identical to R0325's Gate 4 figure, so
no pre-existing suite's check count moved. The 112 are this Release's own
(`test_cpu_timing_exposure` 86 in 25 functions; `test_cpu_timing_access_count`
26 in 5). Both passed on their first run: **no test-authoring bug was
found or corrected**, and no repeat of R0325's CMake `-E echo`
parenthesis bug (both new echo strings are parenthesis-free by
construction).

**Suite-count convention** (as R0325 settled it): **90 test executables +
2 scripts**; the banner count is 91 because `verify_repository.sh` prints
one and `check_no_dynamic_allocation.sh` prints a differently-shaped
`=== Checking … ===` line. Stated so a future reader reconciles rather
than re-derives.

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_memory.h src/machine/am_memory.c \
    include/aminds/am_chipset.h src/machine/am_chipset.c \
    include/aminds/am_timing.h src/machine/am_timing.c \
    include/aminds/am_machine.h src/machine/am_machine.c \
    include/aminds/am_status.h src/hal/ src/bootstrap/ tests/ docs/ releases/
(empty)
```

Confirmed empty. Only `CMakeLists.txt`, `include/aminds/am_cpu.h` and
`src/machine/am_cpu.c` are modified; the two new suites are the only new
files. Every pre-existing test file — `test_machine_skeleton.c`
included — plus `tests/README.md` and both `.sh` scripts (Gate 2 Rec5)
are untouched. R0325's clock, the Machine coordinator and the HAL are
all at zero diff: **this Release wires nothing** (ADR-0006 posture
intact).

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Contract checks specific to this Release

- **Frozen exception suites unmoved:** `test_cpu_interrupt` 73/0,
  `test_cpu_exception` 52/0, `test_cpu_trap` 20/0, `test_machine_skeleton`
  22/0 — the same counts as before this Release. ADR-0012's
  mask-update invariant is byte-for-byte intact and
  `am_cpu_request_autovector_interrupt` is unmodified (vectors 24–31
  publish nothing, pending H-6).
- **The `--wrap` cross-check is self-validating:** the harness asserts
  that one `am_memory_read32` counts as **two** word bus cycles before
  it judges any form — ADR-0013 Decision 3(a) made executable. All
  fifteen measured expected-actual rows matched, each exception row
  naming its X-P/X-C identifier.
- **Independent transcription agreed with the specification.** The Gate 3
  agent transcribed every figure from F-10's tables before reading the
  implementation constants and re-traced all fifteen expected-actual rows
  from the handler code: **no disagreement, no specification defect.**
  The double-entry defence did its job — it was a real check, not a
  formality, and it passed.

## One judgment call, accepted with precedent

Gate 3 implemented the shared Table 8-1 mechanism (a named cell constant
plus base+EA composition at publication) but transcribed **only the one
cell R0326 exercises**, `(An)` at Byte/Word, deferring the other
twenty-one to the batches that need them — and flagged it as the one
place the specification admits a stricter reading.

**Accepted at Gate 4.** This is not a shortcut but the codebase's own
established discipline: `AM_CPU_SR_X` was deliberately left undefined
through R0003–R0009 for exactly this reason, and `am_cpu.h` still records
why — "Manifest Sec 4.6 — avoid speculative constants ahead of need: no
instruction decoded in those Releases read or wrote it." Twenty-one
unexercised constants would be data in the machine ahead of the Release
that needs it, with no test able to catch a plausible-but-wrong value
until that Release arrives; each batch's own independent transcription
catches a wrong EA cell at its point of use. The *mechanism* R1 asked for
— composition against a shared table rather than a pre-added cell — is
implemented and proven by `ADD.W (An),Dn`.

## Result

**PASS.** The CPU now exposes the documented `n(r/w)` of its most recent
execution as machine-readable state, for ten proof-set forms spanning
every structural class the campaign will meet — fixed cell, matrix cell,
32-bit split, "+EA" composition, dynamic branch, formula, tabulated
maximum, both numbered conventions, and central exception entries — with
every other form honestly `UNAVAILABLE` rather than stale or invented.
Bare-Metal Target Validation is Not Applicable (see
`target/NOT_APPLICABLE.md`): nothing is wired, `src/hal/**` is at zero
diff, and the published values have no effect on the machine's timeline
until ADR-0015 charges them.
