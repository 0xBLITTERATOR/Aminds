# R0550 Gate 0 research - the presented area widened for shifted or wide windows (R-CAPRI-LEFTCOL, ADR-0058 D6.2)

**Model and effort, as the settings show them** (CLAUDE.md, No Magic): this Gate was written on **Sonnet 5.5** (`claude-sonnet-5-5`), the Gate 0 default (Concurrent Release Protocol rule 11), as the invoking session set it. `.claude/settings.json` carries a `permissions` block and no `model`, `fallbackModel` or `effortLevel` key (CLAUDE.md says so; I did not re-read the file). No fallback was observed.

**Date** 2026-11-01. **Base** `main` at `da528858`, worktree `/home/francesco/projects/r0550-wt`, branch `r0550-gate0`. **What this document is:** research only. No change to `src/`, `tests/`, `tools/`, `docs/adr/` or `reference/`; no commit; the board was not touched and no sitting was simulated. ROM and ADFs were read in place; **no ROM, ADF or firmware byte and no rendered pixel is in this file**: only coordinates, register values and counts.

**Scratch, outside git:** `/home/francesco/aminds-build/r0550-gate0/` (TMPDIR set there). It holds a clone of this worktree at `da528858` with a read-only trace hook (R-CAPRI-LEFTCOL's `docs/research/r_capri_leftcol/instrumentation.patch` cut down to the display registers, plus a counter of `units` per delivered row), the three runs, and the analysis scripts (`an_diw.py`, `ext.c`, `sum.py`). Nothing from it is committed; the commands are in section 2.1.

**Grades:** **[read]** quoted from a file in the tree or the local AHRM corpus (`/home/francesco/ahrm_adcd21/txt`); **[measured]** this Gate's host runs (the Reference-equal machine, `refexport_new`, field counter `s->field`; t = field / 50); **[computed]** arithmetic on those, shown; **[inferred]** my conclusion; **[UNSOURCED]** no admitted source and no record in the repo. Emulators (WinUAE, vAmiga, Amiberry) and video captures are hypothesis-grade and are used here only where already in the finding.

## 0. The short version

- **The board hash and the Oracle are not affected by the presented rectangle, by construction.** `bh_frame_row` is the first statement of `fb_on_line`, before every return and before the crop, and hashes `(vpos, units, colour[units])` of every delivered row (`am_fb_rpi4.c:719`, `board_hash.h:85`, `board_hash.c:254-263`); the exporter's frame hash is the same fold over whole rows (`refexport.c:162-166`); the H and W images declare no copy window (`main.c:3977`, `#ifndef AM_CORES_FRAME_HASH`). The Reference, the machine and the host Oracle are outside this release.
- **What the three titles open (measured, 2.2).** *Capricorn One* opens one window left of the standard one (HSTART 97, fields 11,198 onward: the finding's scene) and one scene above it (VSTART 34, fields 8,849-9,892, with content on lines 34-43). ***State of the Art* opens an overscan window for its whole run**: DIWSTRT `$1C71` (HSTART 113, VSTART 28), DIWSTOP `$3ED1`/`$34D1` (HSTOP 465, which the line end truncates at lores 454, VSTOP 318/308), and **draws content in every cut band**: left (periods 226-257), right (periods 898-907), top (lines 28-43) and bottom (lines 300-311). *Workbench 1.3* opens the standard window horizontally and a wider one vertically (lines 5-319) with only the border colour outside the crop. So the cut is **not a Capricorn One corner case: it is State of the Art's whole picture border**.
- **The machine's line ends at period 907** (908 units on every row of lines 29-311 in all three titles, measured). A rectangle that covers lores 97 on the left therefore cannot be centred on the standard window **without inventing columns at the right**; the honest choices are asymmetric (right edge at the line end, standard screens shifted about 14 lores to the right of centre) or padded (the platform adds pixels, which D3's "adds nothing" forbids). This is the release's real decision (Q2).
- **The main risk is the firmware's grant, not the code.** At 640 x 512 the firmware granted `virt_h` = 2,560 of the 3,072 rows requested and honoured offsets up to 2,048. Whether that cap is rows or bytes is **[UNSOURCED]**. Under a row cap any taller buffer gives N < 5; under a byte cap any larger buffer gives N < 5; below five buffers the flip core is not started and tearing returns (`am_fb_rpi4.c:599-604`). The sitting reads it in the first boot; the design must say what happens if it fails (Q3).
- **Alternative D's reason (ADR-0058: "the area the beam sweeps ... its horizontal position is unsourced; and its right edge crosses the line wrap")**: two of its three parts still hold, one is weakened (3.3). What changed is not the reasons but the trigger: D6.2 fired.
- **Everything else is a constants change** behind a spelling guard (1.1, 7), plus ADR amendments (6). Escalation: **Sonnet** (8).

## 1. Where the presented rectangle is baked in (question 1)

### 1.1 The inventory [read; none run, no edit]

| # | place | what it holds | change under a wider rectangle |
|---|---|---|---|
| 1 | `include/aminds/am_chipset.h:1398-1401` | `AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD 258u`, `_PERIODS 640u`, `_FIRST_LINE 44u`, `_LINES 256u`, defined once by guard; comment block `:1378-1397` cites the AHRM (D6.8). `reference/include/aminds/am_chipset.h:1398-1401` is the frozen copy. | the values, **if** the same four names are reused (alpha); or nothing, if new names are added in the HAL (beta, 7.2) |
| 2 | `src/hal/rpi4/am_fb_rpi4.h:61-62` | `AM_FB_RPI4_REQ_WIDTH = ..._PERIODS`, `AM_FB_RPI4_REQ_HEIGHT = ..._LINES * 2` (= 640 x 512, XRGB8888, `:63`) | follows the constants |
| 3 | `am_fb_rpi4.c:292-309` | the mailbox request: physical W x H, virtual W, virtual H = `g_fc_virt_req` (6 x 512 = 3,072 rows; `:141`, `:480`), re-request `2 x REQ_HEIGHT` (`:537-538`) | follows `REQ_*` |
| 4 | `am_fb_rpi4.c:560-561`, `:590-604` | granted W/H, `virt_height`, `double_buffered`, **N = min(`AM_FB_RPI4_FC_NMAX`=5, granted virt_h / height)**, started only if N >= `FC_NMIN`=5 (`am_fb_rpi4.h:70-76`) | **the firmware-grant risk (4.4)** |
| 5 | `am_fb_rpi4.c:619-638` | the boot clear of the whole allocation (`fc_nbuf * height` rows) and its clean | scales with bytes |
| 6 | `am_fb_rpi4.c:737-775` (`fb_on_line`) | the crop: `vpos < FIRST_LINE` and `win_row >= LINES` drop the row; `top = win_row*2 (+ parity if woven)`; `n` = units - `FIRST_PERIOD`, capped at `PERIODS` and the granted width | follows constants |
| 7 | `am_fb_rpi4.c:813, 832` (`colour[x + FIRST_PERIOD]`), `:817-818`, `:837-840` (the short-line black fill up to `PERIODS`) | the draw loops, the woven body and the LACE-clear body | follows constants |
| 8 | `am_fb_rpi4.c:972`, `:1222-1230`, `:638` | every clean is `height * pitch` bytes from the granted values | scales with bytes |
| 9 | the flip core: `smp_flip_worker_main.c:288, :384` (`y = index * ctl.height`), `am_fb_rpi4.h:70-76` | offsets are multiples of the granted height; calibration image `flip_cal.c:7, :210` has **literal** 640 x 512 patterns and `ys[] = {"0","512",...,"2560"}` | N and offsets follow the grant; the calibration image would need a new geometry to be a probe |
| 10 | the cut at the marker (`am_fb_rpi4.c:fb_on_frame`, `fc_rows_after_marker`) and interlace weaving (`:737-775`, A2) | row rule `2*(vpos - FIRST_LINE) + field_parity`; the cut counts rows, not geometry | follows constants; weave parity is independent of the first line [inferred: both fields share `FIRST_LINE`] |
| 11 | `main.c:3972-3979` | `_Static_assert(FIRST_PERIOD + PERIODS <= 912)`, `(FIRST_LINE + LINES <= 313)`; `guest_set_present_window(FIRST_LINE, LINES, FIRST_PERIOD, PERIODS)` (not in H/W images) | follows constants; **the log's copy range is the presented rectangle** (below) |
| 12 | `src/machine/am_bus.c:1530-1537`, `:1599-1617` | the presentation log copies only the declared range: `first = win_per0`, `end = min(end, first + win_pers)`; accepts `first_period + periods <= 912` | **no machine change**: the range is an argument; the copy cost grows with the range |
| 13 | `main.c:434-500, :518-580` (`efficient_on_line`, `lut_on_line`) | the two R-PO replicas of the crop; compiled only where `!AM_ENGINE_PROFILE && !AMINDS_KICKSTART` (`:401`); `main.c:3492` bands stage `band = vpos*8/313` | follow constants; **ADR-0058 D4: a replica presenting a different rectangle yields a VOID reading** |
| 14 | tests that pin the crop (7.1) | see 7 | amended where they live |
| 15 | log grammars | `tests/check_flip_log_grammar.sh`, `check_cores_log_grammar.sh`: no geometry field (the lines print `n=`, `fmis=`, `virt_h`) [read `main.c:2060-2067, :4175`; not run] | none expected |

**The row pitch is the firmware's** (`am_fb_rpi4.c:fb->pitch = g_mbox[pitch_idx]`); the cleans use it. **Alignment [computed]:** buffers must not share a 64-byte cache line; `height x pitch` is a multiple of 64 for 640 x 512 (1,310,720 = 20,480 x 64). It stays so for any width at 512 rows (2,048 x W), and for 566 rows only when W is a multiple of 8 (714 x 566 x 4 = 1,616,496, remainder 48 modulo 64: the table in 4.1 marks it). A Gate 1 check, not a research question.

### 1.2 Is the board hash affected? [read; decides the board Oracle]

- `fb_on_line`'s first statement under `AM_CORES_FRAME_HASH` is `bh_frame_row(line->vpos, line->units, line->flags, line->colour)` (`am_fb_rpi4.c:716-720`), before `if (fb == NULL || !fb->ready ...)` and before the window returns. `board_hash.h:85-86`: "bh_frame_row am_fb_rpi4.c's fb_on_line calls it as its FIRST statement, for every delivered row (the exporter's on_line): FNV-1a 64 over (vpos, units, colour[units]) as the exporter folds them". `board_hash.c:254-263` folds `vpos`, `units`, `colour` over **all** units.
- `main.c:3976-3977`: "the hash-cores images (H, W) declare no window - the exporter hashes whole rows" (`guest_set_present_window` is under `#ifndef AM_CORES_FRAME_HASH`).
- The `[BH]` barrier hash is fed by the machine's barrier records, not by the sink (`bh_barrier`, `board_hash.h:70-72`) [inferred from the signature and its comment].
- **Conclusion [inferred from the above]:** the board Oracle's compared quantity (the `[BF]` line against the exporter's F line) does not depend on `FIRST_PERIOD`, `PERIODS`, `FIRST_LINE`, `LINES`, the framebuffer geometry, the flip or the cut. A widened rectangle **cannot change an Oracle verdict**; the machine is the same object code. What the Oracle cannot show is the picture, so the sitting's evidence is photographs and counters (8). The H images' bytes change (they link `am_fb_rpi4.c`); R0548's 6.1 words it for the cleans: "only the intended hunk differs". Gate 1 must prove the same for this edit with the existing H-image recipe (R0544's tool).

