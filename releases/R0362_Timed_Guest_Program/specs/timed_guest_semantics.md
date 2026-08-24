# R0362 — Technical Specification: the Timed Guest

## 1. The guest (tests/execution/rulez.c)

- Loop written for `ITERATIONS_DECLARED = 60`, with an explicit early
  exit at `STOP_AT = 20`. Both constants are visible in the source so
  the "sixty, stopping at twenty" structure is readable, not implied.
- Each iteration prints `"Amind Rulez!!\n"` through the R0359 TRAP #15
  hostcall, then delays — except the twentieth, which breaks before
  delaying so the guest halts promptly.
- Twenty lines, nineteen intervals, then `STOP #$2700` via crt0.
- Delay: `DELAY_ITERATIONS = 708276` iterations of `SUBQ.L #1,Dn` /
  `BNE`, calibrated by measurement (Release Document §3).

## 2. The harness (tests/execution/am68k_timed_check.c)

Boots through R0357's historical sequence exactly as R0359's runner
does, services the hostcall by watching for the stub at $000FFC, and
reads `timing.cck` at each newline. A validation tool outside the
machine model (§15.7): it adds nothing to the model and the guest
cannot tell it is there.

Fatal checks:
1. exactly 20 lines, each exactly `"Amind Rulez!!\n"`;
2. every interval within `TARGET_CCK / 10000` of 7,093,790 colour
   clocks — one part in ten thousand, far wider than the measured
   worst error of 8 CCK, narrow enough that a broken delay could not
   pass;
3. the guest halts through STOP rather than exhausting the step cap.

Reported but never asserted: the ratio between modelled Amiga time and
host wall-clock time, which is a property of the host.

## 3. Build and run

`cmake --build build --target timed68k`. Defined only when the m68k
cross toolchain is found, like `execution68k`. Not part of `verify`.

## 4. Zero-diff

Expected non-empty: `tests/execution/rulez.c` (new),
`tests/execution/am68k_timed_check.c` (new), `CMakeLists.txt`, this
release folder. Zero-diff: the entire machine model, every test suite,
every other release folder.
