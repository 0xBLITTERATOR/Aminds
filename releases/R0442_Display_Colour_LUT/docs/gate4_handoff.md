# R0442 (colour LUT) — Gate 4 complete; target-session hand-off

**Branch:** `release/r0442-display-colour-lut` (Gate 3/4 committed; pushed).
**Status:** implemented, verify + cross build green, host oracle enrolled in
`verify`; **awaiting Francesco's one target boot** (the only step the session
never performs — §34.5).

## What was built (ADR-0050, spec `specs/colour_lut.md`)

- `src/hal/rpi4/am_fb_rpi4.c`: `static uint32_t g_xrgb_lut[4096]` (16 KB BSS,
  no heap), filled once in `am_fb_rpi4_init` from `expand_12_to_xrgb8888`
  (kept as generator + host oracle); `fb_on_line`'s inner loop is now
  `*px = g_xrgb_lut[line->colour[x] & 0x0FFFu]` — one L1-cached indexed load
  replacing the ~10-op inline conversion. Output byte-identical.
- `src/hal/rpi4/main.c`: the R-PO stage adds `lut_on_line` (a twin of
  `efficient_on_line`, differing ONLY in table-lookup vs arithmetic, same
  non-volatile store discipline) and prints `+lut` / `+lut+audio` beside
  `+fbeff`, with D4's validity gate, D3's ship rule and D5's RTF-3 rule. The
  eight-band coherency stage renders through the real shipped sink.
- Host oracle `tests/host/test_colour_lut.c`: `#include`s the driver, asserts
  the masked table index reproduces the inline conversion over the whole
  `uint16` domain (65536/65536) + five sample colours; wired into `verify`.

## Gate 4 evidence (host)

- `cmake --build build --target verify` — **green**; `test_colour_lut` (ctest
  #108) passes; demonstrated clean under `-Wall -Wextra -Werror` (Gate 2
  B1-b: the first executed host test over an `src/hal/rpi4` TU).
- Cross build (`aarch64-none-elf`, `src/hal/rpi4`) — **green**;
  `tools/check_rpi4_boot_image.sh` all PASS (entry 0x80000, no FP/SIMD, size
  sane, bss aligned, no undefined symbols, frozen guest hash intact).
- **Kernel image:** `kernel8.img` **516,872 bytes**, sha256
  `5d355a1d3e085ca68a1bcd6a3a6d33f4f1e2db1153a3de2720c616bdcecb91c7`.
- Diff is exactly `am_fb_rpi4.c` + `main.c` + `CMakeLists.txt` + the release
  folder; no `src/machine/` or `include/aminds/`; `sizeof(am_machine_t)`
  unchanged (the tables are HAL BSS, guarded by verify's `_Static_assert`).

## What Francesco does (one boot, the branch's shipped image)

1. Build/flash from `release/r0442-display-colour-lut` (config.txt unchanged;
   force_turbo=1, heatsink — the reference config).
2. **The eight bands:** they must look **identical to before** (byte-identical
   output — this is a *coherency* check, not a colour re-verify). A wrong
   colour would mean the table/draw wiring is broken.
3. **The R-PO stage** prints (send the full UART capture + a band photo):
   - `none` ×N (the validity control),
   - `+fbeff` (inline oracle), `+lut`, `+lut+audio`,
   - the temp/throttle line each step.

## Gate 5 reads (after the capture)

- **Validity (D4):** the `none` controls flat within ±1 of each other AND
  `throttled=0x0` throughout — else the block is void, re-run. **No absolute
  floor** (the R0441 fix): every reading is a same-image delta.
- **The lever (the finding):** `+lut` vs `+fbeff`, same image. `+lut`
  meaningfully better → the conversion arithmetic WAS the residual (LUT
  recovered it). `+lut` ≈ `+fbeff` → the conversion arithmetic is NOT the
  residual (refuted) → dirty-line skipping opens (D6).
- **Ship (D3):** ships iff bands coherent AND `+lut` ≥ `+fbeff` (not a
  regression). A pure byte-identical improvement is kept regardless of size.
- **RTF-3 (D5):** read `+lut+audio` — ≥ 1.25× closes; 1.24–1.25× Francesco's
  margin; below opens the next lever.
