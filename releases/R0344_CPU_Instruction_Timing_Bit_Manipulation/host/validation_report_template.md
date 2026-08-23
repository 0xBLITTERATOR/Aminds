# R0344 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)
**Model in force:** Opus (set by Francesco at the CLI — a recorded
deviation from rule 11's Sonnet default, his choice, not a
self-escalation).

Every figure below was produced by the orchestrating session re-running
the configure, build and suites itself, in a clean out-of-tree build
directory (`build_gate4_r0344`, removed after use).

## Build

```
$ rm -rf build_gate4_r0344
$ cmake -S . -B build_gate4_r0344 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0344 --target verify             # rc 0
```

Clean configure and build from scratch: **0 `warning:` lines, 0
`error:` lines**.

## First-run results — no correction needed

Both suites passed on their first run: 136/136 and 136/136.

- **0 `[FAIL]` lines.**
- **22,555 `[PASS]` lines.**
- **109 suite "ALL CHECKS PASSED" banners.**

22,283 (R0343 baseline) + 272 new (136 + 136) = 22,555.

## The classification boundary, as actually printed

```
[PASS] bchg dn_dn   publishes MAXIMUM 8(1/0)
[PASS] bchg imm_dn  publishes MAXIMUM 12(2/0)
[PASS] bclr dn_dn   publishes MAXIMUM 10(1/0)
[PASS] bclr imm_dn  publishes MAXIMUM 14(2/0)
[PASS] bset dn_dn   publishes MAXIMUM 8(1/0)
[PASS] bset imm_dn  publishes MAXIMUM 12(2/0)
[PASS] btst dn_dn   publishes EXACT 6(1/0)
[PASS] btst imm_dn  publishes EXACT 10(2/0)
```

These eight lines are the whole point of the Release. Six starred cells
publish `MAXIMUM`; the two structurally adjacent BTST cells, which the
printed table leaves unstarred, publish `EXACT`. A numbers-only
assertion would have passed either way.

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_cpu.h ... (full machine header/source set,
    src/hal/, src/bootstrap/, releases/, docs/adr/,
    tests/machine/test_cpu_timing_exposure.c, and every prior
    tests/machine/test_cpu_timing_*.c suite)
(empty)
```

Confirmed empty, including `include/aminds/am_cpu.h` **and
`test_cpu_timing_exposure.c`** — no placeholder swap was due this
Release, and the zero diff is the evidence rather than the assumption.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328–R0343's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 68 Table 8-8 rows publish real timing data — 62 `EXACT`,
6 `MAXIMUM` — and **Table 8-8 is closed**. Bare-Metal Target Validation
is Not Applicable (see `target/NOT_APPLICABLE.md`).
