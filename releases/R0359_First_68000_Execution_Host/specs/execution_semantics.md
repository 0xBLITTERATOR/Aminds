# R0359 — Technical Specification: Host-Side 68000 Execution

Binding on Gate 3. The machine model (src/machine, include/aminds) is
OUT OF SCOPE: zero diffs there.

## 1. Layout (both guests)

Chip RAM only. `link.ld`: `.text` at $001000 (entry first);
`.hoststub` at $000FFC = one RTE (0x4E73); data/bss follow text;
stack top $078000 (SSP, grows down). Boot is R0357's historical
sequence, performed by the runner: `am_memory_load_rom` of the 8-byte
vector image {SSP=$00078000, PC=$00001000}, `am_machine_reset` (cck
ends at 20, overlay on, vectors fetched from the image),
`am_memory_set_overlay(0)`, then the step loop. The guest image is
seeded into chip via the storage sextet (0 CCK) BEFORE reset.

## 2. The micro-ABI

- Guest startup installs vector 47: `*(u32*)$BC = $00000FFC`.
- `TRAP #15`: character in D0.B. The runner, after each
  `am_machine_step`, checks `cpu.pc == $000FFC`; if so it emits
  `(char)(d0 & 0xFF)` on the process stdout and lets the next step
  execute the stub's RTE. $000FFC is reachable ONLY via the vector -
  no guest code jumps there - so pc-equality is a sound detection.
- Exit: `STOP #$2700`; the runner exits 0 when `cpu.stopped != 0`.
- Runner failure paths: a step returning != AM_OK dumps pc, sr, the
  opcode word (read via the storage sextet) and exits 2; a step-count
  cap (100,000,000) guards runaways, exit 3.

## 3. Deliverable files (tests/execution/)

`link.ld`, `crt0.s` (vector install, jsr main, STOP; provides
.hoststub), `smoke.s` (program 1: self-contained asm, prints
"AMINDS 68000 OK\n", STOP), `cpu_test_suite.c` (program 2, the 11
tests below), `runtime68k.c` (__mulsi3/__udivsi3/__divsi3/__umodsi3/
__modsi3, pure shift-add C, no libgcc), `am68k_host_run.c` (the
runner, links aminds_machine), `golden_smoke.txt`,
`golden_suite.txt`.

## 4. The 11 tests and their golden values (computed independently)

| # | Test | Golden |
|---|---|---|
| 1 | factorial iterative 12! | 479001600 |
| 2 | factorial recursive 10! | 3628800 |
| 3 | gcd(1071, 462) | 21 |
| 4 | gcd(240, 46368) | 48 |
| 5 | sieve: primes below 1000 | 168 |
| 6 | sieve: sum of primes below 100 | 1060 |
| 7 | quicksort 16 values: order + weighted checksum sum(v[i]*(i+1)) | 48814 |
| 8 | LCG (a=1664525, c=1013904223, seed=12345), 1000 steps | 0x14E875E1 |
| 9 | Ackermann(3,3) | 61 |
| 10 | 16.16 fixed: 3.5*2.25 == 7.875 AND 7.875/2.25 == 3.5 | 0x0007E000 / 0x00038000 |
| 11 | Bresenham (0,0)->(11,7): 12 points, checksum sum(x*31+y) | 2088 |

Output format (exact, golden-diffed): one line
`TEST nn <name>: PASS` (or `: FAIL got=<hex> want=<hex>`) per test,
then `RESULT: 11/11 PASS`.

## 5. Build & run (recorded invocations)

Cross flags: `-m68000 -ffreestanding -fno-builtin -nostdlib -O2
-fomit-frame-pointer -Wall -Wextra`; link `-T link.ld -nostdlib`;
`objcopy -O binary` produces the loadable images. CMake defines the
targets ONLY when the cross compiler is found (cache var
`M68K_TOOLCHAIN_ROOT`, default `$HOME/m68k-cross/root/usr`); the
existing `verify` target is untouched - the execution check is the
separate custom target `execution68k`, run and its output archived in
this release's host/ evidence. The 68000 disassembly of both final
binaries is reviewed for non-68000 encodings (objdump -m68000).

## 6. Zero-diff for Gate 4

Expected non-empty: `tests/execution/**` (all new), `CMakeLists.txt`
(the guarded block + the new host tool), this release folder.
Zero-diff: EVERYTHING else - src/machine, include/aminds, src/hal,
src/bootstrap, tests/machine, every other release, the state files.
`verify` output byte-identical (118/118).
