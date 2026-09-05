# R0435 (RTF-2, the build reserve) — Gate 4 validation report

**Date:** 2026-09-05. **Change:** `src/hal/rpi4/CMakeLists.txt` (the
bare-metal flags `-O2` → `-O3 -mcpu=cortex-a72 -flto`) and
`tools/check_rpi4_boot_image.sh` (the three symbol checks re-based for
LTO inlining); `src/hal/rpi4/guest.c`'s configuration string corrected.
No `src/machine/` change (`git diff --stat main -- src/machine include/aminds`
is empty).

## Host verify (src/machine untouched)

```
cmake --build build --target verify
exit 0
28,567 [PASS]   0 [FAIL]
```

Unchanged from before R0435 (the host build keeps its own flags; RTF-2
touches only the HAL image and one HAL check script).

## The reserve cross build — 14 / 14 with the re-based checks

```
cmake -S src/hal/rpi4 -B build-rpi4 -DCMAKE_TOOLCHAIN_FILE=...
cmake --build build-rpi4                 (-O3 -mcpu=cortex-a72 -flto, -Werror clean)
cmake --build build-rpi4 --target verify -> 14 [PASS] / 0 [FAIL]
```

`kernel8.img` 502,872 bytes (sha256 50897e56ce6a1199…). The three
LTO-affected checks now read: "memset/memcpy/snprintf inlined away under
LTO (no undefined reference remains)" — the guarantee is carried by the
preceding "the linked image has no undefined symbols at all", which
still fails on a genuinely unresolved reference. The FP/SIMD check
passes (`-mgeneral-regs-only` holds under `-O3 -mcpu`), and the frozen
guest hash check passes (the image embeds the byte-identical R0375
guest).

## Bare-Metal Target Validation — Francesco's own captures (the R0375 method)

The reserve flags were target-validated during the Real-Time Fidelity
Research, on the reference Raspberry Pi 4, by Francesco:

| image (reserve flags) | guest | wall clock | speed | golden |
|---|---|---|---|---|
| GATED_O3_MCPU_LTO (session 3) | idle (R0362) | 17.972 s | 2.11× | R0375 PASS |
| BUSY_O3_MCPU_LTO (session 5) | busy | 29.126 s | **1.30×** | byte-identical to `busy68k.golden` |

Both run to completion, twenty lines, `*** R0375 PASS ***`;
bit-exactness held. The busy figure, 1.30×, is above the 1.0× floor and
the 1.25× declared criterion, and is RTF-2's exit figure — **met and
measured before the release opened.** No new bare-metal session is
required for R0435.

## §30.11 reproducibility record

- Toolchain: `aarch64-none-elf-gcc` 15.2 (the R0374 toolchain).
- Flags: `-O3 -mcpu=cortex-a72 -flto`, added to compile and link.
- Platform binding: `-mcpu=cortex-a72` binds the image to the Pi 4's
  A72. A Pi 5 (Cortex-A76) or any other ARM64 platform the Roadmap may
  later open needs its own `-mcpu`; this is Roadmap §12's platform
  boundary made explicit in the build.
- The one-shot reserve (Roadmap v1.4) is hereby SPENT; Platform Output
  and any further margin work proceed without it (the RTF-3-closure
  condition, `attribution.md` §12, stands).

## Verdict

**Gate 4 PASS.** The release proceeds to Gate 5 freeze.
