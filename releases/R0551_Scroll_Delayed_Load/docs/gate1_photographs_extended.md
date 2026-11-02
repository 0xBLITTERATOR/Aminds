# R0551 - Gate 1 revision: the thirty further vAmigaTS photographs of a real A500, read against the current code and the final model (C1)

**Model in force: Sonnet 5.5** (`claude-sonnet-5-5`), the Gate Model Policy default for Gate 1 (his Q5 (a)); no deviation. This is the Gate 1 revision that answers the blind Gate 2's B1 (`docs/gate2_blind_review_1.md`, condition C1).

**His words, verbatim, 2026-11-02:** "a", answering the session's question after B1 (`docs/q_domande.md`, "Q2 estesa"): Q2's admission is extended, on the same terms (hypothesis-grade evidence, never a source, never copied into the tree), to the further vAmigaTS tests the review named, the OCS photographs weighing above the ECS ones. **A count to correct:** the question and the Release Document say "24" tests; the list they name (and the review's B1) is **30**: `BPLCON1/overscan1-6` and `overscan1b-6b` (12), `simple0, 2, 4, 6, 8, 10, 12, 14` (8: the suite has no odd `simple` test), `BPL0DAT/bpl0dat1-4` (4), `Agnus/Copper/copbpl1, 2, 3, 1h, 2h` (5), `BPLCON0/hilo` (1). All thirty were read.

**Tree:** `r0551-gate0` (this branch); nothing in `src/`, `include/`, `reference/`, `tests/`, `tools/` or `docs/adr/` was edited. The board was never touched. **vAmigaTS (Dirk Hoffmann, AGPL-3.0) is pinned at `bdbc379862f5a1de6f5e9c8c298597c0079a4942`** (a partial clone of `https://github.com/dirkwhoffmann/vAmigaTS.git`, read in place in scratch, `git rev-parse HEAD` = that hash). **Read only: no photograph, no photograph-derived image and no rendered frame is in the tree; only numbers and my own scripts** (`docs/gate1_scratch/`, outputs in `docs/gate1_evidence/`). The ROM and the test disks were read in place.

**Evidence grade of everything below: HYPOTHESIS-GRADE.** The photographs are third-party photographs of a monitor. Twenty-four of the thirty are of an **ECS** A500 (the overscan, simple and bpl0dat families); the six `copbpl` (five) and `hilo` (one) photographs read here are of an **OCS** A500. (The suite also holds ECS photographs of the four `copbpl` tests with JPEG files; the OCS ones were read, as his words weigh them higher; the ECS ones were not.)

## 1. What the thirty tests do (read from their sources)

| family | what the Copper does (source) | what it tests about the mechanism |
|---|---|---|
| `overscan1-6` | `FETCH_START $38`, `FETCH_STOP $D8`, one bitplane of `$AA` bytes (alternating lores pixels), DIWSTRT `$2c71`, DIWSTOP `$2cd1`. A red line (COLOR00 `$F00` from colour clock `$01` to `$D9`) every sixth raster line; **`$3900+TRIGGER` WAIT, `BPLCON1,SCROLL1`**, then the same six lines later with `SCROLL2`... `SCROLL15` = `$11`, `$22` ... `$FF`. `TRIGGER` = `$D7`, `$D9`, `$DB`, `$DD`, `$DF`, `$E1` in overscan1 to overscan6. Lores block, then a hires block with the same steps. | **A late-line BPLCON1 increase by one step (k-1 to k), written while the line's last words are still being shown** (the dash's own regime: *Capricorn One* writes at colour clock 194), with the write moving two colour clocks later in each test. |
| `overscan1b-6b` | The same with the scroll decreasing: `SCROLL1` = `$FF` ... `SCROLL15` = `$11`. | A late-line decrease by one step. |
| `simple0-14` | `DDFSTRT` = `$38 + n`; `BPLCON1` runs `$00`, `$11` ... `$FF`, **constant over six raster lines at a time, written at the start of a line**; data words `$AAAA`, `$FFFF`, `$C0C0`, `$AAAA` repeating; a lores block and a hires block. | **A constant scroll**: the identity of the delayed load with today's picture; and **hires bit 3 (D2) at constant scroll**. |
| `bpl0dat1-4` | No bitplane DMA. The Copper writes `BPLCON1` (`SHIFT1` ... `SHIFT16`, `$00` ... `$FF`; bpl0dat2 starts at `$80`), switches BPLCON0 between two planes and one, and writes `BPL0DAT` (= BPL1DAT, `$110`) = `$CCCC` (BPL2DAT = `$3333` earlier). | Copper-landed BPL1DAT words under a scroll (R1, C-DN7 and the queue). |
| `copbpl1, 2, 3` (lores), `1h, 2h` (hires) | "Utilize the Copper to fill the BPLxDAT registers manually." | Copper-landed words, scroll constant (`$00`). |
| `hilo` | DDFSTRT `$38`, DDFSTOP `$90` (twelve lores words); BPLCON0 lores `$1200` to hires `$9200` at colour clock `$91`, `$93` ... `$9F` on successive lines (top group) and hires to lores (bottom group): "Switches between hires and lores mode inside the last fetch unit." | **A mid-line BPLCON0 HIRES switch** (B2's class 1), the case D1 turns on. |

(Quoted at the end of this record, section 8, and checked by `docs/sources/verify_quotes_gate1.sh`.)

## 2. The instrument, its additions, and its limits

- **Gate 1's instrument, unchanged in kind:** `jpgy.py` decodes a photograph's luminance (pure Python; the JPEGs are baseline); `run3.sh` runs a test disk to field 1,250 on **today's code** (`main` `da528858`: `base`) and on **the final model** (`dl.inc` of this revision, load offset 6) and keeps the frame at field 1,250 (`refexport_new`, the machine; the Reference gives the same frames, by Gate 1's comparison on the five tests and by the three titles below). Both machines run the real Kickstart 1.3 and the test's own disk.
- **Additions of this revision (`docs/gate1_scratch/`):** `osc.py` (anomaly bands in a photograph's rows; the same in the machine's frame), `counts.py` (the overscan counts), `hilo_read.py` / `hilo_feat.py` (the staircase and the gaps of hilo), `simple_read.py` / `simple_cmp.py` (the left edges per group of simple0). They need `ppm2png.py` of `research-capri-line` (not in the tree) for the frame reader, as Gate 1's `runs.py` did.
- **What a reading is.** The photographs are 1024 columns wide for a 456-lores-pixel line: **2.68 photograph pixels per lores pixel** (the lattice of the `$AA` stripes, fitted per photograph, period 5.36). Pixels are blurred by the monitor and the JPEG; a *double-width stripe or gap* (two lores pixels, 5.4 photograph pixels) is resolved; a single pixel is not. Horizontal positions are in lores pixels from the lattice's own phase (the picture's left edge on a scroll-0 line = lores 129), **which is not anchored to a Copper event**: the red bar's end (colour clock `$D9` = lores 434 in the machine) reads at lores 431.8 in overscan1's photograph with that anchor, 2.2 pixels left of the machine's. **Absolute positions are therefore good to about 2-5 lores pixels; slopes, counts and orderings are not affected.**
- **What the instrument cannot do.** The photographed machine is ECS (24 of 30); the photographs are of a monitor with overscan and a right edge at about lores 449 (the machine's frame ends at 455): the last 6 lores pixels of a line are not photographed. The decrease series (`overscan1b-6b`) has a weak signature (a lit double, a repeated pixel) and **the band detector undercounts it** (it found 9 bands on overscan1b where a count by eye of the photograph's staircase finds 15): the decrease counts are not used. The `simple` edge detector works on `simple0` only (see 4.3).

