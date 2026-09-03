# R0428 — Gate 4 host validation report (Denise sprites)

**Date:** 2026-09-03. **Gate 4 performed by:** the orchestrating session
(Gate Model Policy: Gate 4 on the session's model; Opus covered Gates 2
and 3). **Branch reviewed:** `release/r0428-denise-sprites` at 6108654
(Gate 3 by Opus `gate-new-mechanism-implementation`; notes in
`docs/gate3_implementation_notes.md`; specification in
`specs/denise_sprites_implementation.md`). **Host-side only** — no
bare-metal step exists for this release.

## Independent verification

`cmake --build build && cmake --build build --target verify`, re-run by
the orchestrating session from the Gate 3 branch:

| figure | value |
|---|---|
| verify target exit status | 0 |
| `[PASS]` assertions | 27,997 |
| `[FAIL]` assertions | 0 |
| new suite `test_denise_sprites` | 182 checks, fourteen groups (D8 obligations 1–11 incl. 9a/9b/9c) |
| `check_denise_structure.sh` | +4 checks (the new ones only; the engine order was already check (1)) |
| `sizeof(am_machine_t)` | 1,317,112 → 1,318,984 (exactly the D1 growth of 1,872) |

Identical to the Gate 3 report's figures. Gate 3 additionally
mutation-tested seventeen load-bearing rules (the withdrawn +65 offset
breaks 48 checks; DATA/DATB swapped 43) — each mutation caught.

## D8 obligations, checked against the suite

1. sprite_display.asm as a real 68000 program: the spaceship at lines
   109–113, lores 192–207, COLOR17/18/19 per node00BC, transparent
   pixels showing the playfield, border outside; BPLCON2 $0024 puts it
   in front; the null sprites show nothing.
2. Attachment: Table 4-5's codes; the odd-alone/even-alone revert cases
   (the odd-alone case fed the even channel's words, since SPRITE1's
   printed DATB is 0 — rendering R-5, recorded).
3. Fixed priority; transparent front pixels show the sprite behind.
4. Figure 7-3's case (PF2PRI = 1, PF2P = 010, PF1P = 000) and Table 7-2
   for each placement; single playfield uses PF2P; BPLCON2 = 0 hides an
   armed sprite behind a non-zero playfield pixel.
5. Clipping by the window; presence recorded everywhere.
6–7. The vertical bar with SPREN off; manual mode; CTL disarm; POS
   re-match semantics (obligations 6/7 read as one rule — R-4).
8. The axis: HSTART 129 = the window's first pixel; sprite_move.asm's
   limits as the oracle (128–143 one outside; 430–445 three inside;
   vertical 44…238 asserted on lines 242/244 — R-7).
9, 9a, 9b, 9c. HAM hold on the playfield path; even-channel ATT inert;
   `den_spr` per channel under attach; mid-line BPLCON2; line-end
   crossing (C-DS7); CTL mid-shift (C-DS10).
10. Invariance: every pre-R0428 suite green; `test_denise_playfield.c`
    unmodified; no sprite armed ⇒ the Display Representation
    byte-identical to R0427's; two machines byte-identical after a PAL
    frame.
11. Structural: `den_sprites` at one site; `den_hold` from the playfield
    colour at one site; the `den_spr` bound; reset lines; the engine
    order (check (1)).

## Bounds audit (Manifest §6.5)

- Files touched: CMakeLists.txt, ADR-0028/0037 annotations,
  am_chipset.h/.c, main.c/mmu.h (the assertion), the new suite, the
  structural check, `test_sprite_dma.c` (its header and one message —
  claim corrections, verified by diff). `am_bus.c`, `am_memory.c`, the
  CPU, the timing: untouched; `test_denise_playfield.c` untouched.
- Departure D-1 (a sixth comment site: the Denise block header's
  reads/writes sentences) accepted as a rule-14 departure and annotated
  in ADR-0038 D8; the general lesson (function-header comments carry no
  release number) goes to the live register.
- The branch was rebased by Gate 3 onto main after a concurrent session
  committed R0430 work onto the shared tree's HEAD (this branch); the
  duplicate commit was skipped as already upstream and the four R0428
  commits replayed cleanly — recorded; `CONCURRENT_RELEASE_PROTOCOL.md`
  has no rule for a second session committing onto a release branch.

## Verdict

**Gate 4 PASSED.** Ready for merge and Gate 5 freeze.
