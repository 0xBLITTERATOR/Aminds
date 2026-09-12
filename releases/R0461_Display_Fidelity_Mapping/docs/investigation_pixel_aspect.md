# R0461 — Investigation: the PAL lores pixel aspect (Gate 2 finding B-2)

**Agent:** `gate-deep-investigation`, run on Fable 5.1 (this subagent's
own frontmatter model; no milestone override applies — this is not the
Machine Timing design phase). **Date:** 2026-09-12. **Scope:** one
question, handed over by the orchestrating session after the blind Gate 2
of ADR-0058 returned FAIL on B-2: *what pixel aspect should Aminds present
an A500 PAL lores pixel at, and on what evidence?* Nothing here modifies
code, the ADR, or the release document; this is input to the ADR's next
revision and its fresh Gate 2.

## 0. Verdict, in five lines

1. **No primary source states a PAL lores pixel aspect, and no source
   supports 1.0667.** The premise behind it — the 320 × 256 window fills
   the 4:3 face — is contradicted by the AHRM itself, which says the
   standard start position *"centers a normal size display, leaving a
   border … around the display window"* (§2 below). 1.0667 is a derived
   number whose premise is false; it must not stand as a derivation.
2. **The only pixel-aspect figure Commodore ever published for PAL lores
   is 44 : 44 — square.** Stated in Commodore's own AmigaMail (Carolyn
   Scheppner, *"Finding the Aspect Ratio"*), and carried by the graphics
   display database (`DisplayInfo.Resolution`, "ticks-per-pixel X/Y", an
   RKRM *Includes and Autodocs* structure). Its NTSC counterpart, 44 : 52,
   agrees with the physical derivation to 1.3 %.
3. **The physical derivation** (Amiga pixel period from the AHRM/project
   constants; PAL active area from ITU-R BT.470-6/BT.601-7) gives
   **≈ 1.040**. Candidates 3 (≈ 1.04) and 4 (1.0926) of the hand-over are
   the *same* derivation: 59 : 54 is the aspect of a 13.5 MHz sample, and
   applied to a 140.97 ns Amiga pixel it yields 1.0396. Also: **59 : 54
   does not appear in BT.601-7** — the ADR's attribution is wrong and
   must be corrected regardless of the decision (Francesco's 2026-09-06
   ruling on misattributed citations).
4. **The honest answer is: a convention, with a defensible range of
   1.00 – 1.04.** The two clean conventions are *Commodore's declared
   geometry* (1 : 1, cleanest citation, integer scaling falls out) and the
   *broadcast-physical geometry* (1.040, cleanest derivation, from outside
   the corpus). They differ by 4 %, which is inside what the reference
   monitor's own user control — the 1084S's rear **Vertical Height** —
   changed from set to set. **Recommendation: declare 1 : 1**, record
   1.040 as the physical alternative, record 1.0667 as rejected with the
   AHRM quotation that rejects it.
