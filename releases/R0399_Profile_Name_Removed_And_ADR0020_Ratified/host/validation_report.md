# R0399 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

## V-1 — Full suite

`verify`: **zero FAIL.**

## V-2 — Placement and size after the removal

| | before | after |
|---|---|---|
| `am_machine_profile_a500_pal` | 28 bytes, `R` | **4 bytes, `R`** |
| `am_machine_profile_a500_ntsc` | 28 bytes, `R` | **4 bytes, `R`** |
| `sizeof(am_machine_t)` | 1,310,928 | **1,310,928** (unchanged — pointer, not copy) |

R0398's two static assertions therefore still hold and were not touched.

## V-3 — Bare-metal target

Rebuilt with Arm GNU 15.2 `aarch64-none-elf`: **`kernel8.img`
produced, zero errors.** The assertions hold on the target toolchain
after the struct change.

## V-4 — A review finding retired by the removal

Finding **F-11** (the unexplained bound of 24, and a name of exactly 24
characters compiling clean on the host while not NUL-terminated) is gone
with the array rather than documented.
