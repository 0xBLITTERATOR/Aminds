# R0439 (Denise out-of-window fast path) — Gate 0 research record

**Status:** COMPLETE 2026-09-06. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md` (both families; every
checklist item answered below by an artifact, not prose). **Milestone:**
Custom Chipset — the Real-Time Fidelity Recovery track, RTF-3 open;
the first release of ADR-0047's ratified recovery order (D5). **Owner of
the design question:** the Denise ADRs (ADR-0037/0038/0039) and
ADR-0042, which this release amends (a D3' guard). **Model in force,
read from the settings files:** project `.claude/settings.json` —
`permissions` only, no pin; the session runs on **Fable 5.1**, set by
Francesco himself via `/model` during this session (a session-start-
class choice, not a mid-session request); Gates 0 and 1 on it — **a
rule-13 deviation** (rule 13's third bullet keeps Gates 0, 1 and 5 on
Sonnet even in an escalated release), **recorded under rule 14**, as
ADR-0042's own header records R0433's; Gate 5's model to be stated when
it runs; Gates 2 and 3 on **Opus** through the subagents' frontmatter
(rule-13 escalation as R0433, recorded under rule 14 in the release
document).

## Scope researched

Under what exact condition the four hires periods of one colour clock
of the Denise engine produce, in steps 4, 5 and 5c of the per-period
pipeline (window compare, sprite merge, collision), outputs that are
constants of one register — so those steps can be skipped and their
constants written, with **no observable difference at any instant**:
identical Display Representation lines (colour, planar code, sprite
presence), identical CLXDAT between any two ticks, identical HAM hold,
identical publication at every `hpos == 0`, identical sprite converter
state. The decision's substance is ADR-0047 D2 (ratified); this record
grounds every premise D2 rests on against the Authorized Technical
Ground Truth and the model, finds one erratum in the ADR's alternatives
text on the way (E-1), and one conservatism in the ratified predicate
(F-OW9).

## Sources, two families

- **Historical (AHRM, `amigadev.elowar.com/read/ADCD_2.1/Hardware_Manual_guide/`):**
  the display-window chapter (node006F–node0071, node0083–node0085),
  the colour table (node0067, node0095, node0096), BPU (node0068), the
  sprite chapter's screen-position section (node00B1–node00B4), the
  glossary (node01CD), the Copper chapter (node004C, node0054), the
  VERTB node (node0169), the register summary (node002C, node002E,
  node0092), the appendix listings (node02CC, node02CD, node02D1,
  node02D2). Every one is listed with its disposition in A-ii.
- **Model:** `den_tick` (steps 4-6, the `hpos == 0` block, the two
  end-of-tick re-derivations), `den_sprites` (the quiet return, the
  presence step, the window clip), `den_collide` (the window return, the
  closed form), `den_colour` (unreached out of window),
  `am_chipset_custom_write` (the COLORxx case), `am_chipset_reset`,
  `cop_execute` → `am_chipset_custom_write_offset`, the ADR-0015 D4
  per-CCK order in `am_bus.c`; `tests/check_denise_structure.sh`
  checks (6), (8), (10), (11), (12), (14), (15).
- **Measurement:** `research/Platform_Output_Cost/pmu_profile.md`
  (sessions 1 and 2; raw capture `08-R0438_Platform_Output_Cost.log`)
  — the per-class costs and fractions; `findings.md` — the re-measure
  and the ruling.
- **Prior records reused:** R0427 (F-DN4, F-DN8, F-DN17, C-DN1, C-DN2,
  C-DN5), R0428 (F-DS7, C-DS4, C-DS7, C-DS9), R0429 (F-CX2, C-CX1,
  C-CX3), R0433 (F-DQ1–F-DQ4, ADR-0042 D1–D5), ADR-0047's two blind
  reviews (the equivalence trace).

## Family A — completeness

### A-i — the sweep, shown

Corpus: the session's AHRM cache, **746 nodes** (`ahrm_full/`; R0433's
record counted 745 — the difference is one node fetched since, and the
count is stated rather than reconciled by assumption: it does not
change any disposition below because the sweep ran over all 746). Run
per A-iv-bis and A-iv-ter — tags stripped, newlines flattened,
`LC_ALL=C /bin/grep -a`:

```
for f in ahrm_full/node*.html; do
  t=$(sed 's/<[^>]*>//g' $f | tr '\n' ' ' | tr -s ' ')
  printf '%s' "$t" | LC_ALL=C /bin/grep -a -o -i -E \
   '.{50}(outside (of )?the (defined )?(display )?window|display window|border area|border color|in the border|the border|background color|cannot display objects|color register 0|COLOR00).{50}'