## 2. What the three titles open (question 2) [measured]

### 2.1 Method

- `refexport_new` (the new machine, which the Oracle holds equal to the Reference) on the three ADFs the golden scripts and R0545's profile use: *Capricorn One* (Cydonia) 12,000 fields, *State of the Art* (Spaceballs) 12,800, *Workbench 1.3* (`Wb13_1.adf`) 6,000 (`docs/research/r0545_bus_cia/01_findings.md:101`). ROM `Kickstart_v1.3_Rev_34.005_A500.rom`. A hook logs every CPU or Copper write to DIWSTRT/DIWSTOP/DDFSTRT/DDFSTOP/BPLCON0/BPLCON1 with field, line and colour clock. Every 50th field was exported as a 912 x line-count frame and compared with its own row's first pixel (the colour outside the window) for pixels differing outside periods 258..897 and lines 44..299. A second pass counted `units` on every delivered row of lines 29-311 (no frames). **The model emits COLOR00 in every period of the line, with no blanking** (the first period of every row equals COLOR00 and is non-black in the boot screens; checked by `nb.c`), so "content" here means "differs from the row's COLOR00", which includes copper-coloured border.
- **Limits:** frames every 50 fields (1 s); a scene shorter than that can be missed; SOTA's exported frames vary in height (216-436 rows: the demo's field length is not constant; only the 144 frames with 312 rows are used for extents); the classification of what is bitplane, sprite or border colour was not made; **no frame is in this file**.

### 2.2 The windows the titles program (CPU/Copper writes, decoded) [measured]

