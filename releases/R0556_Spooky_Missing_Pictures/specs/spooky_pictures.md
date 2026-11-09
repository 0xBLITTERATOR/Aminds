# R0556 — specification: LINE mode D follows C (ADR-0036 A4) and BPU = 7 in lores (ADR-0026 A2, ADR-0037 A2)

**Model in force: Opus 5.5** (`claude-opus-5-5`), the `gate-new-mechanism-implementation` subagent, as his R5 (a) puts Gate 3 on Opus. **Normative above this file:** Manifest v2.1; ADR-0036 Amendment A4 and ADR-0026/ADR-0037 Amendments A2, RATIFIED 2026-11-08 (*"R0556: R1 a, R2 a, R3 a, R4 a, R5 a, R6 a»"*); ADR-0023 A1 (base plus patch). This file is Gate 3's first artefact after the ADR texts: it fixes the tests, their inputs, their expected values and the mutant each kills **before** the implementation. Where it says more than the ratified texts, it says how the test reads them; it changes no rule.

## 1. The rules, as code reads them

### 1.1 D4-A4 (C-BL21 re-decided), `blt_line_pixel`, both trees

```
... the write at blt_pt[3] (or its suppression: SING with ONEDOT done, or USEC = 0) ...
... the advance: A/B/C pointer steps, the D moves (now dead stores, kept with a comment, R3 a) ...
... SIGN recomputed; the texture rotated ...
blt_pt[3] = blt_pt[2];          /* D4-A4: the last statement of the pixel step */
```

- **R-B1.** Pixel 0 is written at BLTDPT as loaded, with the C word read at BLTCPT (A4.2 (b)).
- **R-B2.** After every pixel step, whatever happened to its write, `blt_pt[3] := blt_pt[2]` (A4.2 (a)). Pixel k ≥ 1 is therefore written at C's address at the start of its own step (A4.2 (c)), absent a pointer write during the blit.
- **R-B3.** After the blit `blt_pt[3]` equals C's final value (A4.2 (d)); a following blit that does not reload BLTDPT writes there.
- **R-B4.** Independent of octant and SING (A4.2 (e)). C steps as A1; BLTDMOD is not consulted (unchanged; `check_blitter_structure.sh` (6) keeps its zero count).
- **R-B5.** Timing unchanged by construction (A4.7): no slot or claim decision reads `blt_pt[3]`.

**Consequence of R3 a for the tests (read, not a rule change).** The kept D moves step D exactly as C is stepped. Once the first assignment has made D equal to C, D stays equal to C through every later pixel whether or not later assignments are made. Two of A4.4's mutants are therefore observationally equal to the rule on every blit in which pixel 0 is written and more than one pixel is drawn:
- "D reassigned only when the pixel was written": pixel 0 is always written when USEC = 1, because BLTSIZE clears ONEDOT (`blt_start`). It differs only on a blit whose pixel 0 is not written: USEC = 0. **T-NOUSEC** below is added to kill it; the SING probe cannot.
- "D := C omitted at the last pixel": with two or more pixels the dead moves carry D to C's final value anyway. It differs only on a one-pixel line. **T-ONEPX** below (a read-back probe on a one-pixel line) is added to kill it.

This is recorded as a Gate 3 deviation from A4.4's mutant table (which probe kills which mutant), not from the rule.

### 1.2 D-A2 (CC-14 and C-DN3 re-decided), both trees