## 3. The result in one table

| family | photograph | today's code (`base`) | the final model | read |
|---|---|---|---|---|
| overscan1-6, increase | the anomalies of the trigger lines move right by 1 lores pixel per step and **their number falls as the write moves later: 15 / 9 / 5 / 1 / 0-1 / 0** | an anomaly on every trigger line at a fixed place (15 / 15 / 15 / 15 / 0 / 0) | **12 / 8 / 4 / 0 / 0 / 0**, the same sawtooth, slope 1 | **the model draws what the photographs draw, within one band (2 periods); today's code does not** |
| overscan1b-6b, decrease | a staircase of lit doubles, **slope -1 lores pixel per step**, a second cycle at the end | 15 anomalies at a fixed place | the same staircase, slope -1, second cycle | agrees in kind; counts not read (section 4.2) |
| simple0-14, hires | **the left edge goes back at the ninth step (bit 3 inert): 8 of 8** | **a continuous slant: 8 of 8** (48 rows differ) | the restart: 8 of 8 | **D2 (a) supported at constant scroll** |
| simple0-14, lores | a slant (checked by eye on simple0 and simple8) | = the model | = today's code | identity holds; not quantified |
| hilo (OCS) | the staircase and the two gaps of a mid-line switch | gaps 7 and 3 hires pixels; stair ends off by up to 4 | **gaps 10 and 6; stair ends within 1** (photograph: 9.4 and 5.8) | **offset 6 matches; offset 0 (today's picture) does not** |
| bpl0dat1-4 | two parallelograms | **one** (the same in the model) | **one** | **a divergence of the machine, equal in both, not the delayed load** |
| copbpl1, 2, 3, 1h, 2h (OCS) | staircases of Copper-written blocks | = the model | = today's code | not discriminating; shapes agree by eye |

**The model held: nothing in the thirty photographs contradicts it, none unambiguously determines a change, and it was not revised.** Section 5 states what the readings leave open.

## 4. The readings

### 4.1 overscan1-6: the dash's own regime, and the load offset

**What the machine draws, from its own frames** (`docs/gate1_evidence/overscan_counts_rev.txt`): on every trigger line today's code shows **one anomaly at a fixed lores x** (435 in overscan1; 439, 443, 447, 451 in 2-5: it is where the tap's change lands, and it does not move with the step) alternating a repeated pixel and a missing one; the model shows **a missing pixel at the load of the word the write catches: its place is `X(k) = Λ + 2(k-1)` periods, so it moves right by 1 lores pixel per step, and wraps back one word (16 pixels) when the write has passed that word's load**. Where the write is later (overscan2-6), more of the steps fall after the load and show nothing.