HSTART = DIWSTRT low byte; VSTART = high byte; HSTOP = DIWSTOP low byte + 256; VSTOP = high byte, plus 256 if bit 15 is clear (AHRM node0071, the complement rule, as `am_chipset.h:1393-1396` states).

| title | DIWSTRT (VSTART, HSTART) | DIWSTOP (VSTOP, HSTOP) | fields | beyond the crop? |
|---|---|---|---|---|
| *Capricorn One* | `$2C81` (44, 129) | `$2CC1` (300, 449) | 105-4,958 | no (the standard window) |
| | `$5C81` (92, 129) | `$FCC1` (252, 449) etc. | 2,132-6,062 | no |
| | **`$2281` (34, 129)** | **`$36C1` (310, 449)**, then `$22C1` (290, 449) | 8,849-9,892 | **top: lines 34-43** (and bottom to 309: content seen only at the top) |
| | **`$1B61` (27, 97)** | **`$3DC1` (317, 449)** | 11,198-11,795 | **left: lores 97-128**; vertical 27-316, border black (finding) |
| | `$3FBA` (63, 186) | `$FF89` (255, 393) | 11,796- | no |
| *State of the Art* | **`$1C71` (28, 113)** | **`$3ED1` (318, 465)**, `$34D1` (308, 465) | 238-12,799 | **left 113-128, right to the line end (HSTOP 465 > 454), top 28-43, bottom 300-311** |
| | `$1C81` (28, 129) | `$3EC1` (318, 449), `$3EC7` (318, 455), `$34C7` (308, 455) | 1,794-2,330 and later | right 449-454, top, bottom |
| *Workbench 1.3* | `$0581` (5, 129) | `$40C1` (320, 449) | 523-5,999 | horizontal: no; vertical: lines 5-43 and 300-311 are open, **COLOR00 only** (blue border), plus 8 periods at line 43 |

DDFSTRT/DDFSTOP: *Capricorn One* `$28`/`$D0` at the shifted scene (22 words); *State of the Art* `$30`/`$D8` (22 words, the AHRM's own relation HSTART = 2 x (DDFSTRT + 8.5) = 113) and `$20` later; *Workbench 1.3* `$3C`/`$D0`.

### 2.3 Where there is content outside the current crop (every-50th-field frames) [measured]

| title | sampled frames | left (periods < 258) | right (periods > 897) | top (lines < 44) | bottom (lines > 299) |
|---|---|---|---|---|---|
| *Capricorn One* | 240 | 11 frames, fields **11,250-11,750** (max 10,048 px) | none | 19 frames, fields **8,950-9,850** (max 2,434 px) | none |
| *State of the Art* | 256 | 211 frames (fields 250-300, 800-1,150, 1,300-1,400, 1,500-1,800, 2,350-2,800, 3,500-3,950, 4,050-4,450, 4,550-11,550, 11,650-12,750; max 11,828 px) | 206 frames (same ranges; max 2,840 px) | 223 frames (max 11,502 px) | 178 frames (max 7,984 px) |
| *Workbench 1.3* | 120 | none | none | 8 px at line 43, 109 frames | none |

- Extents over the 312-row frames after the demo's setup (field >= 300), SOTA: first content period **226** in 73 of 144 frames (lores 113), last **907** in 126 of 144; first line **27-28** in 125 of 144, last line **311** in 65 and 304-310 in the rest. Some frames show content as far left as period 64 and 192 (fields 1,800, 3,550-3,950): not classified (sprites or copper colour; **[UNSOURCED]** which).
- *Capricorn One*, all 226 312-row frames: first content period 194 (lores 97), last 897, first line 34, last 299. The findings' orange scene is the 11,250-11,750 block (the findings' own table: panel from lores 97, logo 105, text 123).
- **Union of what these three titles open [computed from 2.2 and the line end]:** periods **194** (lores 97) to **907** (the line end) = 714 columns; lines **27** (or 28) to **311**. The AHRM's displayable PAL band is lines 29-311 (3.1), so the top two lines of the Capricorn scene (27, 28) are in the vertical blanking and are not shown on a tube by the AHRM's rule.
- **Every row of lines 29-311 has `units` = 908 in all three titles** (3,396,000 / 3,622,400 / 1,698,000 rows, none short) [measured]: R0532's assumption (2) (`measure_di_assumptions.c:5-6`: windowed rows have units >= 898) extends to 908 on this evidence for these titles.

## 3. What the sources say (question 3) [read]

### 3.1 The AHRM corpus (local `/home/francesco/ahrm_adcd21/txt`), searched for "overscan", "blank", "border", "368", "283" across all 745 nodes; read the hits

