# R0429 — Gate 4 host validation report (Denise collisions)

**Date:** 2026-09-04. **Gate 4 performed by:** the orchestrating session
(Gate Model Policy: Gate 4 on the session's model; Opus covered Gates 2
and 3). **Branch reviewed:** `release/r0429-denise-collisions` at
4570175 (Gate 3 by Opus `gate-new-mechanism-implementation`; notes in
`docs/gate3_implementation_notes.md`; specification in
`specs/denise_collisions_implementation.md`). **Host-side only.**

## Independent verification

`cmake --build build && cmake --build build --target verify`, re-run by
the orchestrating session from the Gate 3 branch:

| figure | value |
|---|---|
| verify target exit status | 0 |
| `[PASS]` assertions | 28,096 |
| `[FAIL]` assertions | 0 |
| new suite `test_denise_collisions` | 95 checks, ten groups (D5 obligations 1–10) |
| `check_denise_structure.sh` | +3 checks |
| `test_denise_playfield` | 154 → 155 (one claim correction split into a negative and a positive check) |
| `sizeof(am_machine_t)` | 1,318,984 → 1,318,992 (4 bytes of payload, 8 by alignment — the compiler's figure, both sites) |

Identical to the Gate 3 report's figures. Gate 3 additionally built and
ran sixteen mutations of the release's rules; all sixteen were caught.

## D5 obligations, checked against the suite

1–3, 5, 7, 8: the continuous rule (incl. node0025's "regardless of the
match values" tested literally), polarity/enable with bracketing clearing
reads, ENSP pairs and attachment (C-CX7), mode independence, the window
gate (C-CX1), hires — groups 1–3, 5, 7, 8.
4: read-and-clear under a CLXCON that makes a playfield absent; the
continuous case re-reads $0001 — group 4.
6: the Copper MOVE to $00E refused by the below-$040 gate; MOVE to $098
lands — group 6.
9: the four claims — the prefix memcmp of `test_timing_master_clock.c`
holds with `den_units` 880; `clxdat` == $0001 after `am_machine_reset`
and after 100 NOP steps; two machines byte-identical after a PAL frame;
only the three named suites edited — group 9.
10: structural — `den_collide` at one site after `den_sprites`, the two
reset lines, `clxdat` written only by `den_collide` and the read-effect
path — `check_denise_structure.sh`.

## Bounds audit (Manifest §6.5)

- Files touched: CMakeLists.txt, ADR annotations (0026, 0028, 0031,
  0032, 0033, 0037, 0038), am_chipset.h/.c, am_memory.c (comments only),
  main.c/mmu.h (the assertion), the new suite and check, the three
  witness suites (`test_denise_playfield.c` two assertions + header,
  `test_denise_sprites.c` one assertion + header, `test_sprite_dma.c` one
  header sentence — verified by diff as claim corrections). `am_bus.c`,
  the CPU, the timing: untouched.
- No departure from D5's bounds. The re-run sweep's count discrepancy
  (D-1), the third false-positive family (D-2) and the residual hits
  (D-3) are annotated in the ADR; R-5 (untimed bracketing reads through
  the read-effect entry point) accepted as the only satisfiable
  rendering of obligation 2's own sentence; R-6 accepted.

## Verdict

**Gate 4 PASSED.** Ready for merge and Gate 5 freeze.