**What the photographs show** (`docs/gate1_evidence/overscan_photo_bands.txt`):
- overscan1: **15 anomalies** (a dark double: a missing pixel), at photograph columns 934.6 (k = 3) to 964.5 (k = 15) in a straight line: **+2.5 photograph pixels per step = 0.93 lores pixels per step**; k = 1 and 2 sit one word to the right (973.9, 976.3) at the window's edge. **This is the model's sawtooth, and it is not today's code**, whose anomaly would not move.
- overscan2: **9 anomalies** (k = 7 ... 15) at 960.7 ... 981.1, again +2.5 per step; overscan3: **5** (k = 11 ... 15); overscan4: **1** (k = 15); overscan5: none or one; overscan6: none.
- The count of trigger lines that show an anomaly in the visible part of the line (lores x at most 447), the photograph against today's code and the model with the load offset 6, 4, 0 (and with "6 + 2 periods", a **hypothesis knob of the scratch instrument, not C-DN10-compatible**):

| test | photograph | today's code | offset 0 | offset 4 | **offset 6 (the model)** | 6 + 2 periods |
|---|---|---|---|---|---|---|
| overscan1 | **13** (+2 at the edge) | 15 | 9 | 11 | **12** | 13 |
| overscan2 | **9** | 15 | 5 | 7 | **8** | 9 |
| overscan3 | **5** | 15 | 1 | 3 | **4** | 5 |
| overscan4 | **1** | 15 | 0 | 0 | **0** | 1 |
| overscan5 | 0-1 | 0 | 0 | 0 | 0 | 0 |
| overscan6 | 0 | 0 | 0 | 0 | 0 | 0 |

