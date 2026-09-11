# R0456 — Gate 0 record (2026-09-11)

**Model:** the main session (Opus 5). There is no new architecture: an
amendment choosing between two coherency mechanisms named in 2026-09-05's
own code comment.

## Sources and facts

- **F-PC1, MEASURED on the board.** R0449 boot 1 showed dynamic streaks of
  one to two cache lines (≈ 16–32 pixels at 32 bpp) on a screen the host
  frame shows clean. Their colours include ones outside Kickstart's
  palette, and R0436's bands' orange sits near the bottom. They are
  earlier stages' pixels still in RAM.
- **F-PC2, SOURCED from the code.**
  - `mmu.c` maps all RAM below `0xFE000000` Normal-WB (MAIR index 1,
    `0xFF`). The framebuffer at `0x3E9C0000` is therefore cacheable.
  - `gov_present_and_track` (`main.c`) calls `am_fb_rpi4_flip` without a
    preceding `am_fb_rpi4_flush`. The only flush call is in the R0436 bands
    stage.
  - `fb_on_line` writes through the cached mapping.
- **F-PC3, SOURCED from the project's own record.** R0436's D4 VERIFY
  (commit `3b7e5295`, `am_fb_rpi4.c`'s flush comment): "only some lines
  are naturally evicted before scan-out — the first bring-up showed clean
  bands where eviction had happened and torn/stale streaks where it had
  not. `dc cvac` cleans … Continuous-display coherency (this per-frame
  clean vs. mapping the framebuffer non-cacheable / write-combining) is
  the pacing release's decision".
- **F-PC4, SOURCED from R0444's spec.** `specs/pacing_governor.md` §1.3:
  "`am_fb_rpi4_flush` cleans the back buffer's half only". §3's governor
  loop ("busy-wait … then `am_fb_rpi4_flip(back_parity)` and swap
  `back_parity`") calls no flush. R0444's coherency check was the bands
  stage (`gate5_reading.md`: "eight clean stripes"), which flushes
  explicitly, so the gap was never exercised on a continuous display.
- **F-PC5, MEASURED on the board (boot 3).** With the back half cleaned
  before every flip and both halves cleared at the Kickstart stage's
  start, the streaks are gone (photograph). The scale stage, which
  presents through the same flip *[qualified 2026-09-11, Gate 2 attempt 2 N-2: the scale stage draws nothing, so 82 µs is a FLOOR of the clean's core cost, not its cost on a drawing stage; ADR-0052 A1.3 reads the cost]*, read `max_drain_gap_us` 82 against
  22–23 without the clean: about 60 µs added to the longest core wait,
  under the FIFO's 144 µs (conservative, per R0454's Gate 2 C-6; 64
  words ≈ 577 µs).
- **F-PC6, MEASURED on the board (boot 3), from the code.** The bands
  flash during the scale. `am_fb_rpi4_init` resets `back_parity` to 0.
  R0436's stage draws the bands into half 0 and flushes it. The scale's
  flips then alternate halves every field, and nothing ever draws the
  bands into half 1.
- **F-PC7.** A clean of one half is 912 × 313 × 4 B = 1.14 MB, that is
  17,836 `dc cvac` at the 64-byte stride *[corrected: 1,141,824 / 64 = 17,841]*, once per field. Its core cost
  is Gate 4's measurement (boot 4; R0440's analysis names the synchronous
  clean as a cost that lazy eviction had overlapped).

## Alternatives the Gate 1 decision weighs

1. **Clean the drawn half to the PoC before every flip (the diagnostic's
   form).** Verified correct on the board (F-PC5). It reuses R0436's
   verified mechanism; its cost is to be measured (F-PC7).
2. **Map the framebuffer Normal-NC (or write-combining).** No clean is
   needed, and stores go to the bus. It needs a new MAIR attribute and a
   page-granular mapping for the 2.3 MB region: `mmu.c` has only two
   attributes and 2 MB blocks today *[Corrected 2026-09-11 (Gate 2 attempt 1, B-1a): `mmu.c` has two MAIR attributes, but the framebuffer at `0x3E9C0000` lies inside a single 1 GiB Normal block (`g_level1[0]`, `mmu.c:108-111`); 2 MiB blocks exist only above 3 GiB. An NC mapping needs that block split into a level-2 table after the firmware grants the address (ADR-0052 A1.4(b))]*, and the framebuffer's base is
   granted at run time by the firmware. The store cost of 1.14 MB per
   field through a non-cacheable path is unmeasured. It is larger in
   scope, and nothing verifies it on the board.
3. **Dirty-range clean** (only the lines a field actually changed).
   Premature: it needs change tracking, and the whole-half clean's cost is
   not yet known to matter.

**The recommendation to Gate 1: (1)**, with (2) recorded as the named
alternative and a trigger (the boot-4 cost above ADR-0052 D5's 0.03×
overhead bar). And the clean slate, (b), for G4T-F2.
