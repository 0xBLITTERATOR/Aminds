# R0426 — Gate 4 host validation report (Blitter)

**Date:** 2026-09-03. **Gate 4 performed by:** the orchestrating session
(Gate Model Policy: Gate 4 on the session's model; the Opus escalation
covered Gates 2 and 3). **Branch reviewed:** `release/r0426-blitter`
at 87e69cb (Gate 3 by Opus `gate-new-mechanism-implementation`, notes
in `docs/gate3_implementation_notes.md`). **Host-side only** — no
bare-metal step exists for this release.

## Independent verification

`cmake --build build && cmake --build build --target verify`, re-run
by the orchestrating session from the Gate 3 branch, not taken from the
implementer's report:

| figure | value |
|---|---|
| exit status | 0 |
| `[PASS]` assertions | 27,613 |
| `[FAIL]` assertions | 0 |
| ctest suites | 141 / 141 (140 before R0426 + `test_blitter`) |
| `test_blitter` | 214 checks, 8 groups (decode 31, Table 6-2 9, AREA 26, fill 11, status/interrupts 41, contention 18, the three listings 67, invariance/reset 11) |
| `check_blitter_structure.sh` | 5 structural checks |

Identical to the Gate 3 report's figures.

## D11 obligations, checked against the suite

1. Listings — clearmem (corrected `d1` and as-printed forms), simpleline
   (all eight SUD/AUL/SUL octants, geometry oracle), rotatebits (two
   values of d1, bit 15 − d1): group 7. Listing instructions not decoded
   by the project's CPU are driven as the identical register-write
   sequence from the harness — the bounded D11.1 substitution the notes
   record.
2. Table 6-2, sixteen USE codes CCK by CCK, plus the formula total:
   group 2 (six rows exact, three "- D" flush outliers, C-BL19 tails
   counted).
3. Fill: node0122's four words bit-exact, one multi-word carry chain:
   group 4. Figure 6-4's two forms produce identical rows: group 3.
4. Status: BBUSY probe in the write's CCK and the `btst` compatibility
   idiom, BZERO, BLIT latched AND level-3 IPL presented in the end
   CCK, WAIT/SKIP with BFD both ways, start instant on both paths:
   group 5.
5. Contention: BLTPRI = 1 total denial, BLTPRI = 0 one-in-four, a
   sprite slot delaying the blit by one CCK, display DMA lengthening
   the blit by the claimed count: group 6.
6. C-15 invariance: all 140 pre-R0426 suites green and unmodified; two
   machines byte-identical after a full PAL frame with display, Copper
   and sprites live and no blit: group 8.
7. Structural: `blt_tick` last and the derive block after it,
   `blt_claimed` two sites, `dma_slot_taken` four named writers, reset
   of every D1 scalar: `check_blitter_structure.sh`.

## Bounds audit (Manifest §6.5)

- `am_bus.c`: exactly two changes — the third predicate test after the
  Copper's, the setter call in the `steal_wait++` branch. Verified by
  diff.
- `cop_tick` sets `cop_claimed` before dispatching the MOVE
  (am_chipset.c 3538 before 3545): the Gate 3 finding F-1 is confirmed
  in the code, and D6 governs.
- The derive block sits after `blt_tick` in `am_chipset_tick` (6317
  after 6292): B1's remedy is in place.
- `src/hal/rpi4/main.c` / `mmu.h`: the `sizeof(am_machine_t)` static
  assertion moved 1,311,416 → 1,311,496 (eighty bytes of D1 scalars),
  with the comment naming this release — outside D11's file list, and
  necessarily so (departure D-1, accepted).
- Nothing else in `src/` beyond the D11 list; `firmware/rp2040/` and
  `releases/R0424*` changes on the branch are Francesco's own three
  commits (c2a1a3d, 6cecb7e, 0b42b38), made on the checked-out branch by
  his parallel session and not part of this release.

## Findings carried into the ratified ADR in place (rule 14)

F-1 (C-BL18's Copper clause unreachable; corrected: live in the MOVE's
CCK, first step at the next open slot), renderings R-1–R-6, bounds
departures D-1–D-3 — all annotated in ADR-0036 at the decision each
touches, dated 2026-09-03; the Gate 0 record's C-BL18 annotation
updated. Francesco is informed in the release summary; the ratified
architecture is unchanged (D6 governs F-1).

## Verdict

**Gate 4 PASSED.** Ready for merge and Gate 5 freeze.