**What this says.**
1. **Today's code is wrong in kind** on the dash's own regime: the real machine does not show a repeat at a fixed place on every trigger line (the tap's behaviour, B1's open question); it shows a gap that moves with the scroll value and disappears as the write moves later. The model reproduces that.
2. **The photographs bound the load offset from below and above the model's 6, not at it.** Counted this way, offset 0 (D1 (b)) is four bands short of the photograph (9 / 5 / 1 / 0 against 13 / 9 / 5 / 1), offset 4 is two short, **offset 6 is one band (two periods) short, and 6 + 2 periods is exact on all four**. Six periods is the **largest offset compatible with C-DN10** (the first pixel appears 6 periods after the landing at scroll 0; a larger offset would put the pixel before its load or move every picture of the machine against its colour changes by a colour clock). The photographs ask for slightly more than C-DN10 allows (about 8, read with the instrument's two-period resolution, **assuming the real Copper write falls where the machine's does**). **Not fitted away: C-DN10 is a labelled inference with its own trigger, and moving it is not this release's.** It is declared in D5-A1 and in C-DN11's trigger.
3. **Two reservations, declared.** The slope in the photograph is 0.93 lores pixels per step (the model's is 1): the local calibration of a photographed monitor is good to a few per cent, not to this. And the anomaly's absolute place in the photograph is 2-5 lores pixels left of the model's (section 2): the colour-event anchor and the lattice anchor disagree by 2.2.

### 4.2 overscan1b-6b: the decrease

The machine's frames (today's code: 15 anomalies at one fixed place, alternating; the model: a staircase of repeated pixels, one per step, with slope -1 lores pixel per step, and a second cycle of four at the end where the write has passed a word). The photographs show **the staircase**: overscan1b's right edge steps left by 3.1 photograph pixels per band, 15 bands by eye (`overscan_photo_bands.txt` lists the detector's 9); overscan2b-4b show the detector's staircase in two cycles (7 + 4, 3 + 4, 0 + 4 bands). **They show no anomaly at a fixed place.** The band detector is not reliable on the lit double, so **no count is claimed for this series**; what is claimed is the kind (a moving staircase of slope -1, absent in today's code, present in the model) and the end of the series (overscan5b and overscan6b: nothing, as the model).

### 4.3 simple0-14: a constant scroll, and hires bit 3

At a constant scroll the delayed load must give today's lores picture, and it does by construction (T-EQUIV; the frames of base and model are equal on every lores row of all eight tests). **In the hires block the two differ on 48 rows of each test: bit 3 of the delay** (D2): today's code uses the four bits (a hires delay up to 30 hires pixels), the model masks to three.
- **simple0, measured** (`docs/gate1_evidence/simple_hires_edges.txt`): the left edge of the lit area per group, k = 0 ... 15, in hires pixels from group 0: photograph **0, 2.2, 4.4, 5.9, 8.1, 9.6, 11.8, 14.0, -0.7, 1.5, 3.7, 5.2, 7.4, 9.6, 11.8, 13.3**; the model **0, 2, ... 14, 0, 2, ... 14**; today's code **0, 2, ... 30**. **Within 1.5 hires pixels: the model on 16 of 16 groups, today's code on 8 of 16.**
- **simple2 to simple14:** the edge detector fails (the first lit pixel depends on the word phase, which `DDFSTRT` shifts); the eight photographs were laid in one mosaic and read by eye: **all eight show the left edge going back at the ninth group and none shows a continuous slant**. (Read by eye at half scale; not measured.)
- The lores block of simple0 and simple8 was compared with the machine's by eye: the same slanted structure. Not quantified.
- **The overscan tests' hires blocks** (the same steps in hires): the machines differ on 45 to 67 rows of each overscan test, partly there; overscan1's photograph, looked at by eye, shows the left edge of the hires block stepping right and going back at about the middle, as simple0's. Not quantified, one photograph looked at.
- **D2 (a) now rests on 8 + 1 photographs (ECS) of constant scroll, and on the hires bar of the five timing photographs of Gate 1: it is the best supported decision of the release.** The cost is unchanged: no title changes (measured at Gate 1, repeated below).

### 4.4 hilo (the OCS photograph): the B2 arbiter, and D1

`hilo` writes BPLCON0 inside the last fetch unit, at eight successive colour clocks, lores to hires (top group) and hires to lores (bottom group). The *what* of the picture is the serializer's rate change at the write; today's code shows it **6 periods late** (the tap delays the output, and the rate change with it); the model with offset 6 shows it **at the write** (no delay after the load). Offset 0 is the same as today's code on this disk (0 rows differ, the reviewer's measurement, repeated).

