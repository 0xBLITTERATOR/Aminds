# R0351 — Host-Side Validation Report

**Platform:** Debian ARM64 · **Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)
**Model in force:** Opus (Francesco's CLI choice — recorded deviation
from rule 11's Sonnet default).

## Build

```
$ rm -rf build_gate4_r0351
$ cmake -S . -B build_gate4_r0351 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0351 --target verify
```

**0 `warning:` lines, 0 `error:` lines.**

## Pre-rewrite run — the predicted failure, observed

```
[FAIL] *** a not-yet-attached form reads UNAVAILABLE 0(0/0) ...
[FAIL] *** an un-attached form whose execution ended in a centrally-published
       exception entry still reads UNAVAILABLE ...
```

The last placeholder had just been attached. Unlike every previous hop
there was no successor to move to, so the four call sites were rewritten
(Release Document Section 3) and Gate 4 re-run.

## Final run

- **0 `[FAIL]` lines.**
- **23,523 `[PASS]` lines.**
- **116 suite "ALL CHECKS PASSED" banners.**

23,426 (R0350 baseline) + 97 new = 23,523.

## The formulas at their documented worst cases

```
[PASS] mulu.w dn src=0xFFFF (n=16) publishes EXACT 70(1/0)
[PASS] muls.w dn src=0x5555 (n=16) publishes EXACT 70(1/0)
[PASS] mulu.w dn src=0x5555 (n=8)  publishes EXACT 54(1/0)
[PASS] muls.w dn src=0xFFFF (n=1)  publishes EXACT 40(1/0)
```

Two different counting rules, each reaching exactly the printed starred
maximum of 70 at its own worst case — and giving different answers on
each other's worst case, which is what proves they are distinct rules
rather than an accident of arithmetic.

## The rollout's last two assertions

```
[PASS] *** the campaign's last placeholder now publishes EXACT 42(2/0) - Table 8-4's own
       documented MULU formula 38+2n evaluated at n=0 for a zero source, composed with
       Table 8-1's (An) word EA time. No dispatch row reads UNAVAILABLE any more
[PASS] *** an execution consumed by an Address Error publishes the ENTRY's own cost,
       CONVENTION 50(4/7) - convention X-C2, not the instruction's own figure
```

## Coverage

**1164 of 1164 dispatch rows publish.** No row reads `UNAVAILABLE`.

## Zero-Diff Confirmation

Confirmed empty across the usual list, `include/aminds/am_cpu.h`
included — as it has been at every one of the twenty-five data batches.
`test_cpu_timing_exposure.c` and `test_cpu_timing_access_count.c` are
non-empty: the disclosed rewrites.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328–R0350's own Gate 4.

## Result

**PASS. The instruction-timing data rollout is complete.** Bare-Metal
Target Validation is Not Applicable.
