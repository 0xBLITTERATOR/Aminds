# R0427 — Gate 4 host validation report (Denise playfield)

**Date:** 2026-09-03. **Gate 4 performed by:** the orchestrating session
(Gate Model Policy: Gate 4 on the session's model; the Opus escalation
covered Gates 2 and 3). **Branch reviewed:** `release/r0427-denise-playfield`
at 4a1b244 (Gate 3 by Opus `gate-new-mechanism-implementation`; notes in
`docs/gate3_implementation_notes.md`, specification in
`specs/denise_playfield_implementation.md`). **Host-side only** — no
bare-metal step exists for this release.

## Independent verification

`cmake --build build && cmake --build build --target verify`, re-run by
the orchestrating session from the Gate 3 branch:

| figure | value |
|---|---|
| exit status | 0 |
| `[PASS]` assertions | 27,801 |
| `[FAIL]` assertions | 0 |
| new suite `test_denise_playfield` | 154 checks, twelve groups (one per ADR-0037 D8 obligation) |
| `check_denise_structure.sh` | 7 checks (each mutation-tested by Gate 3) |
| `check_blitter_structure.sh` | untouched, green |
| `sizeof(am_machine_t)` | 1,311,496 → 1,317,112 (the D1 growth, 5,616 bytes) |

Identical to the Gate 3 report's figures.

## D8 obligations, checked against the suite

1. The three chapter-3 listings run as real 68000 programs on the model
   (no instruction missing; the printed `BRA ....` ellipses → `RTS`;
   `hw_examples.i` symbols sourced from node0060/node0170): lores lines
   44–243 stripes, hires by the D8 formula over the 84-byte blocks, HAM
   against an independent F-DN11 generator — group 1.
2–10. Figure 3-4's four pixels; dual playfield tables and PF2PRI;
   HAM's four codes and the hold across the border; EHB; Figure 3-24's
   two scroll positions in both resolutions; window and border; the
   F-DN7 first-pixel positions and the CPU-write offset; a mid-line
   COLOR change by Copper MOVE; the no-data cases incl. the sixteenth
   lores pixel and hires BPU = 6 with CPU-written planes 5/6 — groups
   2–10.
11. Invariance: every pre-R0427 suite green; the five named witness
   sites changed as claim corrections (verified by diff: the four
   `$180`/`$0180` probes moved to `$DFF1F6`/`$01F6`, the BPLCON1/2
   assertion turned positive) plus the sixth site of departure D-1
   (`test_timing_master_clock.c`, memcmp over the pre-R0427 prefix and
   `den_units` == 880); `den_units` == 80 after reset; first line 904;
   NTSC 912/908 phase — group 11.
12. Structural: `den_tick` after `spr_tick`, before `blt_tick`
   (am_chipset.c 6976 / 7019 / 7062); `den_load` at exactly two sites
   (1314, 3430); reset lines; COLOR mask; the `den_units` guard —
   `check_denise_structure.sh`.

## Bounds audit (Manifest §6.5)

- Files touched (diff --stat): CMakeLists.txt, ADR-0025/0026
  annotations, am_chipset.h/.c, main.c/mmu.h (the static assertion),
  the new suite and check, the five witness suites, and
  `test_timing_master_clock.c` (departure D-1). `am_bus.c`,
  `am_memory.c`, the CPU, the timing, `am_machine.c`: untouched.
- D-1 accepted as a rule-14 departure, annotated in ADR-0037 D8: the
  sentence the old assertion made ("the per-CCK hook is a genuine
  no-op") is false for every machine from R0427, by §19.3's own
  requirement; the split keeps the pre-R0427 invariant intact and adds
  a positive check.
- R-1–R-4 (field spelling, the bound as a guard, array resets as loops,
  mode bits hoisted per colour clock) annotated at their decisions; none
  changes behaviour.

## Verdict

**Gate 4 PASSED.** Ready for merge and Gate 5 freeze.