`docs/gate1_evidence/hilo_features.txt`, in hires pixels from the picture's left edge (the photograph calibrated on its pure lores row, 384 hires pixels; the photograph's lit end is read 2.0 pixels right of the machine's on the pure rows):

| | photograph | today's code (= offset 0) | **offset 6 (the model)** |
|---|---|---|---|
| top group, row 1: the gap before the last hires block | **(343.0, 352.4) = 9.4 wide** | (345, 352) = 7 | **(342, 352) = 10** |
| top group, row 2: the gap | **(346.6, 352.4) = 5.8** | none (3 wide, below the detector's 4.2) | **(346, 352) = 6** |
| top group, the 8 ends of the lit area (minus the 2.0) | 366.9, 366.9, 366.9, 369.1, 373.4, 377.0, 381.3, 382.0 | 367, 367, 369, 373, 377, 381, 382, 382 | 367, 367, 367, 370, 374, 378, 382, 382 |
| sum of end errors, top / bottom | | 14.5 / 19.5 | **3.5 / 8.5** |
| sum of gap errors, top / bottom | | 8.2 / 10.8 | **0.8 / 10.8** |

Intermediate offsets 2, 3, 4, 5 score between the two, not strictly step by step (top end errors 10.5, 12.5, 6.5, 8.5; gap errors 7.2, 7.2, 1.2, 1.2): **the fit improves from offset 0 to offset 6, the 6 that C-DN10 allows being the best of those the instrument can run.** **The verdict: on the one OCS photograph of the mid-line resolution switch, offset 6 matches and offset 0 does not.** D1 (b), which keeps today's picture of a mid-line switch, keeps a picture the OCS photograph says is wrong by up to 4 hires pixels. **One residual neither draws:** the bottom group (hires to lores), rows 1 and 2, shows a gap of 10.8 hires pixels in the photograph that no offset draws (the model's bottom group sum of gap errors stays 10.8 for every offset).

### 4.5 bpl0dat1-4 and copbpl1-3, 1h, 2h

**Base and model are identical on all nine** (0 rows differ in each): none of them bears on the choice between the tap and the delayed load, which was B1's open question for them. Read against the photographs:
- **bpl0dat1-4 (ECS): a divergence of the machine from the photographs, equal in base and in the model.** The photographs show **two parallelograms** (an upper one in the colour of plane 1, a lower one displaced to the left in the colour of both planes); **the machine draws the upper one only**, the same in every one of the four tests (the Copper writes with BPLCON0 two planes, BPL2DAT preloaded, and the shifts `$00 ... $FF` or `$80 ... $7F`). The cause was not investigated; it concerns the second playfield or the plane switch and not the delayed load. **Open as a new research row (`R-BPL0DAT-2ND`).**
- **copbpl1, 2, 3, 1h, 2h (OCS):** the photographs show staircases of short Copper-written blocks (a marker of four dashes left of each block, blocks moving right by one step per line in copbpl3's diagonal); the machine draws the same structures (copbpl2's six-step staircase, copbpl3's diagonal, copbpl1's first rows), read by eye on the luminance of the photograph and the machine's frame. **Not quantified**; the block bit patterns were not compared. No evidence against either machine.

## 5. What the readings leave open

1. **The load offset.** Increase series: about 8 (one band beyond 6). hilo: the more the better up to 6. timing1 (Gate 1): the decrease threshold N = 6-7 (offset 6 gives 7). None of them gives 6 as a minimum; all are within C-DN10's ceiling or one step above it. **6 is kept; D5-A1 says so; C-DN11's trigger names an OCS capture.**
2. **The decrease series' counts** (4.2) and the **half-colour-clock line alternation** (Gate 1's residual) remain unmeasured.
3. **The ECS caveat.** Twenty-four of the thirty photographs are ECS; the six OCS ones are `hilo` (agrees with the model) and the five `copbpl` (not discriminating). **No test with a discriminating picture has an OCS photograph other than hilo, and none was read in both versions**: the caveat is narrowed (the one OCS photograph agrees) and not removed.
4. **bpl0dat's second parallelogram** and **hilo's bottom-group gap** (4.4, 4.5): divergences of the machine from the photographs that A1 neither causes nor cures.
5. **Odd/even independence** is still exercised by no photograph (the overscan, simple and hilo tests write the same nibble to both).

