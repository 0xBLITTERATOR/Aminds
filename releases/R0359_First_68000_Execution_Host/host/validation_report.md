# R0359 — Host-Side Validation Report

Date: 2026-08-24 · Host: Debian trixie ARM64, GCC 14 (host),
m68k-linux-gnu-gcc 14.2.0 + binutils 2.44 (user-space install)

- Guest builds: both images built from source by the execution68k
  target, zero warnings under -m68000 -ffreestanding -nostdlib
  -Wall -Wextra.
- Static decode audit (pre-execution): 0 undecoded instructions in
  both binaries against the 1,176-row dispatch table (46 across 23
  opcodes before R0360; the binaries were not rebuilt in between).
- Program 1: stdout "AMINDS 68000 OK" - byte-identical to
  golden_smoke.txt. 85 steps, 757 CCK.
- Program 2: 11/11 PASS - byte-identical to golden_suite.txt.
  224,517 steps, 1,026,552 CCK.
- Regression: cmake --build build --target verify PASS, 118/118
  suites, zero warnings.
