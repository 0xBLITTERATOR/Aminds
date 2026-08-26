# R0398 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

## V-1 — Full suite

`verify`: **zero FAIL.**

## V-2 — The three findings, verified independently before applying them

Not taken on the review's word:

| finding | check | result |
|---|---|---|
| F-3, wrong size | compiled `sizeof(am_machine_t)` | **1,310,928**; both HAL comments said 1,310,912 |
| F-4, dangling reference | read `am_timing.h:42-43` | present |
| F-1, `name` unread | grepped `src/ include/ tests/ tools/` | **0 readers** |

## V-3 — The mutant, killed and confirmed

Re-introduced M4 (profile recorded before the last fallible step):
**1 FAIL**, on exactly the assertion written for it. Source restored:
**0 FAIL**. A test that is not shown to fail against the defect it
targets is not evidence.

## V-4 — Bare-metal target build

`cmake -B build-rpi4 -S src/hal/rpi4` with the Arm GNU 15.2
`aarch64-none-elf` toolchain: **`kernel8.img` produced**, no new
warnings (the pre-existing RWX LOAD segment warning is unchanged).

Both new `_Static_assert`s hold on the target toolchain, so
`am_machine_t` is the same size on host and target.

Note: configuring the *root* CMake project with the cross toolchain
fails to link `amcheck`, a host bootstrap tool that needs libc. That is
pre-existing and unrelated — the HAL has its own independent build
directory by ADR-0008's design, and that is the one that produces the
image.

## V-5 — What is NOT validated here

Nothing ran on hardware. **Bare-Metal Target Validation on physical
Raspberry Pi 4 hardware is performed by Francesco alone.**