## 6. What this changes in the documents (the answers to C1)

- **D1-A1 / D1 of the sheet:** the identity claim is narrowed (B2 / C2) and the OCS photograph of the mid-line switch is put beside the threshold argument; the recommendation (a) is **strengthened**, not weakened.
- **D2-A1 / D6-A1 / D2 of the sheet:** 8 of 8 `simple` photographs, and the overscan hires blocks, support the mask.
- **D5-A1 and C-DN11's trigger:** the offset's bound is restated (N1): 6 is the largest compatible with C-DN10, the photographs would take slightly more.
- **The model is unchanged** in offset and form; the rule of removal and "lost" is made one (C3), and the stale cut derived (C6): neither moves any of the thirty frames, any field of the three titles, or the Gate 1 model's pictures (section 7).

## 7. The three titles, and the thirty frames, with the revised rule (C3, C6)

The revised rule (an older pending entry of a parity is dropped when a younger one loads; entries older than 68 periods are dropped; `docs/adr_0037_a1.md` D2-A1, `specs/scroll_delayed_load.md` R2) was built into the scratch instrument and:
- **the thirty photographed tests: the frame at field 1,250 is byte-identical to the frame of the Gate 1 model on all thirty;**
- **the three titles, every field, machine and Reference** (`docs/gate1_evidence/titles_rev.txt`): *State of the Art* 0 of 12,800 fields differ from `golden/`; *Workbench 1.3* 0 of 6,000; *Capricorn One* 804 of 12,000 (fields 3,673-4,689, the same 16 stretches, the frame-hash column only); Reference == machine on every field of all three; END totals `a24f1cbf52f4a301`, `e1ce9bfd845c532c`, `26f31b66fe4dd40a`; **the revised model against the Gate 1 model, every column: 0 fields differ in all three.**

## 8. The test sources, as read (quoted; checked by `docs/sources/verify_quotes_gate1.sh`)

- `BPLCON1/README.md`: "Sets DDFSTRT to $38 + n and runs BPLCON1 through $00, $11, $22, etc."; "Increases BPLCON1 one by one at high DMA cycles."; "Decreases BPLCON1 one by one at high DMA cycles.".
- overscan1: "TRIGGER equ $D7"; overscan2: "TRIGGER equ $D9"; overscan6: "TRIGGER equ $E1"; overscan1b: "SCROLL1 equ $FF", "SCROLL15 equ $11"; the shared Copper list `BPLCON1/overscan.i`: "FETCH_STOP equ $D8", "dc.w $3900+TRIGGER,$FFFE ; Scroll", "dc.w BPLCON1,SCROLL1", "dc.w COLOR00, $F00".
- simple0: "PAYLOAD equ $0038", "move.w #$AAAA,(a0)+", "dc.w BPLCON0,(1<<12)|$8200 ; 1 bitplanes, hires mode"; simple2: "PAYLOAD equ $003A".
- `BPL0DAT/README.md`: "These tests utilize the Copper to manually write into BPL0DAT with varying shift values in BPLCON1."; `bpl0dat.i`: "PATTERN equ $CCCC"; `bpl0dat1.s`: "BLTCON0_1 equ (2<<12)|$200".
- `Agnus/Copper/copbpl/README.md`: "Utilize the Copper to fill the BPLxDAT registers manually."; "Writes different values into BPL1DAT to BPL6DAT in lores mode."; "Writes different values into BPL1DAT to BPL6DAT in hires mode.".
- `BPLCON0/README.md`: "Switches between hires and lores mode inside the last fetch unit."; `hilo.s`: "dc.w DDFSTOP,$90", "dc.w BPLCON0,$1200 ; Lores", "dc.w BPLCON0,$9200 ; Hires", "dc.w $4291,$FFFE".
