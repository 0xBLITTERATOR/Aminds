# R0349 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)
**Model in force:** Opus (Francesco's CLI choice — a recorded deviation
from rule 11's Sonnet default).

Produced by the orchestrating session re-running configure, build and
suites itself, in a clean out-of-tree directory (`build_gate4_r0349`,
removed after use).

## Build

```
$ rm -rf build_gate4_r0349
$ cmake -S . -B build_gate4_r0349 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0349 --target verify
```

**0 `warning:` lines, 0 `error:` lines.**

## Two failures found and corrected before the clean run

**TRAPV.** First run:

```
[FAIL] trapv publishes EXACT 4(1/0)
```

The publish had landed on the trap path. Table 8-12's TRAPV row is the
**no-trap** cost; the trap case is Table 8-14's own entry, published
centrally. Moved into the V-clear branch, trap path left unpublished.

**CHK.** Second run:

```
[FAIL] *** cpu state is completely unchanged, INCLUDING sr - the tentative N update
       handle_chk_w applies before calling am_cpu_raise_exception is correctly rolled
       back on failure
```

A **frozen R0326-era test**, comparing the whole `am_cpu_t` byte for
byte on CHK's failure path. Publishing before the shared helper's tail
call wrote `last_instruction_timing`, which is part of that struct, and
broke the invariant. `chk_check_bounds` now takes the timing cell and
publishes only on its in-bounds branch — nothing on the trap path
(central publisher owns it), nothing on the failure path.

Both were caught by tests rather than inspection. The CHK one is the
second time in this campaign a frozen whole-struct comparison has
caught a publication-placement mistake.

## Final run

- **0 `[FAIL]` lines.**
- **23,410 `[PASS]` lines.**
- **114 suite "ALL CHECKS PASSED" banners.**

23,181 (R0348 baseline) + 229 new (128 + 101) = 23,410.

## X-C5, settled from the code

```
[PASS] rtr publishes CONVENTION 20(5/0)
```

`handle_rtr` really performs 4 word-equivalent reads — exactly what
R0326 argued semantically. The printed 20(2/0) would have the model
exceeding the documented figure by 2, which prefetch cannot produce;
20(5/0) puts RTR on the same −1 footing as RTS 16(4/0) and RTE 20(5/0).

## The asymmetry, explained by measurement

```
[PASS] move_ccr_ai: actual (2/0) equals the published documented (2/0)
[PASS] move_sr_ai:  actual (2/0) ... 1 fewer read cycle(s) than the documented (3/0)
```

MOVE to CCR matches at all 12 modes; MOVE to SR is one higher at all
12. MOVE to SR can change the S and T bits and real hardware refills
the prefetch queue; MOVE to CCR does not. R0326 was right to leave it
unquarantined.

## S-4 / X-P14

```
[PASS] move_sr_dest_ai: actual (1/1) ... 1 fewer read than the documented (2/1).
       Table 8-12 prints MOVE from SR to memory as a read-modify-write, the same shape
       CLR has; this model writes without reading the destination first (S-4), unlike
       handle_clr_* which deliberately does. Writes identical
```

An inconsistency inside this model, recorded rather than repaired —
fixing it is CPU-architecture work.

## ILLEGAL

```
[PASS] ILLEGAL: actual (3/3) is the expected-actual recorded for X-P2 (same central
       entry) - 1 fewer read cycle(s) than the documented (4/3)
```

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_cpu.h ... (full machine header/source set,
    src/hal/, src/bootstrap/, releases/, docs/adr/,
    tests/machine/test_cpu_timing_exposure.c, and every prior
    tests/machine/test_cpu_timing_*.c suite)
(empty)
```

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328–R0348's own Gate 4.

## Result

**PASS.** All 65 rows publish real timing data; **Table 8-12 is closed**
and **R0326 Sec 8.3's quarantine list is fully discharged** — no cell in
the campaign remains withheld. Bare-Metal Target Validation is Not
Applicable.
