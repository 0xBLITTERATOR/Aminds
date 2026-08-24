# R0369 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro), GCC, CMake. **Date:** 2026-08-25.
**Build configuration:** `verify` runs Debug; Release built and run
separately (R0364's lesson).

## V-1 — Full suite with MCL68 included

`cmake --build build --target verify` — **exit 0, 25,415 PASS, zero
FAIL.**

## V-2 — Release configuration

`test_mcl68_suite` builds and runs clean in Release, **zero warnings**.

## V-3 — The instrument's own report

```
  loaded .../Test_Suite.bin: 0x000000..0x00F027 (61480 bytes)
  booted at pc=0x000400 ssp=0x0003F0

  assertion failed: ABCD: after ABCD_NO_C2
    at pc=0x002D86 (opcode 0x66FE), after 334880 instructions
    d4=00005AFC d5=001C4E44

  frontier: 334880 instructions executed (the recorded frontier is 334880)
  [PASS] the recorded frontier held - no regression
```

`d4` — the suite's cumulative ABCD carry count — is **exactly** the
`$5AFC` it expects. `d5`, the cumulative sum of results, is `$1C4E44`
against an expected `$1C9A34`. The failure is therefore specific: carry
generation is right, some result values are not.

## V-4 — Boundary checks

- `git diff` on `src/` and `include/`: empty.
- No file under `src/` references the harness, the flat memory, or the
  suite.
- `test_mcl68_suite` and the memfault harness share no binary.

## What this validates

That the instrument is installed, runs from a clean checkout, names its
findings, and will fail the build if the CPU ever regresses behind the
recorded frontier.

It does **not** validate the CPU as correct — the suite does not yet
pass, and the runner says so on every run rather than reporting a
misleading green.