With BPLCON0's BPU = 7 and HIRES = 0, read per colour clock from the live `bplcon0`:
- **R-A1 (Agnus, ADR-0026 A2).** `bpl_tick` and the profile classifier `am_ep_bpl_class` treat BPU as 4: the gate opens, the plane test is `plane <= 4`, the modulo boundary adds no modulo to planes 5 and 6. Their pointers do not move.
- **R-A2 (Denise, ADR-0037 A2).** The planes shown are six: `shown = 6` in the live step; the self-test copy (`den_shift_reference`'s mask) likewise.
- **R-A3.** EHB when HOMOD = 0 (and DBLPF = 0) at BPU = 7 lores: `den_cpath` and the self-test copy `den_colour_reference` admit BPU = 7 with HIRES = 0. HAM's condition (`bpu >= 5u`, HIRES = 0) already admits 7: unchanged. DPF: unchanged code (it reads the six shown planes).
- **R-A4.** HIRES = 1 with BPU = 7: unchanged (nothing fetched, every plane masked).
- **R-A5.** Mid-line: the decode is per slot / per colour clock, so 6 → 7 (lores) stops planes 5 and 6 at the next slot, 7 → 6 starts them, 7 lores → hires stops every plane at the next slot. The modulo at the window's end is decided by the boundary clock's BPU, as for every other BPU change (existing behaviour, not new).
- **R-A6.** Collision (ADR-0039 C-CX6 annotated) reads the masked code, so planes 5 and 6 are present in lores BPU = 7 with no collision code change.

## 2. The release's new test: `releases/R0556_Spooky_Missing_Pictures/tests/host/test_spooky_pictures.c`

**One source built twice** (R0549's and R0551's form): against `aminds_machine` (`test_spooky_pictures`) and, with `R0556_TREE_REFERENCE`, against `aminds_reference` (`test_spooky_pictures_ref`). Registered in ctest and `verify`. The harness is restated from `tests/machine/test_blitter_line_kickstart.c`, `tests/machine/test_bitplane_dma.c` and `tests/machine/test_denise_playfield.c`; the reads that differ between the trees go through a shim (the display line, the Denise sync). Every assertion that a mutant must fail is printed as `[FAIL] *** <case>` so the mutant runner can match it.

### 2.1 Family B (D4-A4): the probes

The oracle is the test's own (restated from `test_blitter_line_kickstart.c`): node0129's 2x setup triple, the pixel positions from the register values, pixel k's word through the program's minterm with C = the word read **at C's address for pixel k** and the result written **at BLTDPT for k = 0 and at C's address for k ≥ 1** (R-B1, R-B2), applied in order to a copy of chip RAM; under SING only the first pixel of each row is written. Every probe compares the **whole 512 KB** after the blit with the oracle (bit count of the difference must be 0). The C raster is at `$10000`, the separate D raster (BLTDPT) at `$12000`, 8 bytes per row; the C raster is pre-filled with a row-dependent pattern so a wrong C word shows.

| case | input | expected | kills |
|---|---|---|---|
| **T-STEEP** | the existing probe's shape: START 9, SUD 0, SUL 1, dx 21, dy 8, LF $EA, USEA\|USEC\|USED, BLTCPT = C raster row 3 + 2, BLTDPT = D raster row 3 + 2, BLTCMOD 8, BLTDMOD 0 | whole-RAM delta = oracle; **exactly one word of the D raster changed** (pixel 0's), at BLTDPT; 21 pixel words in the C raster | MB1, MB2 |
| **T-SHALLOW** | SUD 1 (major horizontal), SUL 0, AUL 0, START 3, dx 20, dy 3 (initial SIGN set, so pixel 0 takes no vertical step), BLTCPT/BLTDPT as above (row 2), LF $EA | whole-RAM delta = oracle; one D-raster word changed | MB1, MB2, MB3 |
| **T-SING** | *Spooky Town*'s mode: USEA\|USEC\|USED, LF $4A, SING = 1, the T-SHALLOW geometry with dy 5 | whole-RAM delta = the SING oracle (first pixel per row only); one D-raster word changed (pixel 0's), the other rows' first pixels in the C raster | MB1, MB2, MB3 |
| **T-READBACK** | T-STEEP's blit, then `blt_pt[3]` read; then a D-only AREA blit (USED, LF $FF, BLTSIZE 1x1) **without reloading BLTDPT** | `blt_pt[3]` = `blt_pt[2]` = the oracle's C final value (C's address after the last pixel's advance); the AREA blit writes $FFFF at exactly that word | MB1 |
| **T-ONEPX** | a one-pixel line (BLTSIZE h = 1, w = 2), the T-STEEP registers otherwise | pixel 0 written at BLTDPT (D raster), nothing in the C raster; `blt_pt[3]` = `blt_pt[2]` after the blit (C after pixel 0's advance), and ≠ BLTDPT + any D step | MB1, **MB5** |
| **T-NOUSEC** | T-STEEP's geometry with USEC = 0 (USEA\|USED, LF $EA): no pixel is written (C-BL23) | chip RAM unchanged; `blt_pt[3]` = `blt_pt[2]` = the oracle's C final value; the following D-only AREA blit writes at that word | MB1, **MB4** |
| **T-TIMING** | T-STEEP's blit timed (colour clocks from BLTSIZE to BBUSY clear) against the same blit with BLTCPT = BLTDPT | equal (R-B5) | — (a guard; no mutant moves a slot) |

### 2.2 Family A (D-A2)

**Agnus** (restated `test_bitplane_dma.c` harness: DIW $0081/$2CC1, DDF $38/$D0, plane n's pointer `$1000 + n*$2000`, DMAEN\|BPLEN; per-colour-clock claim map over one line from hpos 0; per-clock record of which pointer moved by +2):

| case | input | expected | kills |
|---|---|---|---|
| **T-A7-SLOTS** | lores BPU 7, BPL1MOD = BPL2MOD = 8; BPL5DAT = $7777, BPL6DAT = $CCCC written first; plane 1..4 memory filled with distinct words | the claim map **equals BPU 4's** run of the same set-up (80 claims, all odd); pointers 1..4 end equal to BPU 4's (20 words + modulo 8); **pointers 5 and 6 unchanged** (no slot, no increment, no modulo); `bpl_dat[0]` = plane 1's last fetched word (≠ 0); `bpl_dat[4]` = $7777, `bpl_dat[5]` = $CCCC | MA1 |
| **T-A7-KEEP** | a BPU 6 line (planes 5, 6 memory non-zero), then BPU 7 lores for a line | after the BPU 7 line `bpl_dat[4]`, `bpl_dat[5]` still hold the last words DMA fetched under BPU 6 (any writer) | MA1 |
| **T-A7-HIRES** | hires BPU 7, DDF $3C/$D4 | 0 claims; no pointer moves; latches untouched (CC-14 kept in hires) | MA3 |
| **T-EDGE-67** | lores BPU 6, BPLCON0 → 7 (lores) written when the machine stands at hpos X = ddf start + 8·5 + 3 | per clock, the moves equal BPU 6's pure run for h ≤ X and BPU 4's for h > X: planes 5, 6 stop at the next slot, 1..4 continue | MA1 |
| **T-EDGE-76** | lores BPU 7, → 6 at the same X | moves equal BPU 4's run for h ≤ X and BPU 6's for h > X: planes 5, 6 start at the next slot | MA6 |
| **T-EDGE-7H** | lores BPU 7, → hires BPU 7 at the same X, modulos 0 | moves equal BPU 4's run for h ≤ X; **no pointer moves for h > X** | MA3 |

**Denise** (restated `test_denise_playfield.c` latch-driven probe: `stage` with the window wide open, the six latches written at hpos 40 with BPL1DAT last, the finished line read; pixel k of the word at period 170 + 2k in lores):

| case | input | expected (an oracle written here from the AHRM's text: Table 3-19, node0098, Tables 3-10/3-11) | kills |
|---|---|---|---|
| **T-HAM7** | lores BPU 7 \| HOMOD; COLOR00..15 = $0700 + $10·i; latches planes 1..4 = $AAAA, $CCCC, $F0F0, $FF00; BPL5DAT = $7777, BPL6DAT = $CCCC (*Spooky Town*'s pair) | the 16 pixels follow ctrl = b6·2 + b5 per pixel (R, G, B, B repeating) with data = the planes 1..4 nibble, from `den_hold` = COLOR00 before pixel 0; both periods of every pixel; the planar code carries planes 5 and 6 | MA2, MA5 |
| **T-EHB7** | lores BPU 7, HOMOD 0; COLOR00..31 distinct; planes 1..4 = $AAAA, $CCCC, $F0F0, $FF00, BPL5DAT = $0F0F, BPL6DAT = $3333 | colour = COLOR[code & 31], halved ((rgb ≫ 1) & $777) where plane 6's bit is 1 | MA2, MA4 |
| **T-DPF7** | lores BPU 7 \| DBLPF, PF2PRI 0; COLOR distinct; planes 1..4 = 0; BPL5DAT = $FF00, BPL6DAT = $F0F0 | PF1 code 4 (plane 5) → COLOR04 where plane 5 is set; elsewhere PF2 code 4 (plane 6) → COLOR12; neither → COLOR00 | MA2 |
| **T-HIRES7** | hires BPU 7, the six latches $FFFF | COLOR00 and code 0 everywhere (unchanged) | — (guard for R-A4) |
| **T-COLL7** | lores BPU 7; CLXCON = ENBP5 \| ENBP6 \| MVBP5 \| MVBP6 (no sprite); BPL5DAT = $7777, BPL6DAT = $CCCC, planes 1..4 $0000; CLXDAT cleared by a read before the line | after the line, CLXDAT bit 0 (even planes against odd planes) is set — **equal to the BPU 6 run of the same set-up**; with BPL6DAT = $0000 instead, bit 0 is clear | MA2 |

## 3. Amended where they live (each annotated "R0556 / ADR-0036 A4" or "R0556 / ADR-0026 A2, ADR-0037 A2")

- **`tests/machine/test_blitter_line_kickstart.c`, group 3, the "C-BL21: BLTCPT != BLTDPT at setup" probe** (`:830-860`): rewritten to assert D4-A4 as R0549 rewrote C-BL1's probe. `apply_line` places pixel 0 at BLTDPT and pixel k ≥ 1 at C's address (for C = D, the 28 Kickstart programs and every other probe, the two placements coincide, so groups 1-2 are unaffected). The "C's raster is untouched" check becomes: the D raster holds exactly pixel 0's word, and the C raster holds pixels 1..21. The file's header (C-BL21) is annotated. The BLTDMOD ≠ BLTCMOD probe is unchanged.
- **`tests/check_blitter_structure.sh` (6)**: rationale (`:59-63`, `:262-267`) updated; **a clause added**: exactly one `chipset->blt_pt[3] = chipset->blt_pt[2]` in `blt_line_pixel`'s comment-stripped body, and on a line after every `chipset->blt_pt[2] =` assignment there.
- **`tests/machine/test_bitplane_dma.c`**: `expected_plane` (`:360-361`): BPU 7 claims as BPU 4 in lores, nothing in hires. Group 8 (`:1319-1332`): BPU = 7 lores claims exactly BPU 4's 80 slots, all odd (first CHECK), and the second CHECK asserts `bpl_dat[0]` took plane 1's word while `bpl_dat[4]` and `bpl_dat[5]` keep their CPU-written values; a hires BPU 7 line still claims nothing.
- **`tests/machine/test_denise_playfield.c`** group 10 (`:1951-1968`): BPU = 7 lores with all six latches set shows code $3F and the EHB colour of COLOR31 at the word's pixels (COLOR31 set for the purpose); hires BPU = 7 still shows only COLOR00, code 0.
- **Not expected to move, run to confirm:** `test_denise_hoists` (its self-test copies are re-derived with the rule, R-A2/R-A3), `test_denise_serializer_step`, the Denise traces and quiescence suites, the blitter suites (`test_blitter`, `test_idle_claim`, R0496's), the state goldens. A movement is named and re-derived where it lives.

## 4. Mutants: `tests/host/mutate_spooky_pictures.sh`

R0549's runner shape: a scratch copy of `src/`, `include/` and `reference/`, the same edit in both trees by pattern (exit 3 if the pattern is absent), the release's test built against each tree's sources with the libraries' flags. **M0 passes in both trees; every other mutant fails in both trees on every case named.**

| mutant | edit (both trees) | killed by (planned) |
|---|---|---|
| M0 | none | nothing |
| MB1 | the assignment removed (A1) | T-STEEP, T-SHALLOW, T-SING, T-READBACK, T-ONEPX, T-NOUSEC |
| MB2 | the assignment moved before the write (pixel 0 at C) | T-STEEP (and T-SHALLOW, T-SING) |
| MB3 | the assignment only inside the vertical step | T-SHALLOW, T-SING |
| MB4 | the assignment only when the pixel was written | **T-NOUSEC** (see 1.1) |
| MB5 | the assignment skipped at the last pixel (`blt_row + 1 < blt_height`) | **T-ONEPX** (see 1.1) |
| MA1 | Agnus: no remap and the gate admits 7 in lores (clamp-to-6: planes 5, 6 fetched) | T-A7-SLOTS, T-A7-KEEP, T-EDGE-67 |
| MA2 | Denise: lores BPU 7 shows four planes (5 and 6 masked) | T-HAM7, T-EHB7, T-DPF7, T-COLL7 |
| MA3 | Agnus: the remap made in hires too (hires BPU 7 fetches four planes) | T-A7-HIRES, T-EDGE-7H |
| MA4 | EHB not admitted at BPU 7 (`den_cpath` and the self-test copy as before) | T-EHB7 |
| MA5 | HAM requires BPU 5 or 6 | T-HAM7 |
| MA6 | Agnus: the lores-7 remap latched per line at hpos 0 (so 7 → 6 does not restart planes 5 and 6 until the next line) | T-EDGE-76 |

## 5. The counters (A4.5, A2.5): a Gate 3 instrument, not in any shipped build

`tests/host/counters/r0556_counters.patch` adds, to a **scratch copy** of the tree only (both `am_chipset.c` files), two counts printed to stderr at exit: LINE blits with BLTCPT ≠ BLTDPT at BLTSIZE (with the total LINE blits), and BPLCON0 writes with BPU = 7 (lores and hires, with the total BPLCON0 writes). `tests/host/counters/run_counters.sh` builds `refexport` and `refexport_new` from that copy and runs the four titles, the ROM and diskettes read in place. Nothing of it reaches `src/`, `reference/` or an image. **Expected:** 0 and 0 on *State of the Art*, *Capricorn One*, *Workbench 1.3*; on *Spooky Town* non-zero for both (F1: 48,750 divergent LINE blits in the three scenes' windows; F3: three BPU = 7 writes, the third inferred).

## 6. The Reference (ADR-0023 A1; README "The procedure"; R4 a)

1. **One patch**, `reference/corrections/R0556_spooky_pictures.patch`, a unified diff against the named commit (`a/src/machine/am_chipset.c`), cut against the named commit plus R0530, R0531, R0549 and R0551 (R0549's and R0551's reading of step 1: exact for the sequential application), applying also to the named commit alone (with an offset).
2. Applied strictly (`git apply --check`, then `git apply`; and GNU `patch -p1 --fuzz=0` leaves no `.orig`) to a clean extract of the named commit and the four previous corrections in order; `reference/src/machine` made equal to the result.
3. `reference/MANIFEST.sha256` regenerated; the README's list gains the row (sha256, release, tag `frozen-reference-r0556`). **The tag is created at Gate 5, not here** (R0551's Gate 3: "tag named for Gate 5, not created").
4. T-REFGUARD: `tests/host/check_reference_correction_r0556.sh`, R0551's harness extended to the fifth patch; the earlier guards count five corrections (amended where they live).
5. The Reference sites (A2.4 item 1): `bpl_tick` (comment, gate, fetch, modulo), `am_ep_bpl_class`, `den_cpath`, the `shown` mask, the self-test copies (`den_colour_reference`'s EHB, `den_shift_reference`'s mask) — and `blt_line_pixel`'s end plus its two pointer-step comments (A4.4 item 1).

## 7. Host acceptance run at Gate 3 (A4.5, A2.5)

- `verify` on a clean clone (`cmake -DCMAKE_BUILD_TYPE=Release`, `--target verify`, TMPDIR outside the clone).
- **README step 6:** the three titles regenerated with the **patched Reference** (`refexport`) into a scratch directory; F lines compared with `golden/`. **Expected identical** (F1 and F3 measured the machine side only; a difference is a finding and stops that step).
- **The Oracle, machine against patched Reference:** the three titles and *Spooky Town* (18,500 fields), frames and audio (`oracle frames`, `oracle audio`), as `docs/research/spooky_town/findings.md` S1 did. **Expected VERDICT PASS (epsilon = 0) on all four.**
- The counters per title (section 5).

Board images and the sitting are later steps (the session; Francesco's eye and ear).
