# R0461 — Gate 2, Architecture Review, attempt 1 (blind, independent)

**Reviewed:** ADR-0058 revision 1 (`docs/adr/0058-display-fidelity-mapping.md`),
the release document
(`releases/R0461_Display_Fidelity_Mapping/R0461_Display_Fidelity_Mapping.md`),
the Gate 0 record (`docs/research_gate0.md`) and the committed source excerpt
(`docs/sources/ahrm_ch3_display_window.txt`), at `7ee63dde`.

**Model and effort, as configured (§7.2; rule 14).** This review ran on
**Opus 5**, the `gate-architecture-review` subagent's frontmatter default. **No
milestone override is in force:** the Machine Timing design-phase pin is closed
(`CLAUDE.md`, that section's own header), the Platform Output milestone opened
2026-09-12 with no pin, and this repository's `.claude/settings.json` carries a
`permissions` block and nothing else — no `model`, no `fallbackModel`, no
`effortLevel`. `~/.claude/settings.json` likewise carries no `effortLevel` key.
Both files were read, not assumed. No fallback was observed in this session.

**Blind:** the reviewer read the repository only. No author reasoning, no prior
review, no Gate 2 history for this ADR was consulted.

---

## Verdict, first

**FAIL** — three blocking findings. Recommended to Francesco; the Gate is his to
pass (Manifest, *Human and AI Collaboration*; Roadmap §3).

**The direction of the decision is endorsed.** Presenting only the normally
visible window, at the tube's proportions, with no filter and no scanline
simulation, is the right answer to the question the Roadmap reserved, and D5's
"decided, not deferred" is exactly the discipline §7.2 asks for. Nothing below
asks Francesco to revisit his choice of option B.

What fails is the **specification of that choice**, on three counts, each of
which alone would send the release back:

- **B-1.** D3's column map is written in the wrong units. The Display
  Representation the sink receives is **hires-pixel periods, four per colour
  clock** — the standard window is **640 of them, not 320**. The 16/5 map
  (3,3,3,3,4) is therefore not the map that has to be built, and taking 320
  columns would silently halve the horizontal resolution of every hires screen.
  The comparative argument that rejects the 341×256 fallback does not survive
  the correction.
- **B-2.** The ADR's central number, the 1.0667 pixel aspect, is **not
  derived — it is assumed**, and Gate 0's own pre-condition to re-source it
  before ratification is undischarged. D6.5 attributes the aspect claim to a
  source (the AHRM mirror) that does not carry it.
- **B-3.** The one platform observation the whole decision rests on — "the
  firmware preserves the framebuffer's aspect and letterboxes" — is
  **under-determined by the photograph**. At least one live alternative reading
  (integer ×2 scaling) fits the picture at least as well and would make D3 a
  visible regression rather than the improvement the Consequences promise.

Alongside these, nine conditions and seven minors are recorded below.

**What this sends backward.** B-1 and B-3 reach into **Gate 0** (the option
table in `research_gate0.md` §5 and defect 3 in §4 carry B-1's error; §3's
inference is B-3's). B-2 reaches into **Gate 0 §1/§6 and Gate 1**. This is a
revision of the record, not a reopening of the decision.

---

## Findings index

| # | class | one line |
|---|---|---|
| **B-1** | BLOCKING | D3 maps 320 columns; the sink is handed 640 hires periods for the same window |
| **B-2** | BLOCKING | 1.0667 is arithmetic on an unsourced premise; Gate 0's re-sourcing pre-condition undischarged; D6.5 misattributes it |
| **B-3** | BLOCKING | The photograph does not distinguish aspect-preserving fit from integer scaling; the second reading inverts D3's outcome |
| **C-1** | CONDITION | D4's cost figure (3.4×) is a per-line store ratio presented as the cost; the per-field figure is 2.77× and the work profile changes shape |
| **C-2** | CONDITION | D4 omits the per-field cache clean and the init clear, both ×2.755, both ratified behaviour (ADR-0052 A1.1/A1.2) |
| **C-3** | CONDITION | 118 is not anchored: 3 points is 2.6 %, not the 6.3 % variance it invokes |
| **C-4** | CONDITION | Projecting target capacity from a host measurement has two recorded counterexamples in this project and no transfer function |
| **C-5** | CONDITION | The fallback (341×256) is not specified well enough to build, and is not the cheap concession the ADR implies — it is a large net win, which changes the trade |
| **C-6** | CONDITION | The amendment list is incomplete: ADR-0052 A1.1/A1.2 and ADR-0044's shipped comment are amended in fact and not named |
| **C-7** | CONDITION | No bring-up VERIFY list, against the precedent of every display ADR (0044 D4, 0048 D4, 0052 D4); the 2× virtual-height grant can fail silently into the single-buffer fallback |
| **C-8** | CONDITION | The GPU's own scale to the physical mode is unaccounted for; "nothing is resampled" is true of the framebuffer, not of the screen |
| **C-9** | CONDITION | The window constants become a second spelling of machine semantics inside the HAL (§14.3, §16.3) with no single-spelling guard |
| **m-1** | MINOR | "129..449" is a half-open range written as closed, next to "44..299" written as closed |
| **m-2** | MINOR | "the line-copy path" names a path that did not ship (ADR-0048 D5 not-shipped branch) |
| **m-3** | MINOR | PAL publishes 908 periods, not 912; the raw field is 908×313 |
| **m-4** | MINOR | The interlace residual re-homes ADR-0052 D6's C4 without saying so |
| **m-5** | MINOR | D6.2's trigger covers wider/taller windows, not shifted ones |
| **m-6** | MINOR | No *Future implications* section (§7.5, template) |
| **m-7** | MINOR | The release document still reads "Gate 0 in progress"; `specs/` is empty with no README pointing at the ADR (R0456 precedent) |

---

## 1. Citation integrity (§6.4) — every quotation opened

### 1.1 What checks out

| quotation | where | verdict |
|---|---|---|
| Roadmap §Platform Output, "Mapping 320×256 PAL … Named here, not decided here." | ADR:7-11 vs `Aminds_Strategic_Roadmap_v1.4.md:449-459` | **exact**, including the ellipsis's honesty (the elided clause is the §1.5 attribution, which the release document quotes in full at :11-16) |
| §1.5 "preservation of the original interaction experience" | ADR:78 vs `Aminds_Development_Manifest_v1.3.md:218` | **exact** |
| §7.2 as the reason to reject a user switch | ADR:174 vs Manifest §7.2 | **sound**; a configuration switch is indeed not a documented reason |
| $2C81/$2CC1 → lines 44..299 | ADR:30-31 vs `src/machine/am_chipset.c:3775-3777` and `:3779-3786` | **exact**, and the complement rule is the model's own, sourced to node0071 |
| ADR-0040 records the same pair | Gate 0:33 vs `docs/adr/0040-interlace-timing.md:468` | **confirmed** |
| (4/3) ÷ (320/256) = 1.0667 | ADR:75 | **arithmetic correct** (1.06667); the *premise* is B-2 |
| BT.601 59:54 = 1.0926 | ADR:83 | **correct** (1.09259) |
| 256 × 3 = 768; 320 × 16/5 = 1024; 3+3+3+3+4 = 16 | ADR:94-98 | **correct as arithmetic**; the source count is B-1 |
| 341/256 = 1.332, within 0.1 % of 4:3 | ADR:107 | **correct** (1.33203; 0.098 % low) |
| 341 − 320 = 21 doublings ⇒ "one pixel in fifteen" | ADR:109 | **correct** (1 in 15.24) |
| 912/313 = 2.91 | ADR:41 | **correct** (2.9137); see m-3 |
| R0460's 6.3 % image variance | ADR:121 vs `docs/adr/0057-image-layout-policy.md:91` | **confirmed** |
| ADR-0056 D8.6's binding 115 | ADR:120 vs `docs/adr/0056-audio-dma-delivery.md:547-548` | **confirmed** |
| ADR-0044 D5 "units → columns, vpos → row" | ADR:182 vs `docs/adr/0044-hal-display-sink.md:187-189` | **confirmed** |
| ADR-0052 D2's request | ADR:184 vs `docs/adr/0052-real-time-governor.md:56-66` | **confirmed** |

The AHRM excerpt's four quoted sentences are internally consistent with the
model's own derivation and with `am_chipset.c`'s citations, and the mirror's
provenance statement (`ahrm_ch3_display_window.txt:5-16`) is the right shape:
it names the canonical copy, says why it was not reached, says the certificate
was **not** bypassed, weighs the copy against convergent internal evidence, and
bounds what the copy may be used for. **That paragraph is exemplary and should
be the house style.** It is not what fails; what fails is what it is then used
to underwrite.

### 1.2 B-2 (BLOCKING) — the aspect claim has no source, and is attributed to one that does not carry it

**Evidence.**

- `docs/adr/0058-display-fidelity-mapping.md:75` — "**The pixel aspect is
  1.0667** — (4/3) ÷ (320/256)". This is exact **only if the 320 × 256 window
  exactly fills the 4:3 raster.** That premise is stated nowhere and sourced
  nowhere.
- `docs/adr/0058-display-fidelity-mapping.md:156-157` (D6.5) — "**The aspect
  claim rests on a mirror of the AHRM**, the canonical copy being unreachable
  behind an expired certificate." **It does not.** Open the mirror excerpt:
  `docs/sources/ahrm_ch3_display_window.txt:18-35` carries the DIWSTRT/DIWSTOP
  pairs, the 312/256 line counts, the 320-pixel lores playfield, the 640-pixel
  hires line, and "Standard home television screens are best suited for low
  resolution displays." **Not one of those sentences says anything about the
  tube's proportions or about the window filling it.** Under Francesco's ruling
  of 2026-09-06 (ADR-0047 ratification), a citation to a document that does not
  carry the claim is blocking under §6.4 — and this is the misattribution limb
  of it, not the fabrication limb: the document exists, is quoted accurately
  elsewhere, and is credited here with a claim it does not make.
- `releases/R0461_Display_Fidelity_Mapping/docs/research_gate0.md:36-40` — Gate 0
  already found this, in its own words: "This is the fact every option below
  turns on, and it is the one this record does **not** have from a primary
  source: it is arithmetic on the 4:3 tube, and **it must be re-sourced before
  ratification.**" And `:111-113`: "Gate 1 … re-sources the two values this
  record flagged: the standard window from the AHRM itself, **and the 4:3
  assumption behind the 1.0667 pixel aspect.**" Gate 1 re-sourced the first and
  **not the second**. A pre-declared pre-condition to ratification that the next
  Gate silently drops is the Gate 0 protocol's Family-A failure in its plainest
  form (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`, A-ii: a "not read" disposition
  on an on-topic node "is a finding the record must resolve before Gate 2, not a
  status it may carry into it").

**Why it is not pedantry — the number is probably wrong.** The project's own
model has the machine half of the derivation:

- `include/aminds/am_timing.h:111` — a PAL line is **227 colour clocks**;
  `:58` — the colour clock is **3,546,895 Hz**; `:113` — **312 lines** per
  frame.
- `src/machine/am_chipset.c:8553` — a lores pixel is **half a colour clock**.

So a PAL line is 64.0 µs, a lores pixel is 141.0 ns, and the standard window's
320 lores pixels occupy **45.1 µs**. The PAL active line is ~52 µs and the
active field ~288 lines (ITU-R BT.470 — *outside* this project's corpus, which
is exactly the point). On those numbers the window fills ~86.8 % of the 4:3
width and ~88.9 % of the 4:3 height, the window's on-screen aspect is ≈ **1.30**,
and the lores pixel aspect is ≈ **1.04** — **2.6 % away from 1.0667**, in the
same order as the 2.4 % the ADR carefully rejects BT.601 for at :83-85. The ADR
rejects 1.0926 on a stated ground while adopting 1.0667 on an unstated one.

I am **not** asserting 1.04 is the right answer. I am asserting that 1.0667,
1.0926 and ~1.04 are three defensible candidates, that choosing among them
requires the relationship between the Amiga's window and the PAL active raster,
that this relationship is in **no source this release has consulted**, and that
the ADR presents the choice as a derivation ("(4/3) ÷ (320/256)") rather than as
the convention its own third bullet at :86-88 half-admits it to be.

**Remedy (any one of the three, explicitly).**

1. **Source it.** The AHRM's own overscan material in the same chapter 3, and
   the A500 / 1084 documentation, speak to how much of the tube the standard
   window covered. Fetch and disposition them (see C-0 below on the sweep). If
   they settle it, the number stops being an assumption.
2. **Declare it as a convention, and say what it is a convention *about*.**
   Not "4:3 is the standard the sets were built to" (true and beside the point —
   the tube's 4:3 is not in question), but: *"we present the standard window as
   filling a 4:3 frame, which is how an Amiga monitor adjusted the way Amiga
   monitors were typically adjusted showed it; the alternative reading, that the
   window occupies ~87 % × ~89 % of the active raster and therefore has a ~1.04
   pixel aspect, is recorded and rejected because ___."* Then D6.4's residual is
   about a real, named alternative instead of an abstract "better source".
3. **Rewrite D6.5.** As written it is a false attribution. It should read: the
   *window* rests on a mirror; the *aspect* rests on no source at all and is
   resolved by (1) or (2).

Until one of these is done, the release's headline number is unsourced, and
§6.4 blocks.

### 1.3 C-0 (folded into B-2) — the Gate 0 corpus sweep was not performed

`docs/guides/GATE0_RESEARCH_PROTOCOL.md` A-i/A-ii require, for every mechanism
the release decides on, a search of its name across the entire node corpus with
a one-line disposition per node returned. The record contains no sweep, no node
list and no dispositions — on either family:

- **Machine side.** The mirror was unreachable at Gate 0
  (`research_gate0.md:12-14`) but **was reachable at Gate 1**
  (`docs/sources/ahrm_ch3_display_window.txt:3-4`, fetched 2026-09-12). Once it
  was reachable, "DIWSTRT", "DIWSTOP", "overscan", "display window", "aspect"
  and "maximum display window" were never swept across it; one chapter page was
  quoted. That is mechanism **A3** (a chapter-level relevance heuristic standing
  in for a name-level search) — the R0409 founding case, verbatim.
- **Platform side.** `research_gate0.md:52` states what `config.txt` *does* set.
  It never surveys what the firmware documentation says it *could* set. That
  matters directly, because it is the corpus that would confirm or refute
  alternative **(D)** (ADR:170-172) on the platform's own terms rather than on
  one photograph. §14.4-class platform behaviour has an authorized source
  (ADR-0044's ground-truth block names the firmware property-interface
  reference); it was not consulted.

**Remedy:** run both sweeps and record them with per-node dispositions before
Gate 2 is re-attempted. The machine-side sweep is also what discharges B-2's
option (1).

---

## 2. The measurement from the photograph

I opened
`releases/R0454_Audio_DMA_Delivery/tests/target/05-R0454a2_bootA_hand_photo.jpg`
and read it myself.

### 2.1 What the picture supports

- **The band is real and it is wide.** A white rectangle spans very nearly the
  full width of the lit panel, with dark bands above and below of comparable
  depth. Measured on the image as displayed, the band is ≈ 1890 × 645, aspect
  **≈ 2.93**. Against 908/313 = 2.901 (m-3) that is well inside the error of a
  hand-held, visibly keystoned photograph. **The ~2.9 : 1 figure is defensible.**
- **"Stretch to fill" is refuted.** A 16:9 panel filled edge to edge would show
  aspect 1.78. It shows 2.93. Whatever the firmware does, it is not ignoring the
  framebuffer's shape.
- **"No scaling at all" is refuted.** 912 pixels presented 1:1 on a 1920-wide
  panel would occupy under half the width. The band occupies ~95 %.

So the *load-bearing half* of the Gate 0 inference — **the shape we ask for is
the shape that appears** — is supported, and alternative (C) ("keep the raw
field") and the defect list in `research_gate0.md:71-81` stand.

### 2.2 The picture also corroborates B-1, decisively

This is worth stating separately, because it is the cleanest evidence in the
release and it points the other way from the ADR.

Outside the display window the model emits COLOR00
(`src/machine/am_chipset.c:8548-8552`), which on the Kickstart 1.3 insert-disk
screen is the same white as the window's background — so the window's edges are
invisible, but **the graphic can only exist inside the window.**

- Under the ADR's reading (window = columns 129..449 of 912), the window would
  span x ≈ 307…971 of the band as displayed, and its centre would sit at **32 %**
  of the band — left of centre.
- Under the model's actual emission (window = periods **258…897** of 908 — see
  §3.1), the window spans x ≈ 575…1901 and its centre sits at **63 %** — right
  of centre.

In the photograph the hand-and-disk graphic runs from x ≈ 915 to x ≈ 1450, i.e.
its **right edge lies at period ≈ 680**. Under the ADR's reading that is 231
periods *outside* the window, where nothing but COLOR00 can appear. **The
photograph is only consistent with the 640-period window.** The Gate 0 record's
own defect 3 ("the window occupies roughly a third of the band's width",
`research_gate0.md:79-81`) is refuted by the photograph it is derived from: the
window occupies **70 %** of the band's width, and the picture shows it.

### 2.3 B-3 (BLOCKING) — the picture does not say *how* the aspect is preserved, and the difference decides D3

Two readings fit:

- **(i) continuous aspect-preserving fit.** Scale to the width, letterbox the
  remainder. Predicts the band spans **100 %** of the panel width, with **zero**
  side margin.
- **(ii) integer scaling, ×2.** 912 × 2 = 1824 of 1920 → the band spans **95 %**
  of the width with a **2.5 % dark margin on each side**, and is letterboxed
  above and below. Also aspect-preserving, also matching 2.9 : 1.

**What the photograph shows is dark margin on both sides of the band** — roughly
1.8 % on the left and 2.8 % on the right, the asymmetry consistent with the
visible keystone — of the same shade as the letterbox above and below, i.e. part
of the presented surround and not the bezel. **That favours (ii), or at least
does not exclude it.** My band-height reading (≈ 56 % of the lit panel) sits
between the two predictions (58 % for ×2, 61 % for fit) and separates nothing.

**Why this is blocking and not a curiosity.** The two readings give opposite
answers for D3:

| framebuffer | under (i), continuous fit | under (ii), integer ×2 |
|---|---|---|
| today, 912 × 313 | 100 % of width, letterboxed | **95 %** of width |
| D3, 1024 × 768 | **1440 × 1080** — fills the height, the promised result | ×1 only (×2 = 2048 > 1920) → **53 %** of width, **a picture smaller than today's** |

Under (ii), ADR:178-179's headline consequence — "filling far more of the
display than today" — is **false**, and D3 ships a visible regression bought at
2.77× the output cost. The 341 × 256 fallback fares worse still under (ii)
(×4 = 1364, 71 % of width).

**One photograph of one screen is not a platform model.** Gate 0 says so itself
(`research_gate0.md:66-68`: "an observation of this board with this firmware,
not a documented guarantee") and then treats it as one. It is also the single
fact that closes alternative (D) (ADR:170-172), the one the ADR itself calls
"what closes this door".

**Remedy — cheap, and it must precede the geometry choice, not follow it.**

1. **Ask the documentation** (the firmware property-interface / `config.txt`
   reference, an authorized platform source per ADR-0044's ground-truth block)
   what the firmware's scaler actually does with a physical size smaller than
   the mode, and whether the mode is being set by EDID here. Record it with a
   disposition. This may settle it with no board time at all.
2. **If it does not settle it, settle it on the board in one boot.** The R0436
   bands stage already prints the granted geometry and draws its full extent
   (`src/hal/rpi4/main.c:1029-1035`); a stage that requests the candidate
   geometry and is photographed answers (i) vs (ii) definitively. Per Francesco's
   scarcest-resource rule this must ride an already-scheduled sitting — but see
   C-4/C-5: it must **not** ride R0454's image, which would void D8.6's
   same-image validity rule (`docs/adr/0056-audio-dma-delivery.md:551-556`).
3. **Or make the answer irrelevant** by choosing a geometry whose outcome is the
   same under both readings — which is one more reason to reopen the option
   space (C-5, C-8).

---

## 3. Is the design right and complete?

### 3.1 B-1 (BLOCKING) — the column map is specified in the wrong units

**What the sink actually receives.**

- `include/aminds/am_chipset.h:76-78` — "den_tick emits one 12-bit colour and one
  six-bit planar code **per HIRES PIXEL PERIOD — four per colour clock**".
- `include/aminds/am_chipset.h:1354-1365` — "THE DISPLAY REPRESENTATION'S LINE
  LENGTH, **in HIRES PIXEL PERIODS** … 912 = 4 × 228".
- `include/aminds/am_chipset.h:2759-2763` — `am_display_line_t.colour`, "`units`
  entries … one per period"; "periods actually emitted: 904 / 908 / 912".
- `src/hal/rpi4/am_fb_rpi4.c:575,592` — the shipped draw walks exactly those
  `units` entries, one framebuffer column each.

**Where the window is, in those units.** The window compare is done at the
period's *lores* position, `src/machine/am_chipset.c:8553-8554`:

```c
p = (uint16_t)(2u * hpos + ((q >= 2u) ? 1u : 0u));
in_window = (vertical_open && p >= hstart && p < hstop);
```

With hstart = 129 and hstop = 449 (`:8407-8408`), the open periods are
`u = 4*hpos + q` for `hpos = 64, q ≥ 2` through `hpos = 224, q < 2` — that is
**u = 258 … 897 inclusive, 640 periods.**

**So the standard window is 640 columns of the Display Representation, not 320.**
ADR:57-58 and :92-98 say 320. The consequences:

1. **The specified map is not buildable as written.** 320 → 1024 at 16/5 does not
   describe any operation on a 640-entry source. Whoever builds D3 must invent
   the missing step, which is precisely what a Gate 1 specification exists to
   prevent (§11.1's authority order: code never overrides an approved spec — but
   a spec that cannot be executed hands the decision to the implementer).
2. **The obvious way to make it fit is a fidelity defect.** Reducing 640 periods
   to 320 by taking one of each pair is exact for lores content (both periods
   carry the same colour) and **destroys half the horizontal resolution of every
   hires screen** — the 640-pixel mode the ADR's own committed source describes
   at `docs/sources/ahrm_ch3_display_window.txt:30-31`, that the model implements
   (`include/aminds/am_chipset.h:1294`, `AM_CHIPSET_BPLCON0_HIRES`), and that
   Workbench 1.3 uses. That is a Historical Fidelity loss — §7.3 rank 1 —
   introduced by the platform layer, which is exactly what §21.3's "the display
   system must not bypass the recreated video hardware model" is there to stop.
3. **The argument that rejects the fallback collapses.** ADR:106-110 rejects
   341 × 256 because "its column pattern doubles one pixel in fifteen — a visible
   irregularity … where **16/5 is uniform**." At the true granularity, 640 → 1024
   is **8/5**: the nearest-neighbour pattern is **2,2,1,2,1** — two source periods
   in every five get a different width, **40 % irregular**, against the fallback's
   1 in 15. The ADR's quality argument is inverted by the correction. (For lores
   content the *result* is still the intended 3,3,3,3,4 per lores pixel, because
   a lores pixel is two periods — but that has to be *derived*, and it is not
   what the ADR says.)
4. **Gate 0 inherits the error** at `research_gate0.md:79-81` ("roughly a third of
   the band's width"), refuted by the photograph in §2.2 above, and at `:89-99`,
   whose option table costs B and C on the same wrong count.

**Remedy.** Restate D1 and D3 in the Display Representation's own units:

- D1: the presented rectangle is **lines 44..299 and periods 258..897** of the
  emitted line — 640 × 256 — with the lores derivation shown, once, and the
  half-open convention made explicit (m-1).
- D3: specify the horizontal map on **640** source periods, state the resulting
  pattern explicitly, and state what happens to hires content under it.
- Then **re-run the comparison against the alternatives on the corrected
  numbers** — because on the corrected numbers the option ordering changes
  (C-5, C-8).

### 3.2 The fixed window versus the program's DIWSTRT/DIWSTOP — sound

D1's second bullet (ADR:62-65) is right and well argued: the framebuffer's
geometry cannot follow a register the program may rewrite per frame — the model
recomputes the window **every colour clock** (`src/machine/am_chipset.c:8380-8383`),
and a Copper MOVE moves it mid-line. A presentation that resized itself would be
its own defect. Keeping the rectangle fixed in beam coordinates is the correct
call and is properly registered as a residual with a trigger (D6.2). **No
finding.** (m-5: the trigger names wider/taller windows; a *shifted* window —
equally common, and equally visible as off-centre content — is not covered.
One clause.)

D1's last bullet (ADR:70-71) is also correct and verifiable: outside the window
the model emits COLOR00 (`src/machine/am_chipset.c:8548-8552`), so the border is
machine state and not a platform choice. Good.

### 3.3 Vertical ×3, and what happens off the window — mostly sound, incompletely specified

256 × 3 = 768 is exact and the cheapest exact vertical there is. **No finding on
the choice.** But D3 says only "each model line is written to three consecutive
rows" and nothing about:

- **lines outside 44..299** — presumably dropped, but the shipped sink drops on
  `line->vpos >= fb->height` (`src/hal/rpi4/am_fb_rpi4.c:568-570`) and nothing
  else; the new rule (`vpos < 44 || vpos > 299 → drop`, else row = (vpos−44)×3)
  must be written down;
- **short lines** — a PAL line publishes 908 periods, so period 897 always
  exists, but the contract should say what is written if `units` ever falls
  short of 898 (the clear's black, per ADR-0052 A1.2);
- **the mechanism of the row triple** — three independent per-pixel passes, or
  one pass plus two bulk row copies? The two differ by roughly a factor of two in
  cost (C-1), and D4's projection is meaningless without it.

**Remedy:** state all three in D3, or in a `specs/` document the ADR points at
(m-7).

### 3.4 Nearest-neighbour repetition and colour space — the claim is true where it is made, and not where it matters (C-8)

ADR:101-104's claim is correct **about the framebuffer**: repetition indexes the
same LUT entry (`src/hal/rpi4/am_fb_rpi4.c:594`, `g_xrgb_lut[...]`), so every
framebuffer pixel carries a colour the machine produced, and ADR-0050's
byte-identity is untouched. **No interaction defect with the colour LUT.** In
fact the LUT *load* count drops (C-1).

But the framebuffer is not the screen. The firmware scales it to the physical
mode — by 1.40625 to a 1440×1080 picture area, on the (i) reading of §2.3 — and
if that scaler filters, output pixels on screen are blends of colours the machine
never produced. The ADR neither states this nor bounds it. It matters because
**it is the reason given for preferring 1024 × 768 over the fallback**: if the
GPU filters, the ARM-side column pattern's uniformity is largely washed out and
the argument at ADR:106-110 loses most of its force.

**Remedy:** state the GPU's scale explicitly as the last stage of §21.3's
pipeline, say whether it filters (documentation first, board second — the same
two steps as B-3), and if it does, say why the ARM-side pattern still matters.
Note that a framebuffer sized to the display's picture area would remove the
stage entirely; that is C-8's alternative, unconsidered.

### 3.5 Interaction with ADR-0052's flip — works, but the arithmetic is missing (C-2, C-7)

- **Virtual height.** `src/hal/rpi4/am_fb_rpi4.c:241` requests `2 × REQ_HEIGHT`;
  under D3 that is 1536 rows at 1024 × 32bpp = **6,291,456 bytes**, against
  today's 2,283,648 (**2.755×**). Today's grant lands at 0x3E9C0000 with about
  23 MB below 0x40000000, so it is plausible — **and unverified.** If the
  firmware refuses, `double_buffered` stays 0 (`:464-470`), the flip becomes a
  clean-only no-op, and **tearing returns silently** on a UART line nobody is
  watching for. That is a named VERIFY, and there is none (C-7).
- **The per-field clean.** ADR-0052 A1.1 is ratified, target-validated text and
  it states its own range as fact: "The clean walks **1,141,824 bytes, 17,841
  lines**" (`docs/adr/0052-real-time-governor.md:293,327-328`) — which is exactly
  313 × 3648, confirming the arithmetic. Under D3 it becomes 768 × 4096 =
  **3,145,728 bytes, 49,152 lines**, ×2.755, executed **every field** at
  `src/hal/rpi4/am_fb_rpi4.c:687-691`. **ADR-0058 does not mention it.** It is
  not a small term: A1.3 sized the whole clean at ≈ 0.01–0.02× and the register
  row A1.4(b) carries the trigger "a later R-PO reading whose clean's attributed
  share exceeds 0.02×" (`PLATFORM_OUTPUT_MILESTONE_STATE.md:78`) — **D3 is
  odds-on to fire it**, and the ADR should say so and pre-dispose it rather than
  let it fire unannounced.
- **The init clear.** A1.2 zeroes and cleans the whole allocation at every stage
  start (`docs/adr/0052-real-time-governor.md:352-360`): 2.28 MB → 6.29 MB,
  calling the audio drain hook every 1,024 lines. Almost certainly fine; it
  should be stated, not discovered.

### 3.6 The DMA line copy (ADR-0048) — m-2, and it matters more than a wording slip

ADR:114-115 calls the shipped path "**the line-copy path** … the project's
measured hot path". **ADR-0048 did not ship.** Its own status block records the
not-shipped branch: "`dma_path` stays 0 (the direct draw ships, as on `main`)"
(`docs/adr/0048-display-dma-line-copy.md:29-33`), and `main` bears it out — the
sink is a direct per-pixel store loop (`src/hal/rpi4/am_fb_rpi4.c:575-599`) with
no staging buffer and no channel. Likewise ADR-0049's RGB565 did not ship;
`AM_FB_RPI4_REQ_DEPTH` is 32 (`src/hal/rpi4/am_fb_rpi4.h:40`) and the board
granted `912x313@32bpp`
(`releases/R0454_Audio_DMA_Delivery/tests/target/05-R0454a2_bootA_ks_target.log:61`).

Naming the wrong path is a §7.2 accuracy defect on its own, but the reason it is
worth more than a minor is that **R0440 is the precedent that governs D4** (C-4):
it is the release where a change that was obviously cheaper on paper was
measured on the board and was a net loss.

### 3.7 Is 1024 × 768 presentable? — yes as a framebuffer, unproven as a *result*

Nothing in the mailbox path constrains the physical size to a video mode; 912 ×
313 is not a mode either and it presents. The size is set at
`src/hal/rpi4/am_fb_rpi4.c:227-228` and the granted geometry is read back at
`:437-441`, so a refusal is observable. **The question that matters is not
whether it presents but at what size on screen — which is B-3.**

### 3.8 Interlace — sound as a residual, but it re-homes another ADR's item (m-4)

D6.3 registers interlace with owner Platform Output. ADR-0052 D6's C4 already
registered it, explicitly and by name, with **owner "the Historical Boot
milestone"** and trigger "real interlaced software"
(`docs/adr/0052-real-time-governor.md:190-199`). Historical Boot closed
2026-09-10. Re-homing the item to Platform Output is almost certainly right —
but it is an amendment to a ratified ADR and must be recorded as one (C-6), not
performed by silently writing a different owner in a new document.

Worth noting in the ADR's favour, and unstated: a 768-row buffer takes an
interlaced 512-line picture at exactly ×1.5, which is a better landing than most
alternatives.

---

## 4. The cost guard (D4)

### 4.1 C-1 — the cost figure is a per-line store ratio presented as the cost

ADR:115-116: "D3 multiplies its writes by about 3.4 (1024 columns × 3 rows
against 912 × 1)". Per drawn line that is right (3072/912 = 3.37). **Per field it
is not the cost**, because today's path draws all 313 lines and D3 draws 256:

| | today | D3 | ratio |
|---|---|---|---|
| framebuffer stores / field | 313 × 908 = **284,204** | 256 × 1024 × 3 = **786,432** | **2.77×** |
| LUT loads / field | 284,204 | 256 × 640 = **163,840** | **0.58×** |
| clean lines / field (§3.5) | 17,841 | 49,152 | **2.755×** |
| allocation | 2,283,648 B | 6,291,456 B | **2.755×** |

Two things follow. First, 3.4 overstates the store growth by ~23 %. Second, and
more useful, **the work changes shape**: 42 % *fewer* table lookups and 177 %
*more* stores, plus a bulk-copy opportunity for rows 2 and 3 that the ADR does
not specify (§3.3). A cost guard whose input is a single multiplier over an
unspecified implementation cannot be pre-declared honestly.

**Remedy:** state the per-field store, load, clean and allocation figures; state
the row-triple mechanism; and pre-declare the guard against the figure that
actually binds, which is capacity, not a multiplier.

### 4.2 C-3 — 118 is not anchored; the justification contradicts the number

ADR:119-122: "**If the host measurement projects capacity below 118** — three
points above ADR-0056 D8.6's binding 115, the margin R0460's measured 6.3 % image
variance makes prudent". **Three points on 115 is 2.6 %. The variance invoked is
6.3 %, which is 7.2 points.** A margin sized to the stated reason would be ≥ 122.
The number and its justification are inconsistent, which under §7.2 makes 118 a
magic number.

Worse, the direction of the estimate is not encouraging. From the project's own
recorded readings:

- `docs/adr/0048-display-dma-line-copy.md:26-28`: on that image, `none` ×3 = 125,
  and the direct draw read **117/118** — the display draw costs ≈ **7–8 points**.
- `docs/adr/0056-audio-dma-delivery.md:553-554` (R0449 boot 2): `none` 137,
  `+lut+audio` 128, capacity 127 — output costs 9 points including audio.

If the draw's cost scales with stores, ×2.77 adds ≈ **12–14 points**; the clean's
×2.755 adds ≈ **1–3** more. Against a recent capacity of 122–127 that projects
**≈ 108–114 — below the binding 115**, before the 6.3 % image variance is even
considered. This is a first-order estimate across images and I offer it as such,
not as a measurement. But it says the honest expectation is that **D3 fails
D8.6's bar and the fallback ships** — and a release should say that out loud
before it asks for board time, not discover it afterwards.

### 4.3 C-4 — projecting target capacity from a host measurement is not sound here

Three problems, in order of severity.

1. **No transfer function, and two counterexamples in this repository.**
   R0440's DMA line copy was analytically the cheaper path and was a **net loss
   on the board** (`docs/adr/0048-display-dma-line-copy.md:26-33`). R0441's
   RGB565 was "MEASURED and did NOT ship (byte-proportionality refuted on the
   board)" (`docs/adr/0044-hal-display-sink.md:150-152`). And ADR-0052 A1.3
   records the host and the A72 disagreeing outright: R0452 "measured −0.7 …
   −2.2 % **on the host** (host figures; **the A72 reading was flat**)"
   (`docs/adr/0052-real-time-governor.md:404-407`). The one thing this project
   has repeatedly established about its own output path is that off-target
   reasoning about it does not transfer.
2. **The host cannot exercise the terms that dominate.** The cost at issue is
   DRAM store traffic shared with the VideoCore scan-out, plus `dc cvac` cache
   maintenance (`src/hal/rpi4/am_fb_rpi4.c:687-691`) — neither exists on the
   host. A hosted compile of the sink TU is possible (R0442's precedent,
   `CMakeLists.txt:1116-1126`) but it is an **equivalence** harness; timing it
   would measure a different machine's store throughput.
3. **"The frozen method" is a target method.** The frozen R0375 method is the
   board procedure whose "execution [is] Francesco's alone"
   (`docs/roadmap_v1_4_covering_note.md:124`). D4 step 1 says "measures the new
   path **on the host** … with the frozen method". There is no host frozen
   method; the phrase names something that does not exist.

**Remedy — and it can keep D4's intent.** The intent is right: do not spend a
sitting to learn something predictable. Achieve it without the unsound step:

- Replace step 1 with a **stated a-priori projection from the project's own
  recorded target readings** (the arithmetic in C-1/C-2, applied to the pinned
  baselines), pre-declared with its assumptions, and pre-declare **what ships if
  the projection is below the bar** — which on today's numbers is the fallback.
- Keep a host artefact for what the host *can* prove: that the new column map is
  correct (an exact-output test over the 640-period source), not that it is fast.
  That is the same division of labour ADR-0044 D5's host mock already uses.
- Make the target reading the arbiter, on the R-PO stage, with D8.6's validity
  rule — and say explicitly that it rides an already-scheduled sitting **on its
  own image**, not on R0454's, whose D8.6 comparison is only valid on the image
  it was pinned to (`docs/adr/0056-audio-dma-delivery.md:551-556`,
  `:957-961`).
- Add the on-screen obligation: a photograph, inspected before the reading is
  called discharged. D4 asks for a number and never asks whether the picture is
  right — for a *fidelity* release that is the wrong order.

### 4.4 C-5 — the fallback is under-specified, and it is not the concession it is presented as

**Under-specified.** "341 × 256, one row per line, 320 → 341" (ADR:106-110) does
not say: which 21 columns double and where in the line; what the virtual height
is (512); what the source count is (640 periods — so 640 → 341 is a **downsample
that discards 47 % of the emitted periods**, which flatly contradicts D3's own
"nothing is resampled … every output pixel carries a colour the machine actually
produced", and is exact only for lores). As written it cannot be built without a
new decision, which is precisely what a pre-declared fallback exists to avoid.

**Not a concession.** On the same arithmetic as C-1, 341 × 256 costs **87,296**
stores and **5,456** clean lines per field — **0.31× of today**, and 0.11× of D3.
The fallback is not "the cheaper option"; it is a large net *reduction* against
the shipped path. That changes the trade Francesco is being asked to accept:
it is not "quality versus a little speed", it is "a uniform column pattern versus
something on the order of fifteen points of capacity". He should be told that in
those terms.

---

## 5. Scope and boundaries

### 5.1 §28.3 — its own release: yes

The change modifies existing architectural boundaries (ADR-0044 D5, ADR-0052 D2)
and requires new acceptance tests: two §28.3 criteria, and R0461 exists.
**Correct.** The Roadmap reserved this decision for "the first display release"
of Platform Output and this is it; the milestone state file carries it
(`PLATFORM_OUTPUT_MILESTONE_STATE.md:40-49,67`). **No finding.**

### 5.2 C-6 — the amendment list is incomplete

ADR:13-14 names ADR-0044 D5 and ADR-0052 D2. Also amended in fact, and not named:

- **ADR-0052 A1.1** — its ratified, target-validated text states the clean's
  range as a fact (1,141,824 bytes / 17,841 lines); D3 changes it.
- **ADR-0052 A1.2** — the init clear's extent, likewise.
- **ADR-0052 D6 C4** — the interlace item's owner (m-4).
- **`src/hal/rpi4/am_fb_rpi4.h:30-40`** — the comment deriving 912/313 from the
  historical line and field, and the constants themselves; plus
  `src/hal/rpi4/main.c:1032`'s "912x313" and ADR-0048 D1's staging sizing at
  `docs/adr/0048-display-dma-line-copy.md:118,122` (unshipped, but it is the
  precedent record).

A1 itself is the precedent for how this is done properly: an explicit numbered
"Amends" list with in-place annotation at Gate 3
(`docs/adr/0052-real-time-governor.md:286-306`). Per the blast-radius rule, the
list must come from a repository sweep, not from recollection; the sweep above
is a starting point, not a substitute for the release's own.

### 5.3 §14.4 / §21.3 — nothing leaks into the model, with one caveat (C-9)

**Clean.** Every change is inside `src/hal/rpi4/`; `src/machine/` is untouched
(ADR:14, release document :40-42); the sink boundary and the Display
Representation are unchanged; the pipeline order of §21.3 is respected, with the
new mapping sitting squarely in the Platform Output Layer. §15.6 state ownership
is untouched (`sizeof(am_machine_t)` unchanged; the window rectangle is platform
state). §16.2 component isolation is untouched (no engine sees the sink).

**The caveat, §14.3 / §16.3.** The fixed rectangle puts **machine semantics into
the platform layer as constants**: lines 44..299 and periods 258..897 are
Denise's window, derived from register values whose authority lives in
`src/machine/am_chipset.c`. Today the model computes the window in exactly one
place, and ADR-0037 D8 forbids a second spelling on principle. After D3 there are
two, in different layers, with no mechanism to keep them consistent. If the
model's derivation is ever corrected, the platform will keep presenting the old
rectangle and nothing will complain — a textbook §16.3 hidden coupling.

**Remedy:** derive the platform's rectangle from a single documented spelling —
named constants in a header both sides may include, with the AHRM citation
attached (§7.2) — and add a repository check in the style the project already
uses (`tests/check_bus_discipline.sh`, `tools/check_layout_pin.sh`) asserting the
values appear once. Alternatively, keep the duplicate and *justify* it in the
ADR as a deliberate platform constant with its own trigger. Either is fine;
silence is not.

### 5.4 §6.5 — smallest correct change: satisfied

No incidental refactoring; the change is confined to what the decision requires.
D5's refusal to add filtering, and the release document's exclusion of a
configuration menu, are both §6.5-consistent. **No finding.**

### 5.5 §7.3 — does the priority order come out right?

**Yes, in structure.** The conflict is fidelity (proportions) against performance
(2.77× the output cost), and the ADR resolves it for fidelity and then guards the
cost rather than letting the cost decide. That is §7.3's order, correctly
applied, and D4's "the cost is measured before it is accepted" is the right shape.

**But two of the three fidelity claims that carry the order are the ones under
challenge.** §7.3 puts Historical Fidelity first; B-2 says the fidelity figure is
unsourced, and B-1 says the mapping as specified would *cost* fidelity in hires
modes. When the rank-1 term is uncertain, the order does not do its job. Fix B-1
and B-2 and the §7.3 reasoning stands as written.

One genuine §7.3 observation for the revision: the ADR treats the choice between
1024 × 768 and 341 × 256 as fidelity-versus-cost. Once B-1 is corrected it is
partly **fidelity versus fidelity**, and there is at least one option in the
space that dominates on both axes and is not considered —

> **640 × 480.** Exactly 4:3. Horizontally **1:1 with the emitted periods** — no
> column map at all, no repetition, every emitted pixel present exactly once,
> hires included; for lores, perfectly uniform by construction. Vertically
> 256 → 480 = ×1.875, one single row in every eight against seven doubles
> (12.5 % irregular, against 40 % for 1024 × 768's true 8/5 columns and 6.6 %
> for the rejected 341). Cost: **307,200** stores and **19,200** clean lines per
> field — **1.08× of today**, against D3's 2.77×.

I am not proposing 640 × 480 as the answer; the vertical irregularity is a real
cost and Francesco may well prefer the exact ×3 rows. I am recording that the
ADR's Alternatives section (ADR:159-174) does not contain it, nor 1280 × 960
(horizontal exactly ×2, vertical 3.75), nor "size the buffer to the display's
picture area and remove the GPU scale entirely" (C-8) — and §7.5 requires
alternatives *actually considered*. With B-1 corrected the option space has to be
walked again anyway.

### 5.6 Does anything need Francesco beyond ratification?

- **The presentation conventions** (D6.1) are correctly classified as Platform
  Output conventions and correctly put to him. Good.
- **The fallback branch** lets a measurement decide what ships without returning
  to him. There is precedent (ADR-0048 D5's pre-declared not-shipped branch) and
  it is acceptable **provided** the fallback is fully specified (C-5) and
  provided he is told, before he ratifies, that on the project's own numbers the
  fallback is the likely outcome (C-3). Ratifying "1024 × 768 with a fallback"
  while the honest expectation is the fallback would be ratifying the wrong
  sentence.
- **B-3's platform question** needs board time. Under the scarcest-resource rule
  it must ride an existing sitting, and it must not contaminate R0454's image.
  That is a scheduling decision for him, and it should be in the "Decisions for
  Francesco" list. ADR:195-196's "Nothing else needs your time now" is not
  sustainable as written.

---

## 6. What is genuinely new, and the boundary checklist

**Genuinely new:** the platform layer acquires, for the first time, a
**presentation geometry of its own** — a fixed rectangle of the model's output,
and a resampling relation between model units and framebuffer pixels. Until now
the mapping was the identity (ADR-0044 D5: units → columns, vpos → row) and every
subsequent display release changed the *mechanism* while preserving it
(ADR-0048 the transport, ADR-0049 the depth, ADR-0050 the conversion, ADR-0052
the timing and the buffer count). This is the first release in which what appears
on screen is not one-to-one with what the machine emits. That is a new
architectural surface and it justifies both the escalation and a new ADR.

**No new CPU state, no new machine state.** `sizeof(am_machine_t)` unchanged.

| boundary | touched? | how |
|---|---|---|
| §14.2 Layer Responsibility | **yes** | the geometry decision lands wholly in the Platform Output Layer, where it belongs. Correct. |
| §14.3 No Leakage | **yes** | nothing leaks *into* the model; machine semantics (the window's coordinates) leak *out* as platform constants — **C-9** |
| §14.4 HAL Boundaries | **yes** | `src/hal/rpi4/` only, behind the unchanged `am_display_sink_t`; portability preserved (another board's HAL makes its own geometry choice). Correct. |
| §15.6 State Ownership | no | the rectangle is platform state; no machine state added or read |
| §16.2 Component Isolation | no | no engine sees the sink; the licensed-caller check (ADR-0044 D6) still holds |
| §16.3 No Hidden Coupling | **yes** | the second spelling of the window (**C-9**); and the undeclared coupling to ADR-0052 A1's clean, whose cost scales with a geometry this ADR changes (**C-2**) |
| §21.3 Display Pipeline | **yes** | the pipeline is respected; the GPU's own final scale is an unmodelled stage (**C-8**) |

**Does it need a new ADR (§7.5)? Yes** — a new architectural surface, a new
boundary relation, and two existing ADRs amended. ADR-0058 is the right vehicle
and no second ADR is needed; the interlace and overscan questions are correctly
residuals, not ADRs. The ADR is missing §7.5's **future implications** section
(m-6), which is not a formality here: the natural content is exactly the
interlace ×1.5 landing, the overscan trigger, and what a future non-Pi HAL
inherits.

---

## 7. Verdict

**FAIL**, recommended to Francesco.

**Before Gate 2 is re-attempted, the following must change:**

1. **B-1** — restate D1 and D3 in the Display Representation's units (640 periods,
   not 320), specify the resulting column map and its effect on hires content,
   and re-run the comparison against the alternatives on the corrected numbers.
   Correct the same error in Gate 0 §4 defect 3 and §5's option table.
2. **B-2** — either source the 4:3 premise (which requires the Gate 0 corpus
   sweep the record does not contain), or declare it as a convention against the
   named alternative reading, and rewrite D6.5, which currently attributes the
   claim to a source that does not carry it.
3. **B-3** — establish, from the firmware's own documentation first and one
   already-scheduled boot second, whether the scaler fits continuously or in
   integer steps, before the geometry is committed. Alternative (D) is closed on
   a photograph; close it on the platform's documentation.

**And these conditions must be satisfied in the same revision** (they are not
re-litigations of the decision, they are what makes it buildable): C-1, C-2, C-3,
C-4, C-5, C-6, C-7, C-8, C-9; and the minors m-1 … m-7 applied.

**What I would say to Francesco in one paragraph.** Your choice — the window, at
the tube's proportions, no filters — is the right one and nothing here disputes
it. But the document that implements it measures the picture in the wrong units,
takes its central number on trust, and rests its one platform fact on a single
photograph that will bear a second reading. Two of those three are recoverable
with an afternoon's work and no hardware. The third needs one boot on a sitting
you are already going to have. And when the arithmetic is redone honestly, the
choice you are actually being asked to ratify may be a different and cheaper
geometry than the one on the page — which is worth knowing before you sign it,
not after.

**Authority.** This is a recommendation. Gate 2 is not passed until Francesco
says so (Manifest, *Human and AI Collaboration*; Roadmap §3).