5. **Presenting the AHRM's 368 × 283 instead of the window does not
   escape the assumption; it moves it** (the unblanked raster is not what
   a tube showed, its horizontal position is not in the AHRM, and its
   right edge crosses the beam's line wrap). What a tube *did* show and
   the window does not is the **border**; the one border size a primary
   source gives is the AHRM's *"eight low resolution pixels around the
   display window"* (schematic, caveats in §6).

The choice among conventions is a preservation decision and is
Francesco's (release document, "The decision is Francesco's"). This
report gives him the evidence and one recommendation; it does not decide.

## 1. Sources consulted, reachability, and how each is weighed

| # | Source | Locator | Reachability / copy | Weight (Manifest §4.3.1) |
|---|---|---|---|---|
| S1 | AHRM ch. 3, *Playfield Hardware* | mirror `http://www.theflatnet.de/pub/cbm/amiga/AmigaDevDocs/hard_3.html`, fetched 2026-09-12, 121 530 bytes | canonical `amigadev.elowar.com` presents a self-signed/expired certificate over https — **not bypassed**; the same host **serves plain http with a 200 and no redirect**, which was used for S4–S6 (no access control circumvented) | **Ground truth, item 1**. The three hand-over quotations were verified against the mirror; exact wording below (one differs slightly from the summary that was handed over) |
| S2 | RKRM Libraries, ch. 27 *Graphics Primitives* and ch. 3 *Intuition Screens* | same mirror, `lib_27.html`, `lib_3.html` | as S1 | **Ground truth, item 2** |
| S3 | RKRM Devices, IFF appendix, ILBM `BMHD` | `http://amigadev.elowar.com/read/ADCD_2.1/Devices_Manual_guide/node01AF.html` (plain http, 200) | as above | **Ground truth, item 2** |
| S4 | RKRM Includes and Autodocs, `graphics/displayinfo.h` | `http://amigadev.elowar.com/read/ADCD_2.1/Includes_and_Autodocs_3._guide/node05FF.html` (plain http, 200) | as above | **Ground truth, item 2** (an RKRM volume) |
| S5 | AmigaMail Vol. 2, V-11 *"Finding the Aspect Ratio"*, Carolyn Scheppner (Commodore-Amiga Technical Support) | `http://amigadev.elowar.com/read/ADCD_2.1/AmigaMail_Vol2_guide/node00CB.html` (plain http, 200) | as above | **Additional source, reliability high**: Commodore-authored, on the Amiga Developer CD, and it is the document that *explains* what S4's `Resolution` field holds. Not one of the three named manuals, so it is weighed, not assumed |
| S6 | ITU-R BT.470-6 (1998), *Conventional analogue television systems* | ITU's own PDF, `https://www.itu.int/dms_pubrec/itu-r/rec/bt/R-REC-BT.470-6-199811-S!!PDF-E.pdf` | text extracted from the PDF streams with Python (no poppler on this host); ± and + glyphs were lost in extraction, noted where quoted | **Additional source, reliability high** (the standard itself); outside the project's corpus |
| S7 | ITU-R BT.601-7 (2011), *Studio encoding parameters of digital television for standard 4:3 and wide-screen 16:9 aspect ratios* | `https://www.itu.int/dms_pubrec/itu-r/rec/bt/R-REC-BT.601-7-201103-I!!PDF-E.pdf` | as S6 | as S6 |
| S8 | Commodore 1084S Color Monitor Manual (1988) | archive.org OCR text, `https://archive.org/stream/Commodore_1084S_Color_Monitor_Manual_1988_Commodore/…_djvu.txt` | OCR of a scan; only its list of controls is used | **Secondary** (what the machine was seen on), per the hand-over |
| S9 | WinUAE `custom.cpp`, hardwired horizontal/vertical defaults | `https://raw.githubusercontent.com/tonioni/WinUAE/d9a702b536283ea9680cde7c1991b44181120575/custom.cpp`, lines ≈ 443–500 | pinned commit d9a702b5 (2026-09-07) | **Hypothesis-grade cross-check** (Francesco's 2026-09-11 policy) |
| S10 | vAmiga `Core/Infrastructure/Constants.h` | `https://raw.githubusercontent.com/dirkwhoffmann/vAmiga/db1d4e5a4898cf9ec220d4c4620c87ae20a1384c/Core/Infrastructure/Constants.h`, lines 96–113 | pinned commit db1d4e5a (2026-09-10) | as S9 — and S9/S10 **disagree** with each other on blanking (§7) |
| S11 | Project constants | `include/aminds/am_timing.h` (3 546 895 Hz, 227, 312), `include/aminds/am_chipset.h:1354-1365` (four hires periods per colour clock, "approximately 280 ns"), `src/machine/am_chipset.c:7463-7464` ("140 ns is one lores pixel (F-SP3/F-DS4)") | local | already vetted at earlier Gates |

**Unreachable, not circumvented:** English Amiga Board thread *"What are the
'ticks' mentioned in graphics/displayinfo.h"* (`eab.abime.net`, t=53132)
answered 403 behind an access-control page. Not used.

## 2. What the AHRM states — verbatim — and what it does not

### 2.1 The three hand-over quotations, verified against S1

**(a) The border statement.** Under *"Selecting the Display Window
Starting Position"* (text preceding Figure 3-9):

> "Although the coordinates begin at (0,0) in the upper left-hand corner of
> the screen, the first horizontal position normally used is $81 and the
> first vertical position is $2C. The horizontal and vertical starting
> positions are the same both for NTSC and for PAL.
>
> The hardware allows you to specify a starting position before ($81,$2C),
> but part of the display may not be visible. The difference between the
> absolute starting position of (0,0) and the normal starting position of
> ($81,$2C) is the result of the way many video display monitors are
> designed.
>
> To overcome the distortion that can occur at the extreme edges of the
> screen, the scanning beam sweeps over a larger area than the front face
> of the screen can display. A starting position of ($81,$2C) centers a
> normal size display, leaving a border of eight low resolution pixels
> around the display window. Figure 3-9 shows the relationship between the
> normal display window, the visible screen area, and the area actually
> covered by the scanning beam."

Figure 3-9 (ASCII in the mirror) draws three nested rectangles — the beam
area, the *"visible screen boundaries"*, and the display window — and
labels the window **320 × 200** (it is an NTSC figure). The hand-over's
version, *"centers a normal size display"*, is exact but truncated: the
sentence continues with the border. The next section says:

> "A horizontal starting position of approximately $81 and a vertical
> starting position of approximately $2C centers the display on most
> standard television screens."

**(b) 368 lores pixels.** Under *"Maximum Display Window Size"*:

> "Horizontally, the situation is similar. Strictly speaking, the hardware
> sets a rightmost limit to DDFSTOP of ($D8) and a leftmost limit to
> DDFSTRT of ($18). This gives a maximum of 25 words fetched in low
> resolution mode. In high resolution mode the maximum here is 49 words,
> because the rightmost limit remains ($D8) and only one word is fetched at
> this limit. However, horizontal blanking actually limits the displayable
> video to 368 low resolution pixels (23 words). These numbers are the same
> both for NTSC and for PAL."

Table 3-14 repeats: *"max display pixels 368 (low res)"*. Verified.

**(c) 283 lines.** Table 3-13, *"Maximum Allowable Vertical Screen
Video"*, verbatim layout:

```
                              NTSC                 PAL
     Vertical Blank Start     0                    0
      Vertical Blank Stop     $15 (21)             $1D (29)

                              NTSC     NTSC        PAL      PAL
                              Normal   Interlaced  Normal   Interlaced
        Displayable lines
          of screen video     241      483         283      567
                                       =525-(21*2)          =625-(29*2)
```

Preceded by: *"No data can be displayed in the vertical blanking area."*
Verified. Note the arithmetic the table itself shows: 625 − 58 = 567 per
frame, 283.5 → 283 per non-interlaced field.

Also relevant, Table 3-6 (*"Lines in a Normal Playfield"*, introduced by
*"the number of lines required to fill a normal, non-overscan screen"*):
NTSC 200 / 400 interlaced, PAL 256 / 512 interlaced.

### 2.2 What the AHRM does **not** state

- **Any aspect ratio, of a pixel or of the screen.** The word "aspect"
  occurs once in chapter 3, in *"differing only in these aspects"* (dual
  playfields). "4:3" and "square" do not occur in chapters 1 or 3.
- **Where horizontal blanking sits in beam coordinates.** Only its
  *width* is given (368 lores pixels displayable). Vertical blanking *is*
  positioned: lines 0..28, displayable 29..311.
- **A quantitative border for PAL.** The *"eight low resolution pixels
  around"* is said of an NTSC figure, in one sentence, and is not
  consistent with the AHRM's own tables: horizontally 368 − 320 = 48
  (24 a side), vertically 283 − 256 = 27 for PAL and 241 − 200 = 41 for
  NTSC. It describes the *visible screen* (the middle rectangle of Figure
  3-9), not the unblanked raster, and it is schematic.

### 2.3 What follows for 1.0667 (inference, labelled)

The AHRM states that the standard window sits *inside* the visible screen
with a border around it. Therefore the window does **not** fill the 4:3
face, and (4/3) ÷ (320/256) is the pixel aspect of a geometry the AHRM
says did not exist. That is the whole of B-2, confirmed from the primary
source: 1.0667 is not merely unsourced, it is contradicted.

## 3. What Commodore states about the pixel aspect — verbatim

### 3.1 The display database field (S4, RKRM Includes and Autodocs)

```
struct DisplayInfo
{
	struct	QueryHeader Header;
	UWORD	NotAvailable;	/* if NULL available, else see defines */
	ULONG	PropertyFlags;	/* Properties of this mode see defines */
	Point	Resolution;	/* ticks-per-pixel X/Y		       */
	UWORD	PixelSpeed;	/* aproximation in nanoseconds	       */
	…
```

### 3.2 Intuition's copy of it (S2, RKRM Libraries ch. 3, *DrawInfo and the 3D Look*)

> "The information includes such items as aspect ratio (resolution), font,
> number of colors and drawing pens."

```
    struct {    /* from DisplayInfo database for initial display mode   */
	UWORD   X;
	UWORD   Y;
    }           dri_Resolution;
```

### 3.3 The values, and their meaning (S5, AmigaMail V-11, Carolyn Scheppner)

> "The pixel aspect ratio describes the ratio of the width (x Aspect) to
> height (y Aspect) of the pixels in a Screen or ViewPort. In order to
> create a truly What-You-See-Is-What-You-Get graphics display on the
> Amiga, you need to find the pixel aspect ratio of the display mode you
> are using. With the proper aspect ratio, an application can correctly
> display and store ILBM files, can rotate objects properly, and can
> calculate the proper dimensions to draw true circles and squares so they
> appear the same on the Amiga display as they would on some other output
> device, like a laser printer.
>
> Under 1.3 and the original Amiga chip set, relatively few display modes
> were available. Under pre-2.0 versions of the OS, applications can use
> hard-coded values for the X/Y pixel aspect ratio. The aspect ratios for
> the display modes available to the 1.3 system are ( xaspect / yaspect ):
>
>         NTSC Lores      44/52
>         PAL Lores       44/44
>
>         Halve the X aspect for Hires modes.
>         Halve the Y aspect for interlaced modes.
>
> These aspect values are more accurate than the values in the original IFF
> document.
>
> On PAL displays, the pixels of Lores screens and Hires Interlace screens
> are square, as they have an aspect ratio of 44/44 and 22/22,
> respectively. To draw a square 100 pixels wide in one of these PAL modes,
> you could simply draw a square that is 100 pixels x 100 pixels. […]
>
> On an NTSC display, pixels are not square. Pixels on a Lores NTSC screen
> have an aspect ratio of 44/52 (or 11/13). This means that each pixel is
> slightly narrower than it is high."

and, of Release 2:

> "A valid DisplayInfo structure contains the X and Y aspect in the
> Resolution.x and Resolution.y fields. When writing an ILBM under 2.0, use
> these pixel aspects from the display database for the BMHD chunk's
> xAspect and yAspect values."

### 3.4 The "original IFF document" it corrects (S3, RKRM Devices, ILBM `BMHD`)

> "The fraction xAspect/yAspect represents a pixel's width/height. […]
> Typical values for aspect ratio are width : height = 10 : 11 for an Amiga
> 320 x 200 display and 1 : 1 for a Macintosh(tm) display."

(10 : 11 = 0.909 for NTSC lores; S5 revises it to 44 : 52 = 0.846, and
says so.) The RKRM Devices text gives no PAL value.

### 3.5 Two more Commodore numbers that bear on geometry (S2, ch. 27)

> "Normally, these three horizontal display modes have a width of 320 for
> Lores, 640 for Hires or 1280 for SuperHires on both PAL and NTSC machines.
> However, by taking full advantage of the overscan region, it is possible
> to create dispays up to 362 pixels wide in Lores mode, 724 pixels wide in
> Hires or 1448 pixels wide in SuperHires."

> "The fact that many monitor manufacturers set their monitors to overscan
> the video display normally limits you to showing only 16 to 320 pixels
> per line in LORES, 16 to 640 pixels per line in HIRES, or 16 to 1280
> pixels per line in SUPERHIRES."

> "Possible NTSC values for DyOffset range from -23 to +217 (-46 to +434 if
> the ViewPort is interlaced), PAL values range from -15 to +267 (-30 to
> +534 for interlaced ViewPorts). Possible values for DxOffset range from
> -18 to +362 (-36 to +724 if the ViewPort is Hires, -72 to +1448 if
> SuperHires), when the View is in its default, initialized position."

Inference, labelled: the PAL DyOffset range **−15 .. +267** relative to
the standard VSTART 44 spans lines **29 .. 311** — exactly Table 3-13's
displayable band (VBSTOP $1D = 29 to the last line of a 312-line field).
NTSC −23 .. +217 spans 21 .. 261, exactly its $15 = 21 to 261. **Two §4.3.1
sources agree on the vertical geometry to the line.** Horizontally the
RKRM's 362 (ch. 27) and the AHRM's 368 (ch. 3) differ by 6 lores pixels
(1.6 %) — a discrepancy inside Commodore's own documents, noted, not
resolved.

## 4. The physical derivation, from the standards (additional sources)

**Amiga side (S11, vetted):** colour clock 1 / 3 546 895 Hz =
281.937 ns; lores pixel = half of it = **140.968 ns**; hires period =
70.484 ns; line = 227 CCK = **63.9996 µs**. 320 lores pixels =
45.110 µs; 368 = 51.876 µs; 227 − 184 = 43 CCK of blanking = 12.12 µs.

**PAL side (S6, BT.470-6):** Table 1: *"Number of lines per picture
(frame) … 625"*, *"Field frequency, nominal value (field/s) … 50"*,
*"Line frequency … 15 625"*. Table 1-1 (625-line systems B, B1, G, H, I,
D, D1, K, K1, L): *"H Nominal line period (µs) … 64"*; *"a Line-blanking
interval (µs) … 12 [±] 0.3"*. Table 1-2: *"j Field-blanking interval …
25 H [+] a"* (bracketed glyphs lost in extraction). Hence the nominal
active line is 52 µs and the active field is 312.5 − 25 = 287.5 lines.

**What is 4:3 (S7, BT.601-7):** the Recommendation's title is *"Studio
encoding parameters of digital television for standard 4:3 and wide-screen
16:9 aspect ratios"*; *"It includes a 13.5 MHz sampling rate for both 4:3
and 16:9 aspect ratio images"*; *"Number of samples per digital active
line: luminance signal 720"*. The digital active line (720 samples =
53.33 µs) is deliberately wider than the analogue active line (52 µs =
702 samples); the 4:3 picture is the analogue active area. **The strings
"59/54" and "59:54" do not occur anywhere in the extracted BT.601-7
text.** 59 : 54 (1.0926) is a downstream convention approximating
(4/3) · 576 / 702 = 1.0940; the ADR's "BT.601's 59:54" attributes to the
standard a number it does not contain.

