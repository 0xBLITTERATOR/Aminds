# R0375 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — The frozen artefact is reproducible

R0362's binary was still in the build tree. A clean rebuild from
`crt0.s` + `rulez.c` + `runtime68k.c` with the recorded flags produced
the **same SHA-256**, `b9137c749f846e73a03ef6f0b3f6f4a2d95e941c4fd8876722dcf8edf03b8ea5`,
547 bytes. Byte-identical, so the concern that R0375 might be testing a
recompiled program does not arise.

## V-2 — The host golden reproduces R0362 exactly

Run in the Release configuration against the now-frozen binary:

```
  line  1 at cck        625 (first line: no interval yet)
  line  2 at cck    7094413  interval 7093788 cck  (-2 from two seconds)
  ...
  line 18 at cck  120594988  interval 7093790 cck  (+0 from two seconds)
  line 20 at cck  134782562  interval 7093786 cck  (-4 from two seconds)

20 lines, 26916013 steps, 134782605 colour clocks = 38.000 s of Amiga time
host wall clock 0.770 s -> this machine runs at 49.381x real Amiga speed
on this host, built optimised, NDEBUG
=== RESULT: ALL CHECKS PASSED ===
```

Every interval matches R0362's published table, including the individual
deviations (−2, −1, −4, −8, … +0 at line 18). Totals match:
**26,916,013 instructions and 134,782,605 colour clocks.**

## V-3 — Image checks: 16 of 16 PASS

R0374's fourteen plus two: `guest_image.h` carries the frozen binary's
hash, and the frozen binary still matches its recorded hash.

## V-4 — §7 zero-diff, literal

`git status --porcelain` on `src/machine/` and `include/aminds/`:
**empty**.

## V-5 — Host floor held

25,446 PASS, zero FAIL.

## V-6 — What this did NOT validate, and what did

Nothing in this host report executed on Raspberry Pi 4 hardware. That
step was Francesco's alone.

**He performed it on 25/08/2026 and the diff against the golden returned
`IDENTICAL`** — see `../target/validation_report.md`. Every colour-clock
figure predicted by V-2 above was reproduced exactly on the board.

Measured there: **5.095 s wall clock, 7.45× real Amiga speed**, generic
timer 54 MHz.
