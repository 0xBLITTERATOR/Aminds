# R0554 Gate 5 — the freeze (2026-11-08)

**Why it freezes.**
- ADR-0058 Amendment A4 is RATIFIED.
- Gate 3: the full verify passed at `bf12f242`.
- Gate 4 is met:
  - his reading of the three variants;
  - at the one sitting with R0553: firmware of 6 October, "SI"; as sharp as C, "SI"; no stutter, flashes or lag, "NO"; the acceptance titles as usual, the tearing gone, "SI";
  - R-PROBE-FWREV read: the probe is identical to R0534's, so it does not trigger;
  - R-PA-1080-LOG closed: 672 x 512 granted, the flip anchored at 19,999 us, no WARNING, the flip counters of the same order as at 720p50.

**No code changed, and the kernel is unchanged by R0554:** the shipped kernel is R0553's.

**Merged to `main`** with `--no-ff` from `r0554-gate0`, after R0553's merge. The Concurrent Release Protocol serializes the integration. The two releases share no file but the state file, and its conflicts are resolved row by row. An integration verify on `main` follows the merge (`gate5_integration_verify` in the state file).

**The delivery directory.** `config.txt` (R0554's shipped file, byte-identical to `src/hal/rpi4/config.txt`) sits beside `kernel8-r0553-shipped.img`. Removed: the trial variants (A, B, C and the three optional `scaling_kernel` values), `config-r0554.txt` (now `config.txt`) and `LEGGIMI-config.txt`, all reproducible from this release's text. The optional trial of other values was not run; R-SCALEK-UNSRC covers the option.

**Register:**
- R-PA-720P: closed as superseded.
- R-PA-1080-LOG: closed (Gate 4).
- R-PROBE-FWREV: read 2026-11-08, did not trigger; its trigger is retained.
- R-SCALEK-UNSRC and R-PA-INT2: open, as A4.6 states.