done
```

**55 of 746 nodes** matched with the command as written. **Its
`.{50}(…).{50}` wrapper is a context printer, not a matcher** (Gate 2
attempt 2's C-1): a node whose only match lies within 50 characters of
the flattened text's start or end does not match at all. Re-run with
the alternation alone (`LC_ALL=C /bin/grep -a -q -i -E '(…)'` per
node), the same pattern returns **61 nodes**; the six the wrapped form
never saw — node0021, node0082, node01E7, node024B, node0257, node0262
— are dispositioned in the table below (none carries an emission or
window-gating rule; none changes a finding). The protocol guide's
A-iv-bis gains the note. Output: the sweep file is reproduced in the
disposition table below (every node, one line).

**The register-name sweep (A-i's letter — added at Gate 2 attempt 1,
C-8; bookkeeping, not a hole: every node it adds was read and none
changes a finding).** The registers this release decides on are
DIWSTRT/DIWSTOP (the predicate's) and CLXCON/CLXDAT, SPRxPOS/SPRxCTL
(the two skipped steps'). Same corpus, same tool discipline:

```
LC_ALL=C /bin/grep -a -i -E '(DIWSTRT|DIWSTOP|CLXCON|CLXDAT|SPR[0-9x]POS|SPR[0-9x]CTL)'
```

over the flattened 746 nodes returns **37 nodes**. Nineteen were already
dispositioned by the phrase sweep — **taken from the command's output,
not from memory** (Gate 2 attempt 2's B-2 found the first enumeration
written from memory and wrong: seven names the sweep does not return,
three it does omitted): node002E, 0060, 0070, 0071, 0077, 0083, 0084,
0092, 00A8, 00AD, 00B1, 0169, 01AC, 0253, 025F, 02CC, 02CD, 02D1, 02D2. The eighteen new ones are dispositioned in the
table below (node0011, 0025, 0026, 003F, 0040, 00A5, 00B9, 00BA, 00BB,
00C7, 00C8, 00CC, 00CD, 00CE, 015C, 015D, 023F, 027F), together with
node015A and node015B, which the collision chapter's structure reaches
from node015C/015D and which carry the adjacent statements A-v below
must state (B-1).

### A-ii — every returned node, dispositioned

| node | where | disposition |
|---|---|---|
| node0067 | 3 / Bitplanes and Color / The Color Table | **USED** — F-OW1: COLOR00 "User-defined color for the background area and borders … is always reserved for the background color. The background color shows in any area on the display where there is no other object present and is also displayed outside the defined display window, in the border area." (= R0427's F-DN4, re-read) |
| node006F | 3 / Defining the Size of the Display Window | **USED** — F-OW2: "Adjustment of display window size affects the entire display area, including the border and the sprites, not just the playfield. You cannot display objects outside of the defined display window. Also, the size of the border around the playfield depends on the size of the display window." Resolution "vertical … one scan line … horizontal … one low resolution pixel" (= R0428's F-DS7, R0427's F-DN8) |
| node0070 | 3 / Setting Display Window Starting Position | **USED** — F-OW1/F-OW4: DIWSTRT = HSTART/VSTART, "MOVE.W #$2C81,DIWSTRT(a0)" — the predicate's first register, the busy guest's own value |
| node0071 | 3 / Setting Display Window Stopping Position | **USED** — DIWSTOP = HSTOP/VSTOP (F-DN8's "actual value minus 256"; V8 = /V7 — ADR-0037 D8's single spelling, `bpl_vertical_open`) |
| node00B2 | 4 / Screen Position / Horizontal Position | **USED** — F-OW2: "an object must be within the boundaries of the playfield display window … [an X value] … outside the display window, then part or all of the sprite may not appear on the screen" |
| node00B3 | 4 / Screen Position / Vertical Position | **USED** — F-OW2: "less than 44 (i.e., above the top of the display window) the top edge of the sprite may not appear on screen" |
| node00B4 | 4 / Screen Position / Clipped Sprites | **USED** — F-OW2: "sprites will be partially or totally clipped if they pass across or beyond the boundaries of the display window … If you choose other values to establish your display window, your sprites will be clipped accordingly." |
| node01CD | Glossary / clipping | **USED** — F-OW2: "When a portion of a sprite is outside the display window and thus is not visible." |
| node004C | 2 / The WAIT Instruction / Horizontal Beam Position | **USED** — F-OW1: horizontal positions "$04 to $47 (during which only the background color is displayed)" — the blanked part of the line shows the background colour, nothing else |
| node0169 | 7 / Vertical Blanking Interrupt | **USED** — F-OW1: the display "actually starts" at DIWSTRT; lines before it are vertical blanking — the vertical-closed class of colour clocks |
| node002C | A / DDFSTOP, DDFSTRT | **USED** — F-OW8: "vertical bitplane DMA timing is identical to the display windows" — why the predicate's vertical half is the fetch gate's own `bpl_vertical_open` (ADR-0037 D8) |
| node0068 | 3 / Selecting the Number of Bitplanes | **USED** — F-DN17 (R0433): BPU = 0 "Shows only a background color; no playfield is visible" — the in-window quiet case, the OTHER half of ADR-0042; not this release's class but the same constant |
| node0092 | 3 / Summary of Playfield Registers | **USED** — DIWSTRT/DIWSTOP bit layout (V7-V0 / H7-H0); BPU 000 "only a background color" |
| node0095 | 3 / Color Selection in Low Resolution | **USED** — F-OW1: "Color register 0 always defines the background color" |
| node0096 | 3 / Color Selection in High Resolution | **USED** — F-OW1: same sentence, hires table — the emitted background is COLOR00 in both resolutions |
| node008F | 3 / Hold-And-Modify Mode | **USED** — F-OW5 (den_hold): COLOR00 "the color of the background"; HAM's hold takes the playfield path's colour, border included (C-DN2/C-DS9, ADR-0042 D4) — under the predicate the hold is COLOR00, as the full path sets it |
| node0054 | 2 / Complete Sample Copper List | **USED** — F-OW4: a list that reloads COLOR00 at WAIT positions mid-frame — the busy guest's own pattern; the reason granularity is per colour clock (a MOVE can land at any CCK of a line) |
| node02CC | Hard_examples/lores_playfield.asm | **USED** — ADR-0042 D4 golden scenario (`$2C81`/`$F4C1`, COLOR00 red); listing, not prose |
| node02CD | Hard_examples/hires_playfield.asm | **USED** — golden scenario (both LOF arms) |
| node02D1 | Hard_examples/HAM_playfield.asm | **USED** — golden scenario (HAM hold across the border) |
| node02D2 | Hard_examples/sprite_display.asm | **USED** — the sprite scenario base (`$2C81`/`$F4C1`, dark-blue COLOR00); with R0433's (iv)/(iv-b) it is the scenario in which the sprite half of the predicate is exercised |
| node0063 | 3 / How Amiga's Video Display is Produced | consulted, irrelevant — window as a viewport on a larger playfield; no emission rule |
| node0064 | 3 / Forming a Basic Playfield | consulted, irrelevant — "a small border between the playfield and the edge of the screen": context only, the rule is node0067's |
| node006D | 3 / A One- or Two-Color Playfield | consulted, irrelevant — filling a bitplane with the background colour is in-window content |
| node0072 | 3 / Telling the System How to Fetch and Display Data | consulted, irrelevant — DDF resolution vs DIW resolution; the predicate reads DIW only (F-OW8, Figure 3-24) |
| node0077 | 3 / Basic Playfield Summary | consulted, irrelevant — a checklist repeating node0070/0071 |
| node007A | 3 / Color Registers in Dual-Playfield Mode | consulted, irrelevant — transparency and priority are `den_colour`'s, which the out-of-window path never reaches (F-OW3) |
| node007E, node007F, node0080, node0083, node0084, node0085, node0086, node008A | 3 / Windows of All Sizes; Scrolling | consulted, irrelevant — modulo, scrolling, window sizing limits; Figures 3-19–3-22 (inline ASCII in node0083/0084) restate HSTART/HSTOP positions already carried by F-DN8; ECS limits out of scope (Roadmap §12) |
| node0091, node00A9, node0268 | genlock (ch. 3, App. C, index) | consulted, irrelevant — genlock replaces the background colour with external video; no genlock is modelled (Roadmap §12) |
| node00A1, node00A8, node00AD | App. C — ECS | consulted, irrelevant — ECS DIWHIGH and larger windows, out of scope (Roadmap §12); noted as the future trigger for widening the predicate's register set |
| node00B1 | 4 / Screen Position | consulted — the section head for node00B2–B4; its own sentence "affected by the size of the playfield display window" is the same fact as node006F |
| node002E, node0060, node0061 | register summaries / chapter TOC | consulted, irrelevant — address tables and contents lists; DIWSTRT $08E / DIWSTOP $090 / COLOR00 $180 already in `am_chipset.h` |
| node0008, node000A | ch. 1 | consulted, irrelevant — VCR/camera overlay of the background; the examples' register naming convention |
| node01AC | hw_examples.i | consulted, irrelevant — an equate file (COLOR00 equ) |
| node01AD | Hard_Fig — the figure list | consulted — used for A-iv-quater: it names Figures 3-19–3-22 (the window position figures), all inline in node0083/0084 |
| node01AE, node01D7, node0232 | glossary | consulted, irrelevant — definitions (coordinates; transparent — dual-playfield, in-window) |
| node0253, node025F, node027B | indexes | consulted, irrelevant — page indexes |
| node0021 | A / BPL1MOD, BPL2MOD | consulted, irrelevant — the modulo registers ("sizes that are different from each other, as well as different from the display window size"); no emission rule |
| node0082 | 3 / Picture Larger than Display Window / Memory Allocation | consulted, irrelevant — a memory-allocation formula for a picture larger than the window |
| node01E7 | Glossary / display window | consulted — "The portion of the bitmap selected for display. Also, the actual size of the on-screen display." Consistent with F-DN8/node006F's reading; adds no rule |
| node024B, node0257, node0262 | indexes (B; Color; Display window) | consulted, irrelevant — page indexes |
| node015A | 7 / Collision Detection | **consulted — the adjacent statement of the C-CX1 silence (A-v, B-1):** "The second kind of collision is typically used to keep a moving object within specified on-screen boundaries." Resolution inherited from R0429 (ADR-0039 D3) |
| node015B | 7 / How Collisions are Determined | **consulted — the adjacent statement of the C-CX1 silence (A-v, B-1):** "For each of the pixel positions on the screen, the color of the highest priority object is displayed. Collisions are detected when two or more objects attempt to overlap in the same pixel position. This will set a bit in the collision data register." R0429 weighed exactly this into C-CX1; `den_collide`'s own ratified comment quotes and adjudicates it |
| node015C | 7 / How To Interpret the Collision Data | consulted, irrelevant to this release — CLXDAT's bit table (Table 7-3) and the read-clears rule: R0429's ratified ground (C-CX3); this release writes no collision bit outside the window and changes no in-window write |
| node015D | 7 / How Collision Detection is Controlled | consulted, irrelevant to this release — CLXCON's bit table (Table 7-4: ENSPx, ENBPx, MVBPx): the operands of `den_collide`'s closed form, which the fast path never reaches (F-OW3) |
| node0025, node0026 | A / CLXCON, CLXDAT | consulted, irrelevant — Appendix-A register summaries; R0429's ground; F-CX2 ("collisions will be continuous") already used by R0433 |
| node003F, node0040 | A / SPRxCTL, SPRxPOS; SPRxDATA, SPRxDATB | consulted, irrelevant — Appendix-A register summaries; R0428's ground (F-DS13's "whenever the beam counter equals the sprite horizontal position"); no window or emission rule |
| node00B9, node00BA, node00BB | 4 / Building the Data Structure (SPRxPOS, SPRxCTL) | consulted, irrelevant — the sprite data-structure words; R0428's ground; position and attach bits, no window rule |
| node00C7 | 4 / Manual Mode | consulted, irrelevant — manual sprite loading ("most recently fetched" — F-DS8, used by R0433's idle case); no window rule |
| node00C8 | 4 / Sprite Hardware Details | consulted, irrelevant to this release — the converter hardware (Figure 4-13, the unconditional sixteen-bit run — C-DS7's source): it is WHY converters keep shifting when clipped (F-OW2), already inherited from R0428; no window rule |
| node00CC, node00CD, node00CE | 4 / Summary of Sprite Registers (SPR0POS, SPR0CTL) | consulted, irrelevant — register descriptions; R0428's ground |
| node00A5 | C / SuperHires 70ns Sprite Positioning | consulted, irrelevant — ECS, out of Roadmap §12's scope (R0428 used its "140 ns increment" gloss for SH0 — already ratified) |
| node0011, node023F | Appendix A / tables — chapter roots | consulted, irrelevant — contents lists |
| node027F | R,S Index | consulted, irrelevant — page index |

No node returned by the sweep carries a "not read" disposition.

### A-iii — completeness claims

None new is made. The cache's node completeness (the link-graph diff
against the guide's node numbering) was established by R0405's
corrective and re-verified by the Denise releases (R0427–R0429, R0433);
this record adds one datum — **746** nodes present at this sweep — and
makes no claim that the cache is the whole guide beyond what those
records established. Figure-only nodes: **19** (`Hard_Pics/` content),
of which **10 are decoded** to images in the cache (node02CE, 02CF,
02D0, 02D4, 02D5, 02D6, 02DD, 02E2, and Figure 6-9's two panels).

### A-iv / A-iv-bis / A-iv-ter — the tool discipline

The sweep used `LC_ALL=C /bin/grep -a` on flattened text (tags
stripped, newlines to spaces), so ISO-8859 nodes and phrases straddling
line breaks were both reachable. No page-count survey is owed: the
source is the AmigaGuide node corpus, not a PDF.

### A-iv-quater — figures reachable from the USED set, opened

Outbound links of every USED node were extracted and every target whose
content is `Hard_Pics/` listed:

| from | figure node | figure | disposition |
|---|---|---|---|
| node02CD | node02CE | **Figure 3-12** (`3-12.pic`, decoded) | **opened**: the dual-playfield composition — "The background color shows through where there are transparent sections of both playfields." Visual confirmation that the no-object colour is the background colour (in-window; F-OW1's premise). The link is the listing's sequential neighbour, not a content reference. |
| node02D1 | node02D0 | **Figure 3-24** (`3-24.pic`, decoded) | **opened**: "Display Window Start" vs "Data Fetch Start" — the window (320 bits) narrower than the fetch (21 words); what is displayed is bounded by the **display window**, not by the fetch. Confirms F-OW8: the emission boundary the predicate reads is DIW, never DDF. The figure's own NOTE — "Fetching an extra word for scrolling will disable some sprites" — is a DMA-slot statement (R0410/R0428's ground, F-BP12), not an emission rule: consulted, irrelevant here. Sequential-neighbour link. |
| node02CC | node02CB | **Figure 1-1** (`1-1.pic`, **not decoded** in the cache) | **not opened** — stated as such, per the rule: dispositioned by caption only ("Hard_Pics/1-1.pic", the chapter-1 system block diagram), reached through the listing's sequential-neighbour link, not a content reference. A block diagram of the Amiga's components cannot bear on the display window's emission rule; if a reader disagrees, decoding it is the one open item of this record. |

The window-position figures the prose names (Figures 3-19–3-22) are
inline ASCII in node0083/node0084, read (they restate F-DN8's
positions). No other figure node is reachable from the USED set.

### A-v — what the sources DO say where they are silent

- The sources do not describe *what Denise does internally* outside the
  window; they state what is **displayed** there — the background colour
  (node0067, node004C), no playfield, no sprite (node006F, node00B4,
  node01CD). The model's out-of-window path (F-OW3) is a reading of that
  displayed result, ratified at R0427–R0429.
- The sources do not say whether sprite converters keep shifting while
  clipped. Adjacent statement: node00C8's sixteen-bit run is
  unconditional (R0428's C-DS7: nothing resets a converter at a line
  boundary; the run continues). The model records presence before the
  clip and lets the converters run (C-DS4/C-DS7) — which is exactly why
  the predicate needs `den_spr_quiet` (F-OW2).
- The sources do not say whether collisions register **outside the
  display window**. What they DO say adjacent to it: node015B — "For
  each of the pixel positions **on the screen**, the color of the
  highest priority object is displayed. Collisions are detected when two
  or more objects attempt to overlap in the same pixel position. This
  will set a bit in the collision data register" — and node015A's "keep
  a moving object within specified **on-screen** boundaries". R0429
  weighed exactly these and resolved them into C-CX1 (ADR-0039 D3): the
  "on the screen" qualifier governs the display sentence, not the
  collision sentence, and the narrower window-gated rule was adopted as
  a convention over the remaining silence, with a hardware-capture
  trigger (`den_collide`'s own ratified comment quotes and adjudicates
  node015B). This release **reopens nothing** (B-iv): it preserves
  whatever C-CX1 decides by reproducing `den_collide`'s own early return
  (F-OW3), and weighs no source on that point.

## Family B — weighing

- **B-i (single-source claims).** None rests on one passage: the
  background-colour rule converges from node0067, node004C, node0095,
  node0096 (four passages, two chapters) and the model's ratified F-DN4;
  the sprite clip converges from node006F, node00B2, node00B3, node00B4,
  node01CD (five passages, two chapters plus the glossary) and the
  model's ratified F-DS7. The granularity claim (F-OW4) rests on the
  model's own structure — two writers of `den_color[]`, ADR-0015 D4's
  order — cross-checked against node0054's mid-frame COLOR00 reloads and
  the busy guest's list. The per-class costs (F-OW6) rest on two
  independent target sessions agreeing to 0.6 points.
- **B-ii (disagreements).** None among the sources on this release's
  questions. One disagreement between a **ratified ADR's text and the
  sources**: ADR-0047 A3 says "sprites may appear in the border";
  node006F/node00B4/node01CD and the model say they cannot. The sources
  and the model win (a ratified finding, F-DS7, over an alternative's
  aside) — recorded as **erratum E-1**, annotated in ADR-0047 in place
  at this Gate 0.
- **B-iii (counts).** No claim here is settled by a count; the
  convergences above are of *discriminating* passages, each of which
  states the rule itself.
- **B-iv (recorded outliers).** C-DS1's "+64" prose (R0428) is the one
  recorded outlier in this area (sprite horizontal offset); this release
  does not touch sprite position and does not reopen it. C-CX1 stays as
  R0429 resolved it.

## Findings

### F-OW1 — Outside the window and in blanking, the emitted colour is COLOR00, read live

node0067 ("displayed outside the defined display window, in the border
area"), node004C ("only the background color is displayed"), node0095/
node0096 ("Color register 0 always defines the background color"). In
the model: `den_tick` step 4's else branch, `code = 0; rgb =
den_color[0]` — read **per period**, C-DN1's timing. Under the fast path
the same `den_color[0]` is read **per period, inside the loop** — the
shape keeps C-DN1's timing structurally; F-OW4 (the four reads of one
tick necessarily see one value) is the argument for why per-CCK
granularity is exact against a per-line sweep, not a licence to hoist
the read, and this release does not hoist it.

### F-OW2 — Sprites are not visible outside the window; their state and presence still move

node006F, node00B2, node00B3, node00B4, node01CD. In the model
(`den_sprites`): the quiet return is the **first statement** under
`den_spr_quiet` (`*out_present = 0; return rgb`); otherwise step 1
matches and shifts the converters **regardless of the window**, step 2
records presence "**every period, per channel, window or not**"
(C-DS4), and only at the end `if (!found || !in_window) return rgb;`
clips the *colour*. Consequence: a per-CCK skip of `den_sprites` is
exact **only** under `den_spr_quiet` — without it, converter state and
the `den_spr` presence byte would diverge in the border even though no
sprite pixel is displayed. This is the sprite half of D2's predicate,
and it is load-bearing on its own.

### F-OW3 — The collision step returns before its closed form out of window; the window half of the predicate is load-bearing on its own

`den_collide`: `if (!in_window) return;` as its first test (C-CX1,
ADR-0039 D3); below it, the `code == 0 && present == 0` closed form
sets CLXDAT `PF1_PF2` whenever `((CLXCON >> 6) & CLXCON & $3F) == 0`
— on the default machine, on every in-window period (ADR-0042 D1's
C-6; the dossier's "CLXDAT reads $0001 from reset"). So under the
predicate no collision bit is written **because every period is
out-of-window**, not because code and presence are 0. `den_colour` is
not reached either (its four paths are all under `in_window`), so HAM,
EHB, dual-playfield priority and transparency cannot participate.

### F-OW4 — All four periods of a colour clock read one COLOR00; per-CCK granularity is exact, per-line is not

`den_color[]` has exactly two writers: `am_chipset_reset` (:881) and
`am_chipset_custom_write` (:1541, the COLORxx case) — the one path both
a CPU write and a Copper MOVE take (`cop_execute` →
`am_chipset_custom_write_offset`, :3957). ADR-0015 D4's per-CCK order
runs every in-tick writer (`cop_tick` among them) **before** `den_tick`
and the CPU's granted access **after** it. No writer can land between
two periods of one `den_tick`, so the four periods necessarily read one
value; a MOVE landing at a later colour clock of the same line changes
the background for the periods after it (node0054's list does this at
WAIT positions; the busy guest's at line starts), which is why a
per-*line* sweep (ADR-0047 A3) is not equivalent and a per-*CCK* guard
is.

### F-OW5 — What the fast path must still do, and what it may skip, provably

- The `hpos == 0` publication block (`den_done_units`, `den_done_vpos`,
  `den_cur ^= 1`, `den_units = 0`, `den_line_vpos`) runs unchanged —
  the fast path is inside the per-period loop, never a whole-tick skip;
  R0436's display hook reads the published buffers at that boundary.
- The three stores and `den_units++` stay in the one guarded block
  (check (8)); `den_hold = rgb` stays at its one site (check (11)) and
  takes COLOR00, which is what the full path holds there (node008F's
  hold across the border, C-DN2/C-DS9).
- The two end-of-tick re-derivations are **no-ops under the predicate**:
  each is guarded on its flag being 0, the predicate requires both to be
  1, and `den_tick` sets the flags and never clears them (ADR-0042 D2;
  check (15)).
- The predicate is conservative in the safe direction: `den_spr_quiet`
  re-derives only at `hpos == 0` (liveness late by up to one line), so
  the fast path fires less often than it could, never more.

### F-OW6 — The measured classes and the bound (the referent is the busy guest)

`pmu_profile.md` session 2: `den:vclosed` 17.95% of CCK at 70.1 net
cycles/CCK (3.75% of the busy run); `den:border` 23.86% of CCK at 73.6
net cycles = 2.367e9 cycles — `pmu_profile.md` divides that by the real
busy run (30.245 s × 1.495 GHz ≈ 45.216e9) and prints **5.23%**;
ADR-0047's ratified gap table divides the same 2.367e9 by its rounded
45.2e9 and prints **5.24%** — one measurement, the last digit differing
by the rounding of the divisor (recomputed by the author at Gate 2
attempt 3: 5.2347% and 5.2367%; the earlier "23.9% × 74" account was
wrong — it gives 5.27% — and is withdrawn). The bound below uses the
ratified 5.24%;
`den:window` 58.19% at 194.0 (33.66% as `pmu_profile.md` prints it;
ADR-0047's table 33.67% — the same one measurement, the same last-digit
divisor rounding; no computation of the ADR's is asserted). The fractions equal the guest's
window (DIWSTRT `$2C81`, DIWSTOP `$2CC1`). **Bound ≤ 9.0% of the busy
run** (3.75 + 5.24, ADR-0047's rounding); the projection (25-30 cycles/CCK on the fast path, ~5.5%
recovered) is not a claim and is replaced by this release's Gate 4
target figure. On the busy guest the playfield flag is set on every
vertically-closed line (no serializer loaded there) and the sprite flag
throughout (no sprite armed), so the vclosed class fires in full; the
border class fires on the periods after the last word has drained and
the histories are zero — measured, not projected.

### F-OW7 — The structural checks the decided shape leaves untouched, and the one it adds

(6) `bpl_vertical_open` callers — the predicate reuses the tick's own
`vertical_open` local; (8) the `den_spr` store inside the bound guard;
(10) `den_sprites` at one call site; (11) `den_hold = rgb` at one site;
(12) `den_collide` at one site after `den_sprites`, inside `den_tick`
(the two calls move into the else branch, same textual order); (14)
`clxdat` written in two functions; (15) the flags cleared in one
function each. **New: check (16)** — the fast-path predicate is spelled
once in `den_tick`, from `den_pf_quiet`, `den_spr_quiet`, `hstart`,
`hstop`, `vertical_open`, and reads no register directly.

### F-OW8 — Why the vertical half is `bpl_vertical_open` and the boundary is DIW, not DDF

node002C ("the vertical bitplane DMA timing is identical to the display
windows") and Figure 3-24 (the displayed span is the window's, inside a
wider fetch). ADR-0037 D8 already forbids a second spelling of V8 = /V7;
the predicate uses the tick's existing `vertical_open` and the two
horizontal locals, and never reads DDFSTRT/DDFSTOP.

### F-OW9 — `den_pf_quiet` is conservative in the predicate, not necessary

Read from the code, not assumed: step 4's else branch (`code = 0; rgb =
den_color[0]`) does not consult `den_pf_quiet`; `b`, `pf1`, `pf2` are
consumed only inside `in_window` (by `den_colour`); steps 1-3 are gated
by D3's own `den_pf_quiet` guard and keep running when the flag is 0,
whatever the fast path does to steps 4-5c. So the equivalence of the
fast path for steps 4, 5b and 5c needs only `den_spr_quiet` and the
window half. ADR-0047 D2 ratified the predicate WITH `den_pf_quiet`; it
is implemented as ratified (conservative in the safe direction — it
fires less often in the horizontal border, while the serializer
histories are still draining). Two consequences recorded: (a) widening
the predicate to `den_spr_quiet && out-of-window` is a follow-on,
equivalence-preserving by the same proof, owner the RTF track, trigger
R0439's Gate 4 `den:border` figure short of the class; (b) "drop
`den_pf_quiet` from the predicate" is NOT a mutation any golden can
catch, because it is equivalent — Gate 3 must not list it as one.

### E-1 — Erratum in ADR-0047 A3 (annotated in place)

"sprites may appear in the border" contradicts F-DS7 (node006F,
node00B4, node01CD) and the model. The sprite ground of A3's rejection
is presence-before-clip and converter state (F-OW2), not visible
sprites; the COLOR00 ground alone already rejects A3. Annotated in
ADR-0047 on 2026-09-06 (post-ratification, in place, dated); no
decision changes.

## What Gate 1 transcribes

Into ADR-0042, as **D3'** (marked R0439's, pending Gate 2): the
predicate; the decided shape (ADR-0047 D2 — predicate hoisted, loop
kept, single store block and hold site kept, steps 4/5/5c computed only
in the else branch); the grounds F-OW1–F-OW5 in D4's proof form; the
DIWSTRT/DIWSTOP row of D2's "not invalidated" list restated; check (16);
the golden scenarios (ADR-0042 D4's twenty-four, plus the per-line
Display Representation comparison at two DIWSTRT settings the dossier's
A1 named); the Gate 4 target obligation (`den:vclosed`, `den:border`).
The implementation spec: `specs/denise_out_of_window_fast_path.md`.