**Derivation** (assumption stated: a correctly adjusted 4:3 tube shows the
standard's active area as 4:3, overscan cropping both axes alike):

pixel aspect = (140.968 ns / 52 µs) · (4/3) ÷ (1 / 287.5) = **1.039**
(1.040 with 51.95 µs, 1.041 with 288 lines). The same via 13.5 MHz
samples: an Amiga lores pixel is 1.9031 samples; 1.9031 · (59/54) / 2
(non-interlaced lines are two frame lines tall) = **1.0396**. So the
hand-over's candidates 3 and 4 are one candidate, and 1.0926 was a unit
error (the aspect of a 13.5 MHz sample, not of a 7.09 MHz Amiga pixel).

**Cross-check on NTSC**, where Commodore's number can be tested: 139.68 ns
/ 52.66 µs · (4/3) · 242.5 = **0.858**; Commodore's 44 : 52 = 0.846
(−1.3 %); the 1985 IFF 10 : 11 = 0.909 (+6 %). Commodore's revised NTSC
value is physically right to about one percent, which is what makes its
PAL value credible as a considered statement rather than a convenience.

**Why Commodore's PAL 1.000 and the physical 1.040 differ** (inference):
the Amiga blanks more of the field than the standard (283 lines unblanked
against 287.5) and less of the line (S9's hardwired Denise blanking gives
375–376 lores pixels unblanked = 52.9 µs, against 52 µs). If one takes the
*Amiga's own unblanked raster* as the 4:3 picture, (4/3) ÷ (376/283) =
1.004 — square within half a percent. If one takes the *standard's active
area* as the 4:3 picture, 1.040. A tube honours neither: its deflection
amplitude is set by its pots. That is the 4 % between the two conventions,
and it is exactly why there is no single right number.

## 5. What the reference monitor adds (S8, secondary)

The 1084S manual's control list, verbatim: front *"(1) Horizontal Position
— Centers the image horizontally, from left to right."*; rear *"(8)
Vertical Height — Adjusts the image height on the screen. DO NOT use a
screwdriver to make any adjustments; use a plastic adjustment tool only."*
There is no user width control. *"The Commodore 1084 is a full-color, 13
inch monitor"*. Inference: the height of the picture — and therefore the
pixel aspect on any given 1084S — was a per-set user adjustment; the
monitor documentation cannot fix a number, and any convention inside a few
percent is "what the machine was seen on". The OCR text I have does not
state "4:3"; I do not claim it from S8.

## 6. Weighing the candidates

| candidate | derivation | premise | premise's status | verdict |
|---|---|---|---|---|
| **1.0667** | (4/3) ÷ (320/256) | the window fills the 4:3 face | **contradicted by AHRM ch. 3** ("leaving a border … around the display window"; Figure 3-9's three nested rectangles) | reject as a derivation; only adoptable as a bare convention, and then it is not "the original's proportions" |
| **1.0256** | (4/3) ÷ (368/283) | the Amiga's unblanked raster is the 4:3 picture | AHRM gives 368 and 283, but not that they bound a 4:3 area; it is the analogue premise applied with the Amiga's 283 lines in place of the standard's 287.5 | AHRM-only in its *numbers*, not in its *premise*; less exact than 1.040, not more |
| **1.040** | Amiga pixel time × PAL active area | the standard's active area is the 4:3 picture, cropped alike on both axes by overscan | the standard's own definition (S6, S7); outside the corpus; verified on NTSC against Commodore's 44:52 to 1.3 % | the **physical** convention; needs a non-integer horizontal factor |
| **1.0926** | 59 : 54 | — | a 13.5 MHz sample's aspect; misapplied to an Amiga pixel, and misattributed to BT.601 | not a candidate; collapses into 1.040 when applied correctly |
| **1.000** | none — declared | — | **Commodore's own published value** for PAL lores (S5), the value the display database reports (S4), the value 1.3-era software was told to hard-code | the **declared** convention; cleanest citation; integer scaling |

On the hand-over's three questions:

**Q1 — best supported, and by what.** No candidate is *established*; the
best-supported *statements* are (i) the AHRM's, that the window is
bordered (kills 1.0667), and (ii) Commodore's, that PAL lores pixels are
44 : 44 (S5, S4). The best-supported *derivation* is 1.040 (S6/S7/S11).
The Manifest's priority order puts the Commodore statement above the ITU
derivation; the physical derivation is what tells us the Commodore
statement is not arbitrary (it is 4 % from the physics, in the same
direction as its NTSC sibling's 1.3 %).

**Q2 — is it a convention?** Yes. The defensible range is **1.00 – 1.04**.
The cleanest derivation is 1.040 (three sourced numbers and one stated
assumption). The cleanest declaration is 1 : 1 (Commodore said so, in a
document whose purpose was to tell developers exactly this). Whichever is
chosen must be **declared against the other**, with the 4 % named, and
against 1.0667 with the AHRM sentence that excludes it.

**Recommendation:** declare **1 : 1**, for three reasons that the ADR can
state without inventing anything — it is Commodore's own number for this
mode; era software that drew "true circles" on PAL was told to draw them
round in pixels, so 1 : 1 shows that software as its authors were told it
would look (§1.5's "original interaction experience"); and it removes D3's
column pattern entirely (window × 3 = 960 × 768, window × 4 =
1280 × 1024, both exact, both inside 1920 × 1080). 1.040 stays recorded as
the physical alternative; if Francesco prefers the physics to the
declaration, that is a legitimate preservation choice, 4 % wider, and it
re-enters the non-integer horizontal factor with the cost Gate 2 already
weighed.

**A consequence for the ADR's own words:** D2's *"Square pixels would
present every Amiga screen 6.7 % too narrow — a circle drawn by the machine
would not be round"* is unsupported and, by Commodore's own statement,
false for PAL lores: a circle the machine's software drew round in pixels
*is* round at 1 : 1 and 4 % wide at 1.040. Francesco's "B" — *present the
window at the original's proportions* — is therefore **not** a choice
against square pixels; for PAL lores the original's declared proportions
*are* square. This should be put to him in those words when the revised
ADR is handed over.

## 7. Q3 and Q4 — geometry facts, and the 368 × 283 question

### 7.1 Vertical placement — sourced

Displayable lines **29 .. 311** (AHRM Table 3-13, VBSTOP $1D), confirmed
by the RKRM's PAL DyOffset range −15 .. +267 (§3.5). The standard window
(44 .. 299) sits **15 lines below the top of the displayable band and 12
above its bottom** — not centred; 1.5 lines low. Emulators put VBSTOP at
25 (S9: *"25 RVB_P ([VBSTOP] PAL)"*) or 26 (S10: `VBLANK_MAX = 0x19`);
both are hypothesis-grade, both differ from the AHRM's 29, and the AHRM's
value is the one to use.

### 7.2 Horizontal placement — **not sourced**

The AHRM gives the displayable *width* (368; the RKRM says 362) but not
its position. The only positions available are emulator-grade:

- S9 (WinUAE, pinned): *"Denise/Lisa (in lores pixels) 0x0f 15 HBLANK
  start (OCS) = 7.5 CCK; 0x10 16 HBLANK start (ECS/AGA) = 8.0 CCK; 0x5d 93
  HBLANK end (OCS/ECS/AGA) = 46.5 CCK"*, and, in Agnus CCKs, *"0x12 18 SHS
  ([HSSTRT] horizontal sync start)"*, *"0x23 35 RHS ([HSSTOP] horizontal
  sync end)"*. In DIW lores-pixel coordinates that is blanking 15 .. 93,
  unblanked 94 .. 453 and 0 .. 14 → **375 pixels**; left border of the
  standard window 129 − 94 = **35**, right border **20** — the window sits
  about 7 pixels right of the unblanked centre.
- S10 (vAmiga, pinned): `HBLANK_MIN = 0x12`, `HBLANK_MAX = 0x23` with the
  comment *"According to 'Amiga Intern', DMA cycle $0F is the first and
  $35 the last cycles inside the HBLANK area. However, these values seem
  to be wrong. According to the Agnus schematics, the first HBLANK cycle
  is $12 and the last cycle is $23."* — the interval S9 labels as
  *sync*, not blank. **S9 and S10 disagree**; the AHRM's 368 (43 CCK
  blanked) is close to S9's 39 CCK and far from S10's 18 CCK, so S9 is
  the more credible of the two, but neither is evidence of the Manifest's
  grade.

### 7.3 The line wrap — a fact that bears on any rectangle wider than the window

Inference from S9's positions and the model's line structure: horizontal
sync falls at CCK 18–35 of the model's line N, so the tube's sweep for one
row begins after blanking (≈ CCK 47 of line N), runs to CCK 226, and
**continues into CCK 0–7 of the model's line N + 1** before the next
blanking. The rightmost ≈ 15 lores pixels a tube showed on a row are the
*first* periods of the following Display Representation line. The standard
window (129 .. 448 = CCK 64.5 .. 224) lies wholly inside line N, which is
why D1 as written never meets this; **any presented rectangle extending
past lores pixel 453 must stitch the next line's head onto this line's
tail**, and its right edge rests on S9's hypothesis-grade blanking
position. Even the AHRM's 8-pixel border reaches 456, three pixels past
the wrap.

### 7.4 Interlace and the A500's output

AHRM Table 3-6 (PAL interlaced 512 lines to fill "a normal, non-overscan
screen") and RKRM ch. 27 Figure 27-4 (*"Same physical space as used by a
200-line (256) PAL), noninterlaced display"*) place the interlaced field
in the same physical height, and S5 says *"Halve the Y aspect for
interlaced modes"* — consistent with any of the conventions and not
discriminating among them. Nothing in S1–S8 about the A500's RGB output
bears on the aspect: the geometry is the monitor's (§5).

### 7.5 Q3 — present 368 × 283 (736 periods × 283 lines) instead of the window?

**Not recommended, and the reason is the AHRM's own Figure 3-9.** The
368 × 283 rectangle is the *unblanked raster* — the outermost of the three
rectangles — and the AHRM says of it that *"the scanning beam sweeps over
a larger area than the front face of the screen can display"*. Presenting
it shows *more* than any tube did. Its aspect *"derived from the AHRM's own
numbers"* still needs the premise that those numbers bound a 4:3 area,
which the AHRM does not say (§6, row 2). Its horizontal position is not in
the AHRM (§7.2), and its right edge crosses the wrap (§7.3). It would
therefore replace one unsourced premise with three.

**What Q3 gets right** is that a tube showed a **border** (COLOR00 outside
the display window) and D1 shows none. If the ADR wants the border, the
one size a primary source gives is the AHRM's *"eight low resolution pixels
around the display window"* — window + 8 lores pixels a side and + 8 lines
top and bottom = **336 × 272** in beam coordinates 121 .. 456 × 36 .. 307
— entirely inside the displayable band vertically (29 .. 311), and 3
pixels past the wrap horizontally (§7.3), so the right margin would be 5
pixels from this line plus 3 from the next, or 5 by a documented
truncation. Caveats to declare with it: the sentence is schematic, written
of an NTSC figure, and its vertical unit ("pixel" = one non-interlaced
line) is an inference. Under 1 : 1, 336 × 272 × 3 = 1008 × 816 fits a
1080-line display; × 4 = 1344 × 1088 does not.

## 8. What changes — concrete recommendations for the ADR's next revision and its Gate 2

1. **D2:** delete the derivation. Replace with a declared convention and
   its two citations (S5 verbatim; S4 `Resolution` "ticks-per-pixel"),
   the physical alternative 1.040 with its derivation and its stated
   assumption (S6/S7/S11), and 1.0667 listed under Alternatives as
   *rejected because the AHRM says the window is bordered* (quote (a) of
   §2.1). Correct D2's "6.7 % too narrow" sentence.
2. **Blocking-class correction, independent of the choice:** remove the
   attribution of 59 : 54 to BT.601 (D2 and Alternative B′). BT.601-7
   states 720 samples at 13.5 MHz for 4:3; 59 : 54 is not in it.
3. **D3/D4:** if 1 : 1 is adopted, D3 becomes integer scaling (× 3 →
   960 × 768 or × 4 → 1280 × 1024 for the window; 1008 × 816 with the
   8-pixel border at × 3) with no column pattern, and D4's write-count
   arithmetic and fallback must be re-derived for the new geometry
   (960 × 768 = 0.74 M pixels, 1280 × 1024 = 1.31 M, against today's
   912 × 313 = 0.29 M). If 1.040 is adopted, D3's column-map machinery
   stays and Gate 2's cost findings stand.
4. **D1:** decide the border explicitly — none (D1 as is), or the AHRM's
   eight pixels (§7.5) with its caveats and the wrap rule (§7.3). Do not
   adopt 368 × 283.
5. **D6.4's residual** stays, reworded: the trigger is *a primary source
   that fixes the horizontal blanking position in beam coordinates, or a
   Commodore source that revises 44 : 44*. Add the S9/S10 disagreement
   and the 362-vs-368 discrepancy to the register as disclosed residuals
   with owner Platform Output.
6. **Sources folder:** commit the verbatim excerpts this report relies
   on (the §2.1 passages of S1 beyond what `ahrm_ch3_display_window.txt`
   already holds; S5 in full; the S4 structure; the two S2 passages of
   §3.5), with the same provenance note the existing excerpt carries.
7. **Process:** the revision changes D2's number, D3's mechanism and D4's
   arithmetic — a fresh blind Gate 2 on the revised ADR, not a patch to
   the failed one. This is not a Gate 2 *architecture* question in the
   sense of the escalation protocol: nothing in `src/machine` or the
   Display Representation changes; it is the ADR's own content.
8. **Hand to Francesco, in his terms:** *"B" is satisfied by square pixels
   for PAL lores, because square is what Commodore declared the original's
   proportions to be; the physical alternative is 4 % wider; 1.0667 was
   never either.* The choice between the declared and the physical
   convention is his; this report recommends the declared one.

## 9. Limits of this investigation, stated

- The AHRM and RKRM texts come from a mirror and from the canonical host's
  plain-http service, not from the printed books; the release already
  records that caveat for the AHRM, and it now extends to the RKRM
  passages quoted here. Nothing in this finding turns on wording finer
  than the quoted sentences.
- The ITU texts were machine-extracted from PDF streams; the numbers
  quoted (625, 50, 15 625, 64, 12 ± 0.3, 25 H, 720, 13.5 MHz) were each
  read in context; the ± and + glyphs were lost and are restored in
  brackets.
- The horizontal blanking position rests on emulator source (S9), which
  the project admits as hypothesis-grade only; §7.2–7.3 are marked as
  such and nothing in the recommendation depends on them except the
  border option's right edge.
- Nothing was run on hardware; no photograph was re-measured.