- **node0085** (vertical): "No data can be displayed in the vertical blanking area." Table 3-13: PAL "Vertical Blank Start 0, Vertical Blank Stop $1D (29)"; "Displayable lines of screen video ... PAL Normal **283**". So **lines 29-311** are the displayable band **[read; both ends sourced: 29 = $1D, 311 = the last line of a 312-line field; R0461's investigation §3.5 shows the RKRM's DyOffset range -15..+267 from line 44 gives the same 29..311]**.
- **node0085** (horizontal): "the hardware sets a rightmost limit to DDFSTOP of ($D8) and a leftmost limit to DDFSTRT of ($18) ... However, horizontal blanking actually limits the displayable video to **368 low resolution pixels (23 words)**. These numbers are the same both for NTSC and for PAL." Table 3-14: "DDFSTRT (hw limits) $0018 ... max display pixels 368 (low res)". The leftmost window start the hardware can fetch is HSTART = 2 x (`$18` + 8.5) = 65 lores [computed from node0072's relation as quoted in the finding].
- **node006F:** "The hardware allows you to specify a starting position before ($81,$2C), but part of the display may not be visible." ... "the scanning beam sweeps over a larger area than the front face of the screen can display. A starting position of ($81,$2C) centers a normal size display, leaving a border of eight low resolution pixels around the display window."
- **node0067** (outside the window): "COLOR00 is always reserved for the background color. The background color shows in any area on the display where there is no other object present and is also displayed outside the defined display window, in the border area." **So outside the DIW the hardware shows COLOR00, not black; the model does the same (2.1).**
- **No node gives the horizontal position of blanking in beam coordinates.** The sweep for "horizontal blank" and "HBLANK" lands on `node0085` (above), sprite DMA ("during horizontal blank", `node003F`), `HARDDIS` (`node00A7`, an ECS bit), and no position. **[UNSOURCED]**, as ADR-0058 D6.5 says.
- RKRM Libraries ch. 27, as quoted in `releases/R0461_Display_Fidelity_Mapping/docs/investigation_pixel_aspect.md:240-262` (the quotation is read from that committed record; this Gate did not re-fetch the mirror page): "by taking full advantage of the overscan region, it is possible to create dispays up to **362 pixels wide in Lores mode**" and "many monitor manufacturers set their monitors to overscan the video display normally limits you to showing only 16 to 320 pixels per line in LORES"; DxOffset range "-18 to +362" lores. The 368 (AHRM) / 362 (RKRM) discrepancy is ADR-0058 D6.5's.
- **What the corpus supports for this release:** a vertical band with both ends sourced (29-311); a horizontal **width** (368, or 362) but no horizontal **position**; the colour of the border (COLOR00); and a general statement that a window starting before lores 129 "may not be visible". It does not say whether lores 97-128 are visible on a real tube.

### 3.2 Alternative D, as ADR-0058 words it, and the three reasons [read]

`docs/adr/0058-display-fidelity-mapping.md`, Alternatives: "**(D) Present the AHRM's unblanked raster, 368 x 283 lores.** Rejected: it is the area the beam sweeps, which the AHRM says is *larger than the face of the screen can display*; its horizontal position is unsourced; and its right edge crosses the line wrap. It would replace one unsourced premise with three."

### 3.3 Do the three reasons still hold? [inferred, each against 2 and 3.1]

1. **"It is the area the beam sweeps ... larger than the face of the screen can display" (node006F).** *Partly misdescribes what is now proposed.* The AHRM's 368 x 283 is the *displayable* limit (node0085: "limits the displayable video to 368 low resolution pixels"; "Displayable lines of screen video ... 283"), not the whole beam raster; the beam area is the 227 x 312 clock grid, which is what D-as-worded would present (912 x 312, option G). The sentence from node006F still holds for the whole raster. **Weakened for 368 x 283, holds for the raster.**
2. **"Its horizontal position is unsourced."** **Holds, unchanged** (3.1). Mitigated, not removed, by anchoring: the one horizontal edge that the machine itself fixes is the line end (period 907); a width of 368 lores anchored there is derived, not guessed, but the left edge is still not sourced. Vertical position is sourced (29-311); the reason was written for the horizontal one.
3. **"Its right edge crosses the line wrap."** **Holds, and decides the shape.** The machine delivers 908 periods per line (measured 2.3); lores 454 is the last. HSTOP 465 (State of the Art) already runs past it and the machine truncates; a 368-lores window centred on the standard window's centre (lores 289: 105..473) needs periods 908-946 that the machine never produces. Any rectangle wider than +5 lores at the right of the standard window **crosses the wrap or is padded by the platform**.
4. **"It would replace one unsourced premise with three."** Counts the premises of the raster. **A rectangle chosen by what the programs in scope open** (option B below) has premises that are each measured or sourced (HSTART 97 and 113 from the titles' own writes, the line end from the machine, lines 29-311 from node0085), at the price of being a measurement-driven rectangle: it is **"No Magic" only if the amendment says that the left edge is the leftmost window start measured in the acceptance set and moves only by amendment**.

**Net:** the reasons that stop a **sourced-unblanked-raster** presentation still hold (2 and 3); they do not stop a **covering rectangle** (what Francesco chose: "at least so that windows like Capricorn One's are shown whole"). The release is the covering rectangle, and it needs its premise (the left edge) written as a decision, not as a sourced fact.

## 4. The options (question 3 cont.)

### 4.1 Geometries [computed]

Periods are hires periods (one column each, D3); a lores pixel is 2 columns x 2 rows. "Stores" is the per-field framebuffer stores, 2 x W x lines. Clean = per-buffer bytes / 64 KiB x 60-82 us (R0456's floor on a non-drawing stage, R0548 `gate0_research.md` 3.2; **the cost on a drawing stage has never been measured**). 720p fit assumes an aspect-preserving fit and is **[UNSOURCED] for the 1280 x 720 @ 50 Hz mode** (4.3).

| option | periods (lores) | lines | W x H | bytes/buffer (x5) | stores vs now | clean per buffer | 720p fit | what it shows |
|---|---|---|---|---|---|---|---|---|
| **O0 now** | 258..897 (129..448.5) | 44..299 | 640 x 512 | 1,310,720 (6,553,600) | 1.000 | 1.2-1.6 ms | x1.406 = 900 x 720 | the standard window; cuts everything below |
| **A** Capricorn's left | 194..897 (97..448.5) | 44..299 | 704 x 512 | 1,441,792 (7,208,960) | 1.100 | 1.3-1.8 ms | x1.406 = 990 x 720 | the finding's scene whole; SOTA still cut at the right (5 lores), top and bottom |
| **B** the three titles, horizontal | 194..907 (97..453.5) | 44..299 | 714 x 512 | 1,462,272 (7,311,360) | 1.116 | 1.3-1.8 ms | x1.406 = 1,004 x 720 | all horizontal content of the three; vertical still cut |
| **C** AHRM width at the line end | 172..907 (86..453.5) | 44..299 | 736 x 512 | 1,507,328 (7,536,640) | 1.150 | 1.4-1.9 ms | x1.406 = 1,035 x 720 | B plus 11 lores of margin on the left (node0085's 368, position by anchor) |
| **D** vertical only | 258..897 | 29..311 | 640 x 566 | 1,448,960 (7,244,800) | 1.105 | 1.3-1.8 ms | x1.272 = 814 x 720 | the displayable band (283 lines, node0085); horizontal still cut |
| **E** B + vertical | 194..907 | 29..311 | 714 x 566 | 1,616,496 (8,082,480) | 1.233 | 1.5-2.0 ms | x1.272 = 908 x 720 | the union of everything the three titles open; **`height x pitch` is not a multiple of 64** (remainder 48) |
| **F** C + vertical (= Alternative D's 368 x 283) | 172..907 | 29..311 | 736 x 566 | 1,666,304 (8,331,520) | 1.271 | 1.5-2.1 ms | x1.272 = 936 x 720 | the AHRM's displayable area, anchored at the line end |

Row 0 of the table: 640 x 512 x 4 B = 1,310,720 B = 20 chunks of 64 KiB; flip core N = 5 (ADR-0084 A-1: `virt_h` = 2,560).

### 4.2 The two dimensions that are not arithmetic

**(a) Left only, or left and right; and is the picture centred?** [computed from 2.2]
- The standard window is lores 129..449 (centre 289). Any rectangle covering lores 97 and ending at the line end (454) puts the standard window **32 lores from the left edge and 4.5 from the right**: standard screens (every title with a standard window: *Workbench 1.3*, and in this set *Capricorn One* outside its two scenes) appear **about 14 lores (28 columns) right of centre**, i.e. about 39 px on a 720p panel at x1.406 [computed]. ADR-0058 D6.2's trigger also reads "or Francesco seeing ... the picture sitting off-centre".
- Centring would need periods past 907 (3.3 reason 3): either invented columns or a smaller rectangle that does not cover lores 97. A centred rectangle on lores 289 with half-width 192 (to cover 97) is lores 97..481 = 384 wide, 30 more than the AHRM allows, and needs 27 lores that the machine never emits. A centred 368 (AHRM) covers lores 105..473 and still invents 19 lores.
- **If the platform pads the right with the clear colour (black, C-PC1, ADR-0052; `am_fb_rpi4.c:814-817` already does it for a short line)**, a title with a non-black COLOR00 (*Workbench 1.3*) shows a black band after its blue border: a visible seam that the hardware would not show (node0067). Padding with COLOR00 would be a new platform rule. Neither is in the options above; both are listed so Q2 can refuse them.
- **This is Francesco's decision** (a presentation choice with a fidelity cost either way), not a derivation: **Q2**.

**(b) The border: COLOR00 or black?** The hardware shows COLOR00 outside the window (node0067), and so does the model (it emits COLOR00 on every period). The sink presents what the model emits ("Inside the window the border colour is presented as the machine emits it", D1); a wider rectangle therefore shows COLOR00 where the program leaves the window closed: black for *Capricorn One*, blue for *Workbench 1.3* [read from 2.2 and the frames' row colour], and the copper's colours where it paints the border. **No new rule is needed for the border** if the rectangle stays inside the machine's own periods and lines (options A-F). D1's sentence "No border is added" is then narrowed to "no border is *invented*": what the machine emits is shown.

### 4.3 What the firmware does with the framebuffer today

- `config.txt:hdmi_group=1`, `hdmi_mode=19`: 1280 x 720 at 50 Hz (R0510-A, `releases/R0510_Present_At_Vblank/docs/board_sitting_2026-10-02/reading.md:24`). ADR-0058 D6.6 reasoned for 1080p (continuous fit 1350 x 1080, integer x2 1280 x 1024); **at 720p the fit of 640 x 512 is height-limited: 720/512 = x1.40625 = 900 x 720, a non-integer scale in either reading** [computed; the scaling behaviour in the 720p mode has not been photographed against a ruler: **[UNSOURCED]**; ADR-0058's evidence was a 1080p photograph of the 912 x 313 band].
- **Consequence [computed]:** any width up to 1280/720 x 512 = 910 columns keeps height-limited scaling at 512 rows, so options A-C change only the picture's width on the panel (900 -> 990-1,035 px), not its scale. **Extra rows (D-F) shrink everything by 566/512 = 9.5 %** (x1.406 -> x1.272) and the picture becomes smaller on the panel for every title, including the ones that did not need it.
- Pixel aspect: unchanged by the geometry if the firmware preserves the framebuffer's aspect (a lores pixel stays 2 x 2 columns/rows, D2). If it fills the panel instead, W/H changes the aspect; **to be read from the sitting's photograph** (the width of a known square in the picture), not assumed.

### 4.4 The firmware grant: the principal risk [read; the cap UNSOURCED]

- `releases/R0546_Flip_Core/docs/gate4_sitting_a.md:35`: "`grant virt_h=2560 buffers=5 height=512 pitch=2560` (6 x 512 = 3,072 rows were requested ...). Step 0, both rounds: `y=0:0 y=512:512 y=1024:1024 y=1536:1536 y=2048:2048 y=2560:2048`. The firmware honours offsets up to 2,048 (five buffers) and **clamps y = 2,560 to 2,048**". Annotation A-2 re-measured it on the new firmware: "grant `virt_h=2560` ... 5". The clamp equals `virt_h - height`, which is consistent with a grant of 2,560.
- **Why the firmware granted 2,560 of 3,072 rows is in no record. [UNSOURCED]** Two readings fit the one data point: a cap on virtual rows (2,560), or on the allocation (6,553,600 B). They predict different outcomes:
  - a row cap: widths grow freely (A-C: N stays 5); any height above 512 gives `floor(2,560 / H)` = 4 buffers (D-F: **the flip core is not started**, `am_fb_rpi4.c:604`);
  - a byte cap: any growth gives 4 buffers (A-F);
  - another limit: unknown.
- **If N < 5 the shipped image falls back to R0543's double buffer and tearing returns** (the thing R0546 fixed, R0510-B closed). The window is not sufficient reason to reopen that. **The release must therefore (i) read the grant before anything else on the board (the shipped status line prints `flip: on n=` and `fmis`; `main.c:2060-2067` prints the grant at start) and (ii) say in the amendment what the image does if N < 5** (Q3). The cheapest cure under a byte cap is a smaller geometry at 5 buffers, which is the status quo; the only other cures are an ADR-0084 amendment (N >= 4, whose D4.1/D9 maths was done for five) or a different pixel format (R0441's RGB565 was rejected for exactness).
- **No host test can establish the cap**; only a board boot can. A request cannot be probed on the host (`mbox` is the firmware's).

## 5. Costs (question 4)

### 5.1 Fill cost [computed; the machine part of the per-line cost is unchanged]

- Per field the sink does 2 x W x lines stores (D3's rule, LACE clear) and W x lines LUT loads, in `fb_on_line`, **on core 0 in the drain** (`docs/adr/0079-cores-allocation-and-schedule-contract.md:128`, "Stay on core 0": "presentation (`on_line`, `on_frame` and the log's drain)"). Relative stores in 4.1: A 1.10, B 1.12, C 1.15, D 1.11, E 1.23, F 1.27.
- **The presentation log's copy** (`am_bus.c:1530-1540`) also grows with the range: a `memcpy` of `win_pers x 2` bytes on each windowed row on the bus core: 1,280 B per row now; 1,428 B (B), 1,472 B (C) per row, and 283 rows instead of 256.
- **Projection from the project's own readings, not a measurement:** ADR-0058 D4 puts the whole draw at "7-8 capacity points" (125 `none` against 117/118 direct) for 283,296 stores and read a 1.16x increase as "about one point". Scaling that: **B or C about +1 point, E or F about +2 points** of capacity [computed from 7.5 x (ratio - 1) / 1; the same caveat D4 gives: one point is an order of magnitude inside R0460's 6.3 % image variance]. The bars that existed: ADR-0056 D8.6 capacity >= 115 and busy+output >= 1.15x; the shipped image's own reading is `ratio=100` on the status line.
- **The board line budget.** The tripwire (`T <= 96,450` cycles on the heaviest phase of *Capricorn One*, `t` = 185-200 s, with `throttled` = 0) was read at R0542 and is **closed** (state file: R0542 (b) and (c) PASSED, R-GNG-TRIPWIRE met). It does not guard this release. But the sink runs on core 0, the same core as the bus process, so the stores add to core 0's line. **No measurement of core 0's headroom on the shipped image exists in this Gate** [UNSOURCED: the T reading belongs to the K image]. R0544 left the tool (the speedup reading with its second reader) and R0546's sitting (b2) read the speedup "UNAMBIGUOUS" on the shipped image; the new image changes the shipped image again (R-ACC-REPEAT, ADR-0083 D1.9). **The sitting's ratio and throttle readings are the check**; a loss would show as `ratio` < 100 or `fstall` > 0 on the three titles.
- **The `ratio`/throttle risk is the existing one:** `throttled=0x0` on every status line in the R0546/R0549 captures; `temp_mC` is reported. A few extra points of core-0 load do not change thermal state materially [inferred; not measured].

### 5.2 Clean cost [computed floor; R0548's method]

- Per buffer: bytes / 65,536 x 60-82 us (R0456's floor on a non-drawing stage, `R0456 research_gate0.md:34-38`, via R0548 3.2). 4.1 gives 1.3-1.8 ms (A, B, D), 1.4-1.9 (C), 1.5-2.1 (E, F) against 1.2-1.6 ms now.
- **Audio margin (R0548 3.2):** the DMA chain holds at least 23 ms at `min_fresh_segments` 5; the longest producer gap seen is 14.0 ms; the shipped image's publication clean is **already hook-free** (`am_fb_rpi4.c:1222`, `fb_clean_lines_nohook`, with the cut). 14.0 + 2.1 = 16.1 ms < 23 ms [computed, with R0548's caveats: the clean's cost on a drawing stage is unmeasured and the two events need not coincide]. Positive.
- **Keyboard margin (R0548 3.3, R-KBD-SOTA):** a 16-byte receive FIFO (depth [UNSOURCED]) fills in about 8.6 ms with the mouse in motion, 25.6 ms at the firmware floor; the *State of the Art* gaps are already 11.7-14.0 ms. A clean of 1.5-2.1 ms adds to a gap that already exceeds the mouse-motion bound; the **additional** exposure is 0.1-0.5 ms over today's 1.2-1.6 ms [computed]. It cannot be a pass or a fail from the repo; the sitting's keyboard boot (8) reads the loss counters on the shipped image **with** the new geometry, which is exactly the control R0548's Q4 wanted.
- **Hook-less cleans elsewhere (R-HOOK-L2):** the boot-time whole-allocation clear and the flip-off images' cleans still call the hook (R0548 1.3); their duration grows by the same ratio (the hook is called every 1,024 lines, `am_fb_rpi4.c:186`, so the audio cadence of the hooked clean does not change).

### 5.3 Memory [computed]

- The framebuffer is the firmware's allocation (`am_fb_rpi4.c:fb->base = bus & 0x3FFFFFFF`), **not** `.bss`: no linker or `.bss` change [read: `link.ld` has no framebuffer region]. The GPU-side size is 5 x bytes/buffer in 4.1 (granted) or 6 x if the firmware grants six: 6.55 MB now; 7.2-8.3 MB for A-F. **No record of `gpu_mem` exists in the tree** (`grep gpu_mem` over the repo: no hit); the firmware's default is not quoted here. Whether the allocation succeeds is the grant risk (4.4).
- The boot clear of the whole allocation (`:619-638`) is one pass over `fc_nbuf x height` rows: 7.5 MB at B against 6.55 MB, once at boot.

## 6. The ADR route (question 5) [inferred; what he ratifies]

**Recommendation, not a decision: an Amendment A3 of ADR-0058** (A1 and A2 exist; A2 is the interlace amendment at `docs/adr/0058-display-fidelity-mapping.md:405`; a number may already be taken, Gate 1 checks), short, with in-place annotations. It is an amendment, not a new ADR, because it re-decides ADR-0058's own D1 and closes its own D6.2.

| decision | what changes |
|---|---|
| **D1** (the rectangle) | the rectangle is the one chosen in Q2/Q3, still FIXED in beam coordinates (the rule "not the program's DIWSTRT/DIWSTOP" stays: a presentation that resized itself would be its own defect); "No border is added" narrowed to "none is invented" (4.2 b) |
| **D3** (the geometry) | the framebuffer W x H, the row rule `2*(vpos - FIRST_LINE)`, the discard figures ("268 of the 908 periods ... 56 of the 312 lines" are re-stated), the virtual height and byte figures (2,621,440 B for a double buffer; here 5 buffers) |
| **D4** (the cost) | the table recomputed (stores, clean, allocation); the bars (capacity >= 115, busy+output >= 1.15x) are **re-read, not re-bound**, and the replicas follow the constants or the reading is VOID (R-PO stage); the "bar check, not attribution" wording stands |
| **D6.2** (residual: no border, overscan clipped) | **closes** for the measured windows; re-opens for any window beyond the new rectangle with the same trigger; says which windows remain clipped |
| **D6.5** (blanking unsourced) | stays unsourced; the left edge is declared as a measured decision, not a sourced fact; "Nothing in D1-D3 depends on any of it" is **no longer true for the left edge** and the sentence is amended |
| **D6.6** (firmware scale) | re-stated for 1280 x 720 @ 50 Hz (R0510-A) with the measured outcome of the sitting's photograph; the 1080p arithmetic is history |
| **D6.7** (tear rows double) | row counts if the height changes |
| **D6.8** (the window has one spelling) | the spelling: where the presented rectangle's constants live (7.2) and the guard that pins them |
| **D7** (what Gate 3 verifies on the board) | the granted geometry and **N** (the grant risk), the placement of the rectangle, the bands stage's expected look |
| **A2** (interlace weave) | the row formula's origin (`FIRST_LINE`) |

**ADRs annotated, not re-decided:** ADR-0044 D5 (the sink's geometry; ADR-0058 already amends it), ADR-0052 D2/A1.1/A1.2/A1.6 (the request, the clean's extent, the init clear, the tear rows; all named in ADR-0058's "Amends"), **ADR-0084** (D4.1's "512 rows" and A-1/A-2's "6 x 512 = 3,072 rows, 7,864,320 B": an annotation that N is unchanged **iff the grant holds**; **a decision of his if N < 5**, because D4.1/D9 were derived for five buffers), ADR-0072 A1.D3 (the copy range is the presented rectangle; no machine change), ADR-0081 D8.3 (H/W images declare no window: unchanged).

**What he must ratify (Manifest 6.3):** the rectangle (Q2, Q3), the asymmetry or padding (Q2), what happens if the grant fails (Q3), the close of D6.2 and the amended D6.5 sentence, and the sitting. The annotation of ADR-0084 follows his reading of the grant.

## 7. Identity and tests (question 6)

### 7.1 Images [inferred; none built]

- **Change (bytes):** the shipped image (the Kickstart image with substrate on, flip core and cut on) **certainly**; every image that links `am_fb_rpi4.c` (H, W, K, S, M, G, the bench variants); the calibration image only if it is re-targeted.
- **Stay byte-identical:** `src/machine/*`, `include/aminds/*` **under option beta (7.2)**, `reference/`, the host Oracle's tools (`tools/refexport`, `tools/oracle`), and the *machine objects* of every image (the machine's object code does not read these constants: the grep of the sources that name them lists `src/hal/rpi4/main.c`, `am_fb_rpi4.c`, `am_fb_rpi4.h` and `include/aminds/am_chipset.h` only; `src/machine` has no hit). Gate 1's identity row is R0549's `.text` method: **only the intended hunks differ**.
- **`-DAMINDS_FLIP_CORE=OFF`** keeps reproducing R0543's image only if the geometry change is not applied to it; the amendment must say whether the old geometry stays reproducible by an option (a switch is "not a decision", ADR-0058 H) or the reproduction promise ends (it was R0546's, D8.5).

### 7.2 Where the constants live (a Gate 1 design item the amendment must settle)

- **alpha:** redefine `AM_CHIPSET_PAL_STD_WINDOW_*` (the names say "standard window", which would then be false) in `include/aminds/am_chipset.h`: the include tree and its frozen copy `reference/include/aminds/am_chipset.h` then differ on constants, `check_display_window_spelling.sh` (1) and R0461's `test_display_window.c:93-102` (which **asserts the model's standard window equals the constants**) fail by construction, and the ledger's expectation "nothing in `include/`" is wrong.
- **beta (recommended, inferred):** keep `AM_CHIPSET_PAL_STD_WINDOW_*` as the model's sourced standard window and add the presented rectangle's constants in the HAL (`am_fb_rpi4.h`) as a *derived, declared* superset, with the citation and the measured decision attached. It keeps `include/`, `reference/` and R0461's test untouched, matches D6's own words ("presentation choices of the platform layer, none of them machine behaviour") and Smallest Correct Change. The cost: the spelling guard must name the new constants and the sink, guest call and replicas must be re-pointed (the guard and R17(e) pin identifiers). D6.8's text says the model authors the window and the HAL consumes it "never the reverse": that sentence is about the **standard window** (the model derives it); the presented rectangle is a platform decision, but the amendment must say so.

### 7.3 Frozen checks and tests that pin the crop or the geometry (amended where they live) [read; none run]

- `tests/check_display_window_spelling.sh`: (1) one definition of each STD_WINDOW name in the include header; (3) `BANNED='258|897|299|640'` (`:68`) over `src` and `include`: **any literal 640 in the HAL fails it** (including `640u` in new constants unless named); (4) the sinks name all four constants; `NCROP >= 4` references in `main.c` (`:93-97`). Amended with the new names.
- `tests/check_component_observation.sh` R17 (e) (2)-(3) (`:2843-2856`, `:2997`): `guest_set_present_window(FIRST_LINE, LINES, FIRST_PERIOD, PERIODS)` in that order, `colour[x + FIRST_PERIOD]` in `fb_on_line` twice, the guards `vpos < FIRST_LINE` and `win_row >= LINES`.
- `releases/R0461_Display_Fidelity_Mapping/tests/host/test_display_window.c:93-102`: the model's open periods are 258..897 and lines 44..299 (pinned to the model: stays valid under beta).
- `releases/R0532_Window_Copy/tests/host/{pict_window.c, measure_di_assumptions.c, mutate_window_check.sh}`: the copy range from the four constants (`pict_window.c:10-19`); assumption (2) "units >= 898" (here 908 measured, 2.3).
- `releases/R0546_Flip_Core/tests/host/test_fb_flip_core.c:30` (**six buffers of 512 rows x 2,560 bytes: literals**), `flip_cut_pict.c:23, :69` ("over the 512 x 640 buffer"), `check_publish_clean.sh` (no geometry).
- `releases/R0542_Denise_Core1_Board/tests/host/test_bf_e2e.c:108-109, :178` (the end-to-end hash test applies the window): the hash is whole-row, the window only crops its sink; its assertions need no value change if it names the constants.
- `tests/check_board_hash.sh`, `check_interlace_gating.sh`, `check_flip_mbox.sh`, `tools/check_rpi4_boot_image.sh`: scan `am_fb_rpi4.c`; to be run at Gate 3, I did not read every row (R0548 10 says the same).
- `tests/r0542_frozen_view.py` and the declared pins: an edit of `am_fb_rpi4.c`/`main.c`/`am_fb_rpi4.h` alone re-cuts none (R0548 6.2); `include/aminds/am_chipset.h` edits (alpha) would touch the machine-tree pins (`check_denise_structure.sh`, `check_blitter_structure.sh`, `check_smp_barrier.sh` name that header). Beta avoids it.
- The `verify` target and the Oracle at epsilon = 0 run unchanged; the Oracle is identity-stable (1.2).

## 8. The board sitting (question 7)

**What Francesco looks at, and what is read from the capture** (draft; Gate 1 writes the declared rule before any capture, as R0546 and R0549 did). No board action is simulated here.

1. **The grant, first, in the first minute** (4.4): `flip: on n=5` and `fmis=0`, and the start-up line's `virt_h`. If `n` is not 5 or the flip core is "refused", the boot stops being a picture test: that is the finding, and the amendment's N < 5 clause applies.
2. ***Capricorn One*, the orange screen at t of about 230 s whole** (the finding's reading): the panel's first pixel, the logo's first 24, the "p" whole, with the margin Amiberry shows (hypothesis-grade comparison only); and the scene at **t of about 177-197 s** (fields 8,849-9,892: lines 34-43) if the rectangle includes them.
3. **Nothing else cut or shifted on the three titles**; *State of the Art*'s picture border (left, right, top, bottom) whole to the extent the rectangle allows; *Workbench 1.3*'s screen **as before**, only with more blue around it; the picture **centred or not as decided in Q2** (a photograph with the screen edge and the picture's edges both visible).
4. **No tearing** (his statement; `mix=0`, `fstall=0`, `fmis=0` on every status line: R0546's reading), picture and sound as usual, no stutter (`fifo_empty_drains=0`, `dma_hold_episodes=0`, `dma_late_links=0`, `late=0`, `min_fresh_segments` >= 5: R0548 5.4 P2).
5. **The speed bar:** `ratio=100`, `throttled=0x00000000` on every line; `max_step_cck` and `max_drain_gap_us` recorded against R0549's (575 / 11,730).
6. **The pixel aspect and the scale:** a photograph from which a lores square can be measured (D6.6: "a picture visibly softened" is a trigger).
7. **The keyboard boot Francesco approved** (R-KBD-SOTA; "boot tastiera alla prossima seduta sì"): **one boot of the then-current shipped image on *State of the Art*, the RP2040 connected, keys pressed and the mouse moved during the music**, reading the existing counters (`kbd_present`, `kbd_packets` as proof of traffic, `uart_rx_overruns`, `kbd_seq_gaps`, `kbd_bad_sync`, `kbd_bad_frame`, `in_refused`), no new code. **If the sitting has the new geometry, this boot is the first with it and the control is R0548's "today's image" reading, which no capture has**; Gate 1 decides whether the keyboard boot uses the R0549 shipped image as the control or the new image only (R0548 Q4's question, restated here).
8. **The board Oracle: not required by construction** (1.2), proved on the host by the identity rows. One H boot of *Capricorn One* is available as insurance; recommended off (Q4).

**Boots (draft):** the new image on the three titles (3) + the keyboard boot (1); optionally the control (R0549's shipped image, *State of the Art*, same keyboard script) (1). The write test is not part of it (R-WRITETEST-R0549 is a separate row, declined at R0549).

**A combined sitting with R0551 (Denise scroll, a Reference correction) is possible and is not decided here.** Design points that keep it possible: (a) every reading above is from status-line counters and photographs, independent of the machine's behaviour; (b) R0551 changes the machine (the Oracle re-baseline needs its H boots); R0550 does not; (c) a combined sitting runs **one final image that carries both**, so integration order matters (R0551 touches `src/machine`, `reference/corrections`, `golden/`; R0550 touches `src/hal/rpi4`, `include/` only under alpha); the files are disjoint under beta, and serial integration (Concurrent Release Protocol) applies; (d) R0551's picture check (the dash right of the ribbon in *Capricorn One*, t about 75 s) is on the same title and fits the same boot; (e) if R0550 is read separately it needs its own image on `main` at that time; Gate 1 writes the boot list for both cases. **Who decides: he** (Q5).

## 9. Escalation decision, once (question 8)

**Sonnet for every Gate (0, 1, 2, 3, 4, 5).** Rule 13's test: "genuinely new architecture or new CPU state".
- No new mechanism, cell, worker, core state or protocol: the edit is constants and their consumers, a spelling guard, tests and an ADR amendment. The geometry flows through paths that already derive from the granted values (1.1).
- The pattern is proven: R0461 (the crop), R0532 (the copy range), R0546 (the flip) did the same thing with different sizes.
- The hard part, the firmware's cap, is **an unsourced board fact, not an architectural question**; it is answered by one boot and a rule in the amendment. If Gate 4 returns N < 5 that is a finding returned to Francesco (a decision about ADR-0084), not a reason for Fable; rule 13's second bullet (Fable "for that finding only") would apply only if a subtle machine-behaviour question appeared, which a clamp does not make.
- **Gate 2:** a blind Sonnet review of the amendment against sections 1, 3 and 4 is enough; `gate-architecture-review` is not recommended. **Deviation note:** the invoking session may run later Gates on Opus as it did for R0546 part C and R0549; that would be a recorded deviation under rule 14, not this decision.

## 10. Interactions

- **R0548** (not opened; his words "R0548 Q0: a; boot tastiera alla prossima seduta sì"): R0548's 9 asked R0550 to re-derive its 1.4 and 3.2 for a wider window: done in 5.2. R-HOOK-L2 stays; the clean's duration grows by 0-30 % (4.1).
- **R0551** (Denise scroll, Reference correction): disjoint files under beta; a combined sitting is possible (8).
- **The Components on Cores closure audit** (his order after R0551 in the state file's ledger): R0550 changes the shipped image again; R-ACC-REPEAT (ADR-0083 D1.9) says the closing reading repeats on the final image; the audit should state which image its acceptance reading was taken on.
- **R-CAPRI-LEFTCOL** closes on this release's freeze if the sitting reads the orange screen whole; **R-KBD-SOTA** is read at the same sitting; **R-CAPRI-LINE** is R0551's.
- `ADR-0058 D6.3` (interlace) and `A2`: unchanged except the row origin (6).

## 11. The protocol's two families (`GATE0_RESEARCH_PROTOCOL.md`)

**Family A (completeness).** The AHRM corpus was searched across all 745 nodes for "overscan" (6 nodes, read the hits), "blanking" (all hits listed, read those on display geometry), "horizontal blank/HBLANK" (read), "border" (7 nodes, read), "368" and "283" (the same node, read whole). **Not searched: the RKRM mirror** (`lib_27.html` is quoted from R0461's committed record, not re-read), the Hardware Reference's appendices on ECS (node0085's last paragraph says ECS limits differ; out of scope, OCS only), the Amiga monitor specifications (no admitted source; the 1084S facts are R0461's). The DIWSTRT/DIWSTOP write sweep covered 100 % of CPU and Copper writes of the three runs.
**Family B (weighting).** The three titles' windows are measurements of the Reference-equal machine, i.e. what the programs write (a primary fact about the programs, not about a tube). Whether the tube showed those pixels is a different question for which the AHRM says "may not be visible" and no admitted source says more. Amiberry, the YouTube capture and the photograph are comparisons, **hypothesis-grade**, as the finding says.

## 12. What I could not establish

- **Where horizontal blanking falls in beam coordinates, and whether lores 97-128 (or 113-128) are visible on an original A500 with a period monitor.** The corpus does not say (3.1). The release can only show them, not justify them as a tube fact.
- **The firmware's cap on the virtual framebuffer** (rows or bytes) and whether a wider or taller grant keeps N = 5 (4.4). Only a board boot can say.
- **How the firmware scales a 640 x 512 (or other) framebuffer at 1280 x 720 @ 50 Hz**: aspect-preserving fit, integer, or stretch (4.3).
- **The draw's cost on core 0 on the board** for the new rectangle (5.1): only the ADR-0058 D4 projection exists.
- **The clean's duration on a drawing stage** (5.2) and the PL011 FIFO depth (R0548).
- **Whether SOTA's content at the cut edges is bitplane, sprite or copper colour** (2.3); and whether the top two lines of the Capricorn scene (27, 28) are inside the displayable band (3.1 says no).
- **Whether a scene shorter than 50 fields opens another window** (frames every 50 fields; the DIW write log has no such gap: every register value seen is in 2.2).
- Whether the numbers `AM_CORES_FLIP_CAL` and the bench images hold geometry I did not grep (the calibration image's literals are noted in 1.1).
