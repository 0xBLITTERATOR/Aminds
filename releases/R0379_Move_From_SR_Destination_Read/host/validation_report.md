# R0379 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — Full suite

`verify`: **25,446 PASS, zero FAIL.** MCL68: `ALL_DONE` at 1,611,724.

## V-2 — Before and after, R0378's instrument, all 127 families

| | before | after |
|---|---|---|
| SSW defined bits agree | 45,389 (95.8%) | **46,367 (97.8%)** |
| SSW defined bits differ | 2,000 | **1,022** |
| access address differ | 1,694 | 1,694 (untouched) |
| status register differ | 1,047 | 1,047 (untouched) |
| IR / PC / SSW-undefined | 100% differ | 100% differ (out of scope) |

**978 closed**, and the MOVEfromSR family alone now reports its SSW
defined bits at **978 / 978**.

The before-measurement is R0378's own frozen sweep, taken before this
release existed — evidence, not assertion.

## V-3 — Scope, measured not assumed

The corpus's transaction logs, non-faulting memory-destination cases:
MOVE from SR 1118/1118 and Scc 2096/2096 read before writing; CLR
3197/3197 already did; MOVE does not (its 2–3% are same-address source
reads).

## V-4 — Scc

**2500 / 2500 on all five dimensions** against the reference vectors.

## V-5 — What remains, unchanged by this release

The instruction register, the program counter and the eleven undefined
SSW bits diverge in 100% of frames, deliberately and on documentary
grounds (R0378's Gate 0). The access address and status register
divergences are R0382's and R0381's subjects.
