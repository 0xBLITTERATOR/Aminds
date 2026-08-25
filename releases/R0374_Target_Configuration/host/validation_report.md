# R0374 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — Cross toolchain (§2.1 gate)

Present at the hardcoded path. GCC 15.2.1 20251203, binutils 2.45.1,
Arm GNU Toolchain 15.2.Rel1. No `aarch64-none-elf-*` on `PATH`.

## V-2 — The bare-metal image builds

`cmake --build build-rpi4` — exit 0. `kernel8.img` is **386,219 bytes**
with the whole machine model linked in. One linker warning, recorded in
the release document §8 and not silenced.

## V-3 — Image checks: 14 of 14 PASS

Entry `0x80000`; no FP/SIMD; image size sane; `.bss` 1,453,592 bytes
with both bounds 8-byte aligned; `_stack_top` above `__bss_end` and
inside RAM; **zero undefined symbols**; `memset`, `memcpy` and
`snprintf` each resolving locally; and neither `memset` nor `memcpy`
calling itself.

## V-4 — §7 zero-diff, literal

`git diff` on `src/machine/` and `include/aminds/`: **empty**.
`git status --porcelain` on both: **empty**.

## V-5 — Host floor held

`verify`: **25,446 PASS, zero FAIL.** Release configuration: clean, zero
warnings. MCL68: `ALL_DONE` at 1,611,724 instructions.

## V-6 — The freestanding snprintf, compared against glibc

Compiled under renamed symbols and run on the host against the exact
format string `am_cpu_dump_state` uses:

- 20,000 random CPU states: **0 mismatches**, byte-identical output and
  identical return values.
- Buffer sizes 0 through 80: **0 mismatches**, including the return
  value being the length that *would* have been written, which is what
  `am_cpu_dump_state`'s own truncation check depends on.
- An unsupported directive returns **−1** and emits `<?fmt>`.

## V-7 — What this did NOT validate, and what did

Nothing in this host report executed a single instruction on Raspberry
Pi 4 hardware. That step was Francesco's alone.

**He performed it on 25/08/2026 and it PASSED** — see
`../target/validation_report.md`. Every host prediction above was borne
out on the board, including the firmware entry exception level, which
this release deliberately reported rather than assumed: it is **EL2**.
