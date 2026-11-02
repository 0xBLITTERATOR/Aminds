# R0551 - Gate 1: the five vAmigaTS photographs of a real A500, read against the current code and the final model

**Model in force: Sonnet 5.5** (`claude-sonnet-5-5`), the Gate Model Policy default for Gate 1 (his Q5 (a)); no deviation.

**Tree:** `main` at `da528858` plus this branch's documents. **Nothing in `src/`, `tests/`, `tools/`, `docs/adr/` or `reference/` was edited; no commit; the board was never touched.** The ROM and the test disks were read in place. **Only numbers are committed here** (positions, widths, counts): no photograph, no photograph-derived image and no rendered frame is in the tree (his Q2 (a): the photographs are never copied). The instruments are in `docs/gate1_scratch/`; their outputs are in `docs/gate1_evidence/`.

**Evidence grade of everything below: HYPOTHESIS-GRADE.** The photographs are a third party's photographs of a monitor, of an A500 with an ECS Denise (his Q2 accepted the caveat); the Authorized Technical Ground Truth (Manifest 4.3.1) does not contain them.

**Revision (the Gate 1 revision, 2026-11-02, answering the blind review's C1-C11):** the thirty further photographs are read in `docs/gate1_photographs_extended.md` (his word on them, verbatim: "a"); this file keeps the five timing photographs and is corrected below in three places: the identity claim (section 4, B2), the offset's bound (section 5, item 2, N1) and the reading precision (section 2, N12). The model's rule of removal is now one rule (`docs/adr_0037_a1.md` D2-A1): **the numbers below do not move** (the revised model's frames are byte-identical to draft 1's on the thirty photographed tests and on every field of the three titles).

His words, verbatim, 2026-11-02: **"R0551: Q1 a; Q2 a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 a; Q8 a"**. Q2 (a) admitted the five photographs as hypothesis-grade evidence and the test instrument; Q3 (a) asked Gate 1 to settle the mid-line decrease from all five and to reproduce it if they show the gap.

## 1. What the five tests do (read from their sources)

All five are `Denise/Registers/BPLCON1/timing1..5` of vAmigaTS (Dirk Hoffmann, AGPL-3.0; clone at `bdbc379862f5a1de6f5e9c8c298597c0079a4942`; its README: "Modifies BPLCON1 at a various positions in the middle of a rasterline."). Each is a Copper list over one bitplane of `$AA` bytes (alternating pixels: COLOR01 against COLOR00 `$000`), a lores picture in the top half and a hires picture in the bottom half, DIWSTRT `$2c71`, DIWSTOP `$2cd1`. The picture is 16 words wide (the list's last lines set `DDFSTRT $0038`, `DDFSTOP $00B0`, as the machine here also runs it). Each test is built from blocks of six raster lines: three lines with BPLCON1 writes, three without.

| test | what the Copper writes in a scroll line (source) |
|---|---|
| timing1 | `$3961` WAIT, `BPLCON1,$11`; `$39A1` WAIT, `BPLCON1,$00`; the same on the next two lines; then `$22`, `$33`, ... `$FF` in the following blocks: **an increase 0 to N and, 64 colour clocks later, a decrease N to 0, N = 1..15**, lores then hires |
| timing2 | `$3961` WAIT, `BPLCON1,$FF`; `$39A1` WAIT, `BPLCON1,$00`; next block `$3F63` ... : **N = 15 throughout, the write pair moving later by one WAIT step (two colour clocks) per block** |
| timing3 | as timing2's moving positions, with `$FF` on the first line and `SCROLL` (`$AA`, N = 10) on the next two |
| timing4 | one WAIT, then eight consecutive MOVEs `$FF, $EE, $DD, $CC, $BB, $AA, $99, $88` (**a decrease by one every four colour clocks**), then `$00` on the next red line |
| timing5 | one WAIT, then `$88, $99, $AA, $BB, $CC, $DD, $EE, $FF` (**an increase by one every four colour clocks**) |

(Quoted at the end of this record, section 8, and checked by `docs/sources/verify_quotes_gate1.sh`.) None of the five writes different values to the two nibbles: **odd/even independence is not exercised by any photograph.**

## 2. How the photographs were read (the instrument)

- The JPEGs are baseline 4:2:0. `docs/gate1_scratch/jpgy.py` decodes their luminance (pure Python, no library: none is installed).
- **Calibration, per photograph:** the unscrolled lines span the picture's 256 lores pixels (16 words). Its left and right edges, measured in the photograph, give photograph pixels per lores pixel (2.61 to 2.75 across the five photographs). Edges used (photograph pixels): timing1 151 and 829; timing2 146 and 815; timing3 113 and 817; timing4 125 and 820; timing5 121 and 806. Positions below are in the machine's lores coordinates (the picture's own left edge is 128.5).
- **A run** is a black stretch wider than one lores pixel (a single black pixel is the stripe pattern's own). A gap of N zero pixels next to a stripe's black pixel reads N + 1.
- **The dark threshold (N12):** `runs.py`'s `photo_rows` calls a photograph pixel dark below **60 on the 0-255 luminance** and a run a black stretch of at least **4.6 photograph pixels** (1.7 lores). Blur makes a start depend on the threshold: **the blind review read timing2's four left-gap starts at 208 / 224.5 / 241 / 257 where this record read 206 / 222 / 238 / 254 - 2-3 lores pixels apart, in the model's favour (the model's are 208 / 224 / 240 / 256); the 1.5-pixel precision below is therefore too tight for timing2: about 3 pixels is honest.**
- **Precision, stated not assumed:** about 1.5 lores pixels (timing1) to 3 (timing2). **timing4 and timing5 are less certain: their lines keep the last scroll value written until the next red line, so the picture's left edge differs by about 20 photograph pixels (8 lores pixels, the `$88` scroll) between lines that carry a scroll and lines that do not; the calibration uses the unscrolled left edge (x = 125 and 121), and is good to about 3 lores pixels.** Rows blend: a block of three raster lines is about eight photograph rows, and several features appear on only some of those rows (see section 6).
- The machine here (the same ROM, Kickstart 1.3, and the test's own disk) was run to field 1,250 with the current code and with the final model (section 4), and the same runs were extracted from its frame (`docs/gate1_scratch/runs.py`). The Reference code gives the same frames as the machine for the final model, on all five (compared byte for byte).
- Full run tables: `docs/gate1_evidence/lores_runs.txt`; feature scores: `docs/gate1_evidence/feature_scores.txt`.

## 3. What the photographs show (increase and decrease)

**Increase (0 to N, mid-line).** A **solid black gap of about N lores pixels** (N + 1 as read), not a repetition of pixels already shown. It starts where the word already loaded ends, at the word boundary after the write, not at the write. timing1's lores gaps start at lores 208-210 and read 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 12, 13, 14, 15, 15 pixels for N = 1..15 (N + 1 within one pixel); timing2's `$FF` gaps are 16 wide.

**Decrease (N to 0, mid-line).** A black gap appears **only when the decrease lands before the word that was waiting for its load has been loaded**. Then the whole word is missed: the picture shows black from the end of the previous word's pixels until the next word loads, **16 - N pixels** (17 - N as read). When the decrease lands after the load, nothing is black: the new, shorter delay simply overwrites the last N pixels of the word (they are dropped). timing1's right-hand gaps, lores, read 10, 10, 9, 8, 7, 6, 5, 4, 3, 2 pixels at N = 6..15 (17 - N from N = 7), start at 327 + (N - 6), and are absent for N = 1..5. timing2 (N = 15): a 2-pixel gap (16 - 15 + 1) in the blocks whose write falls before the load: measured at lores 331 (3 blocks) and 347 (4 blocks); a third group of 4 blocks at about 363-369 is visible in the photograph but below the run threshold.

**Hires (lower picture).** The left gap is 1.1, 2.3, 3.4, 4.1, 5.3, 6.4, 7.2 lores pixels at N = 1..7, **absent at N = 8, and the series restarts at N = 9** (N = 9..15 read as N - 8). So **bit 3 of the delay has no effect in hires** (section 5, item 5).

**Beyond the picture.** In timing2 and timing3 the photograph shows stripe pixels to the right of the picture in the last four blocks (a word shifted by 15 runs past the end of the fetch).

## 4. The model, and what it gives (current code against the final model)

The final model is specified in `docs/adr_0037_a1.md` (decisions D1-A1 to D6-A1) and `specs/scroll_delayed_load.md` (section 1): **each word is loaded into the serializer when its compare point arrives, 6 + 2 d periods after its landing (d = the delay as it stands then), the pixel appearing at that period; a delay change moves the loads of words still pending and leaves pixels already in the serializer alone; at most three words wait, and a word whose compare point has passed waits a whole word more** (**when an entry loads for a parity, every older entry still pending for that parity is dropped**: the one rule, `docs/adr_0037_a1.md` D2-A1; an entry is dropped at the end of the period in which its age is 68). **A constant delay gives today's picture only under the identity's conditions** (`docs/adr_0037_a1.md` D1-A1: constant BPLCON1, constant BPLCON0 HIRES, landings four colour clocks or more apart, and under C-DN12 a hires delay of at most 7); **a mid-line HIRES change and two writers landing within four colour clocks differ** (B2; measured in `docs/gate1_evidence/cases_rev.txt`).

| photograph feature | current code (`main` `da528858`) | final model |
|---|---|---|
| timing1 lores, increase: gap N + 1 at 208, N = 1..15 | **none at any N** (the tap re-shows pixels) | **all 15 present**, widths 2..16, start 208 |
| timing1 lores, decrease: gap 17 - N at 320 + N | **none** | present from N = 7 (327,10), (328,9), ... (335,2); **N = 6 absent** (section 6) |
| timing2: left gap 16 wide in groups of 3, 4, 4, 4 blocks, starts 206, 222, 238, 254 | none | **3, 4, 4, 4 blocks, starts 208, 224, 240, 256** (exact grouping) |
| timing2: 2-pixel gap at the decrease, 331 / 347 / 363 | none | (335,2) x 3 blocks, (351,2) x 4, (367,2) x 4 (the same grouping) |
| timing2/3: stripes right of the picture in the last four blocks | none | **present in the last four blocks (rows 123-143)** |
| timing3: `$FF` line (210,16) + (336,2); `$AA` lines (210,11) + (332,6/7) | none | (208,16) + (336,2); (208,11) + (330,7) |
| timing4: (208,14) + (252,14); (208,29); (224,13); (224,14) + (268,14); (224,29); ... | none | **the same sequence of block shapes** (also (240,8) + (292,15), (240,8) + (264,14), ...) |
| timing5: (208,10..11), (232..234,3..4), (252,3..4), (270,2); then (224,..), (250,3), (268,3), (286,3) | partial, by coincidence of the stripe phase | (208,10..11), (232,4), (252,3), (270,2); (224,10..12), (250,3), (268,3), (286,2) |

Feature scores (`feature_scores.txt`; share of the model's features that the photograph also shows / share of the photograph's features that the model shows, as defined there): current code 0.0 / 0.0 on timing1 to timing4; the final model **1.00 / 1.00, 0.57 / 1.00, 0.80 / 1.00, 0.50 / 1.00, 0.84 / 1.00**. Every gap the photographs show on at least three rows is reproduced; the model also draws gaps the photographs blend into their rows.

## 5. Where the final model does not match, and why

1. **timing1, N = 6: the decrease gap is partial in the photograph (two of the block's three lines) and absent in the model.** The model's compare is made at whole colour clocks, and the threshold falls at N = 7 for every line. A half-colour-clock alternation between consecutive lines, which the photograph's partial rows suggest, is not modelled here (Denise's own datasheet says only that "The 4th strobe shown above is used during the second refresh time slot of every other line, to identify lines with long counts (228)"; whether the photographed machine is PAL or NTSC is not stated). **UNESTABLISHED; not modelled.**
2. **The load offset is a fitted value (6 periods), not a sourced one.** A load at the landing (offset 0, the smaller change to today's state) puts the decrease threshold at N = 10 and timing2's first group at 2 blocks; offset 4 puts them at N = 8 and 3 blocks; offset 6 at N = 7 and 3 blocks (`feature_scores.txt`, `docs/adr_0037_a1.md` section A1.4). **The offset's bound, restated (N1).** The draft said the photographs "bound the offset to about 4-8 periods"; that was not a bound. **Six is the largest offset compatible with C-DN10** (the pixel appears in the load's period; a larger offset would put a pixel before its load; the instrument has no offset above 6); offsets 4 and 6 score alike on timing1-3 (`feature_scores.txt`); the thirty further photographs do **not** agree on a global offset above 6: the overscan increase series (ECS) fit "6 + 2 periods" in count (`gate1_photographs_extended.md` 4.1), but the OCS `hilo` rejects "+2" (its gap widths are best at 4-6: 1.2, 1.2, 0.8 at offsets 4, 5, 6, and the scores are not monotone; 4.4), so the overscan residual is read as the timing of a BPLCON1 write against the load compare (C-DN11, C-DN1), not as C-DN10's latency (revision 3, C12). The chosen 6 removes the delay line after the load (one mechanism) and is the value at which the pixel appears as the word loads, which is also what C-DN10's 6 periods already say.
3. **Hires, left-gap start.** In the photographs the hires left gaps start at 209-210, where the final model (offset 6) puts them at 200: **one hires word (8 lores pixels) early.** Offset 3 in hires fits the start (208) and then draws decrease gaps for every N (the photographs draw them only at N = 6 and 7). No single offset fits both in hires. **UNRESOLVED; the final model keeps one offset for both modes** and the difference is declared in `docs/adr_0037_a1.md` D5-A1.
4. **Odd/even independence** is not exercised by the photographs (section 1). It rests on the corpus (node008B: delay "separately for each playfield") and on both emulators.
5. **Hires bit 3.** The photographs (and both emulators, below) show that in hires only bits 2-0 of each delay act. Today's code uses all four bits (a hires delay up to 30 hires pixels). The final model **offers the mask as a separate decision (D2 of `docs/domande_ratifica.md`)**: no title changes under either choice (section 7).
6. The photographs are of an **ECS** A500 (Denise 8373 family); the machine models OCS. UNSOURCED that the two behave alike here. **(Revision: the one OCS photograph that discriminates, `hilo`, is closer to the model than to today's picture in its top group and has a bottom-group gap that no offset draws; the five OCS `copbpl` photographs do not discriminate; `gate1_photographs_extended.md` 4.4, 4.5. The caveat is narrowed, not removed.)**
7. The A1200 photographs (AGA) were not viewed: out of scope.

## 6. A note on rows that differ inside a block

A scroll block is three raster lines. In several photographs the three lines do not look alike (timing1 N = 6: the right gap on two of three lines; N = 10 and 15: the left gap one pixel narrower on one line). The machine here draws three identical lines (every line has the same colour-clock grid). That is the most likely reading of items 1 and 2 of section 5, and it is what to look for first if a capture of the real chip is ever made (C-DN11's trigger).

## 7. What the model costs on the three titles (measured; section 7 of the specification has the commands)

All fields of each title were run on the machine and on the Reference with the final model (phi 6, queue of three, hires bit 3 masked) and compared with `golden/`:

| title | fields | frame differs | audio / samples / lines differ | Reference == machine |
|---|---|---|---|---|
| State of the Art | 12,800 | **0** | 0 | 12,800 of 12,800 |
| Capricorn One | 12,000 | **804, all in 3,673-4,689** (the same 16 stretches as Gate 0) | 0 | 12,000 of 12,000 |
| Workbench 1.3 | 6,000 | **0** | 0 | 6,000 of 6,000 |

- The final model's frame hashes equal the Gate 0 prototype's **on all 12,000 *Capricorn One* fields**: the decrease model adds no difference to the three titles.
- END totals: *State of the Art* `a24f1cbf52f4a301` and *Workbench 1.3* `e1ce9bfd845c532c` (unchanged); *Capricorn One* `15b04598f6018151` becomes `26f31b66fe4dd40a`.
- The stage anchors keep their frame hashes (all 20 stage fields are outside 3,673-4,689).
- Hires bit 3 masked or not: **the F lines of all three titles are identical either way.**

## 8. The test sources, as read (quoted; checked by `docs/sources/verify_quotes_gate1.sh`)

- timing1: "dc.w    $3961,$FFFE  ; Scroll", "dc.w    BPLCON1,$11", "dc.w    $39A1,$FFFE", "dc.w    BPLCON1,$00", "dc.w    $3F61,$FFFE  ; Scroll", "dc.w    BPLCON1,$22", "dc.w    BPLCON1,$FF".
- timing2: "dc.w    BPLCON1,$FF", "dc.w    $3F63,$FFFE  ; Scroll", "dc.w    $4565,$FFFE  ; Scroll".
- timing3: "SCROLL              equ $AA", "dc.w    BPLCON1,SCROLL".
- timing4: "dc.w    BPLCON1,$EE", "dc.w    BPLCON1,$DD"; timing5: "dc.w    BPLCON1,$99", "dc.w    BPLCON1,$AA".
