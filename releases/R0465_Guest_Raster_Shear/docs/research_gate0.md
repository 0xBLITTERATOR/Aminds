# R0465 — Gate 0 research record: the guest-drawn raster shears

**Model and effort.** The investigation ran on the `gate-deep-investigation`
subagent (frontmatter `model: fable`, this repository's `.claude/settings.json`
carries no model pin; the orchestrating session is Opus 5). Every finding below
was **re-verified by the orchestrating session against the primary sources and
the code itself** before being written here; where the session's own check is
stronger or differs from the agent's, that is said in place.

**Date:** 2026-09-16. **Tree:** `a644de87`, `main`, clean.

---

## Verdict

The shear is a **bitplane-fetch word-count defect in the machine model**. It is
not a Denise defect, not a Copper defect, not a HAL sink defect, and not R0462's
disk path.

Kickstart 1.3 programs its hires screen with `DDFSTRT/DDFSTOP = $3C/$D0`,
modulo 0, and 80-byte bitmap rows. **ADR-0026 Decision 3's stop rule fetches 39
words (78 bytes) per plane per line for that pair**, so every line starts two
bytes — one hires word, sixteen pixels — too early relative to the bitmap, and
the error accumulates down the frame. Rounding the stop up to the DDFSTRT-
anchored 8-CCK fetch block makes it 40, and **with that one clause changed the
Workbench 1.3 screen is drawn correctly at frame 3,500**, inside §7.2's
6,000-frame bar.

The repair amends **ratified** text (ADR-0026 D3 and the seven-case table it
names), so it is Francesco's to ratify: **ADR-0026 Amendment A1**.

---

## 1. Two characterisations in the opened release are false

Both were written into R0465's own release document and its state row when the
release was opened out of R0462's §7.2 NO-GO, and both are falsified by the
register snapshot. They are corrected here rather than carried:

1. **"`BPLCON0` `$0302` with LACE set" is wrong.** `AM_CHIPSET_BPLCON0_LACE` is
   bit 2, `0x0004` (`include/aminds/am_chipset.h:1298`). `$0302` is
   `0000 0011 0000 0010` — COLOR, GAUD and ERSY, **bit 2 clear**. `$0302` is
   moreover only the *end-of-list* value with BPU = 0; the screen itself runs at
   `BPLCON0 = $A302` (HIRES, BPU = 2) on every window line. No interlace is
   involved anywhere in this defect.
2. **"the Copper rewriting it per line" is wrong.** The Copper writes BPLCON0
   exactly **twice per frame** — `$A302` at line 44 and `$0302` at line 300 via
   the V8-wrap WAIT (`docs/evidence/run2_copper_f00700.txt`,
   `docs/evidence/run_lines_f00700.txt`).

`DIWSTRT = $0581` / `DIWSTOP = $40C1` are legitimate and not part of the defect:
Kickstart 1.x opens the vertical window 5..319 and gates the display with
BPLCON0's BPU.

R0462's Gate 4 evidence file carries the same two sentences
(`releases/R0462_Drive_And_Medium/docs/gate4/kickstart_host_run.md:117-118`).
That release is **frozen**, so the file is annotated, not rewritten.

---

## 2. What was measured

Instrument: `docs/analysis/shear_probe.c` — R0462's `ks_disk_run.c` run plus a
per-line register snapshot at every `on_line`, a Copper decode of COP1LC and
COP2LC, and PPM/planar-code dumps. It writes no medium copy and no RAM dump; the
ROM and the ADF are read in place and no content byte is reproduced.

**What the committed evidence contains, stated so it is not left to inference.**
The `.txt` files are custom-register values and a decode of the Copper list the
guest assembled *in chip RAM* at run time — machine state, on the same footing as
the `bplcon0=0302 diwstrt=0581` lines R0462's Gate 4 already committed. The
`.png` files are rendered guest screens, the class R0462's Gate 4 committed as
`screen_dos_text_f9000.png`. **No byte of the Kickstart ROM and no byte of
`Wb13_1.adf` is reproduced in any of them**, and neither file is copied into the
tree; both are read in place from `/home/francesco/Amiga_ROM/…` and
`~/Amiga_Floppy/…` as the standing handling rule requires.

| quantity | measured |
|---|---|
| screen registers, lines 44–299 (frame 700) | `BPLCON0 $A302`, `BPLCON1 0`, `DDF $3C/$D0`, `DIW $0581/$40C1`, `BPL1MOD = BPL2MOD = 0`, planes `$5000` apart (80 × 256) |
| `BPL1PT`/`BPL2PT` advance per window line | **+78 bytes on all 256 lines** — the bitmap row is **80** |
| pixel drift | first non-background hires period moves **+16 per line** on 183 of 199 measurable line pairs (the rest are glyph-shape edges); content ends at period 881 = 897 − 16, the missing 40th word |
| constancy | linear inside the window, **reset every frame** by the Copper's pointer reload at line 43; frames 650 and 700 byte-identical in planar codes |

**With the stop rounded up** (scratch copy only, `docs/analysis/scratch_patch.txt`
— never the repository file): advance **+80 on all 256 lines**, per-line drift
**0**, x-extent 258..897 exactly.

| evidence | what it shows |
|---|---|
| `docs/evidence/run_f00700.png` | today: the screen is unreadable, every line skewed |
| `docs/evidence/pat_f00700.png` | patched: the AmigaDOS window renders cleanly — border, title bar, "Copyright ©1987 Commodore-Amiga, Inc.", "Release 1.3" |
| `docs/evidence/pat_f03500.png` | patched, frame 3,500: **the Workbench screen** — "Workbench release. 887168 free memory", RAM DISK and Workbench1.3 icons |

The orchestrating session inspected all three images itself; the reading above is
its own, not the agent's report of them.

---

## 3. Candidate elimination

| candidate | verdict | evidence |
|---|---|---|
| HAL sink row stride | **not involved** | the host instrument assembles the frame from `l->vpos` / `l->colour[]` itself; the shear is already present in the model's per-line arrays, before any sink |
| DIWSTRT/DIWSTOP window | correct | content starts at hires period 258 = 2 × $81, exactly where the window opens |
| interlace | **not involved** | LACE clear (§1) |
| Copper | correct | every MOVE in the COP2LC list lands — the snapshot registers equal the list |
| modulo | correct | modulo 0 added once per line at the DDFSTOP boundary (`src/machine/am_chipset.c:4204-4223`) |
| **fetch stop vs DDFSTOP** | **the defect** | `bpl_ddf_window()`, `src/machine/am_chipset.c:3956-3987` |
| Denise serialiser | correct | with 40 words fetched the content spans 258..897 exactly |

**The defect, read out of the code.** `bpl_ddf_window` masks ($FC in hires),
clamps, then sets `last = stop` and — hires only — `last = stop + 4` when that
is ≤ $D8, and `end = last + 4` (`:3980-3984`). For `$3C/$D0`: `last = $D4`,
`end = $D8`, window `$3C..$D8` = 156 CCK ÷ 4 = **39 words**. The function's own
comment names this case as one the rule was tuned to produce (`:3951-3954`).

---

## 4. Sources — Gate 0 protocol, both families

### Family A — completeness sweep, with dispositions

`LC_ALL=C grep -a` over all 746 AHRM nodes in the session cache; bare pattern for
the node list, context printed separately.

`DDFSTOP`/`DDFSTRT` — **16 nodes** (the headline count is the matcher's, re-verified; the prose list below names one node, node0081, that matches only *data fetch* — corrected at Gate 2 attempt 3, C3-6). *Used:* node0072 (the F-BP2 relation, the
normal stops, the lores worked example), node0085 (the hardware limits, Table
3-14, "only one word is fetched at this limit"), node0092 (H3 respected in hires
for both registers), node002C (register summary, bit map H8–H3; its own
start/stop tables are given at H8..H4 granularity — stop Narrow/Normal/Wide
$C8/$D0/$D8 — with no hires distinction), node02CD (the AHRM's own **hires**
listing: `DDFSTRT $003C`, `DDFSTOP $00D4`, modulo 80). *Consulted, not bearing on
the stop count:* node0011/0060/025F (indices), node0077/0080/0081 (procedure;
Figures 3-10/3-15 restate "stops after the last word"), node0089 (scroll start
$30, sprite 7), node00B1 (sprite position), node01AC (equates), node02CC/02D1/
02D2 (lores listings, `$38/$D0`).

`data fetch` — **32 nodes** (matcher `data[- ]fetch`, the spelling the AHRM uses; re-verified). Three of the DDF nodes — node0011, node00B1, node01AC — are **not** in this set, and node0081 is in this one and not the other, so the two lists overlap rather than nest. Beyond the shared ones: node0023, 0064, 007B, 007F, 0086,
0088, 008A, 008C (scroll: "one extra word … 16 pixels before"), 00CE, 011A, 012B,
01AD, 01AE, 01DD (glossary: "the number of words fetched for each line"), 024E,
0260, 027B, 0281 — each read or title-dispositioned; **none states a stop
mechanism beyond the relation.** Figures 3-10/3-11/3-15 are in-text ASCII;
Figure 6-9 (fetch cells) was read at R0414 and is not reopened — the cell pattern
is not in question here.

### What the primary source actually says, and where it runs out

node0072, verbatim:

> `DDFSTRT = DDFSTOP - (8 * (word count - 1)) for low resolution`
> `DDFSTRT = DDFSTOP - (4 * (word count - 2)) for high resolution`

For `$3C/$D0` the hires line gives 39. **The AHRM never prints that pair**, and
no printed pair can discriminate between the two candidate rules.

> **Both halves of that claim were stated badly in revision 1, and are repaired
> here (Gate 2 attempt 1, C-4 and C-5).**
>
> **The sweep's spelling was wrong.** The session searched for `$3C` and `$D0`
> where the AHRM writes its DDF values zero-padded (`MOVE.W #$003C,DDFSTRT`), so
> it could not have found the counterexample it was run to exclude. Re-run as
> `\$0*3C` / `\$0*D0`, **three** nodes match — node0072, node0085, node02D1 —
> and all three were read: node0072 pairs `$38/$D0` (lores) with `$3C/$D4`
> (hires); node0085's Table 3-14 puts them in different columns; node02D1's
> `$3C` hits are the HAM fill constants `$CF3CF3CF`/`$3CF3CF3C` and its DDF pair
> is `$38/$D0`. **The conclusion stands: the pair is never printed.**
>
> **And the reason given for "cannot discriminate" was arithmetically false.**
> Revision 1 said every printed hires pair has span ≡ 0 mod 8. It does not:
> `$D4 − $38 = 156 ≡ 4 mod 8`. The true reason is better, and is the one that
> belongs here: `$3C/$D4` and `$18/$D8` have span ≡ 0 mod 8, where the rules
> agree trivially; and the scroll pair `$38/$D4`, which *does* have span ≡ 4
> mod 8, still cannot discriminate — because rounding its stop up lands it
> **exactly on the `$D8` clamp**, so both rules yield 41. One printed hires pair
> is in the discriminating class and **still** agrees.

**The relation is falsified by the manual itself on a case the manual prints.**
node0085 sets the limits `$18`/`$D8` and states the hires maximum is **49 words**
*"because the rightmost limit remains ($D8) and only one word is fetched at this
limit."* The relation gives **50**. So on its own printed extreme the formula is
already not the mechanism; it is a programmer's convenience that the manual
corrects in prose. Extending it to `$3C/$D0`, a pair it never prints, is an
extrapolation, not a transcription.

An internal-consistency argument from the guest itself, admitted as evidence
because it needs no source at all: Kickstart sets **modulo 0** with **80-byte
rows**, which is coherent only if the line consumes exactly 80 bytes — 40 hires
words. node02CD's own hires listing pairs `$3C/$D4` (40 words = 80 bytes) with a
modulo of 80 for an interlaced 80-byte row, the same arithmetic.

### Family B — authority weighting

The figure 39 rests on **one** node (B-i: single-source). Every "independent"
check R0410 ran against it used a printed pair with span ≡ 0 mod 8, which the two
rules agree on — so the corroboration was structurally incapable of testing it.

**R0410's attempt-2 review NF-1 is reopened explicitly, not silently** (B-iv).
That review (`releases/R0410_Bitplane_DMA/docs/gate2_review_attempt2.md:70-92`)
was BLOCKING and rejected an 8-CCK block rule — correctly, because the rule it
was shown rounded the stop **down**, giving 38 for `$3C/$D0` and 40 for the AHRM
scroll case it must give 41 for. **The amendment rounds up**, and NF-1's **third
and fourth** arguments survive it untouched: the scroll case still yields 41
(node008C, F-BP13), and F-BP2's 8.5/4.5 lead asymmetry still pins the unit
lengths and the anchor. NF-1's **first** argument — the relation taken as exact —
is contradicted, and §4 above is why.

> **NF-1's SECOND argument is a real tension with the primary source, it is not
> removable, and revision 1 of this record misstated it.** Corrected here (Gate 2
> attempt 1, blocker B-1; attempt 2, blocker B2-2, because the repair had reached
> the ADR and not this file — and B-iv of the Gate 0 Protocol, *"never silently
> inherit half of the outlier's sentence"*, is an obligation on **this record**).
>
> NF-1 wrote about **DDFSTOP**, not DDFSTRT
> (`releases/R0410_Bitplane_DMA/docs/gate2_review_attempt2.md:84`): node0092
> prints `Bits 7-2 - pixel position H8-H3 (bit H3 only respected in Hires Mode.)`
> **twice** — at `:100` under DDFSTRT and again at `:110` under **DDFSTOP** — and
> its point was that quantizing the window to 8 makes DDFSTOP's H3 bit inert.
> Revision 1 answered by defending **DDFSTRT's** H3 ("the `$3C` vs `$38` anchor
> still matters"), the half NF-1 did not raise; the sentence also said four
> arguments survive and then listed three.
>
> **What is true:** under the amendment, at DDFSTRT `$3C` — the AHRM's own
> *normal high resolution* start and Kickstart's — DDFSTOP's H3 bit stops
> changing the word count: `$D0` and `$D4` both give 40, where today they give 39
> and 40.
>
> **And it cannot be otherwise.** `$3C/$D4` = 40 is printed (node0072,
> node02CD), so keeping DDFSTOP's H3 operative at `$3C` *forces* `$3C/$D0` ≠ 40 —
> which is the shear. The two cannot both be had, and §7.3 puts Historical
> Fidelity first.
>
> **The narrowing this rests on, stated so it can be attacked:** node0092 says
> the bit is *respected* — decoded, unlike lores where the mask discards it —
> which is not the same claim as *"it changes the word count"*. The amendment
> keeps it respected in the mask; what it does not do is give it an effect on the
> count at every start value. That is an interpretation, **folded into I-8** with
> its own hardware trigger, not a silent narrowing.

### Admitted secondary evidence (Francesco's class of 2026-09-10)

Original Commodore software on original hardware, **gross outcome only**:
Kickstart 1.3 v34.5 programs `$3C/$D0` with modulo 0 and 80-byte rows, and the
universally observed A500 result is an unsheared 640-pixel Workbench. That may
decide exactly one thing — *40 words per line are consumed* — which is what is
at issue. Failure modes weighed: a mis-decoded Copper list (excluded — the
register values were also read back live from the model, identical); a different
defect producing the same symptom (excluded — one clause changed, and the whole
screen becomes correct, including glyph shapes and icon art).

### Hypothesis-grade cross-checks (ADR-0027 A1.6(2)) — never code donors

- **WinUAE 5.0.0**, pinned commit `975a167c`, `custom.cpp`, every anchor read in
  that checkout:
  - `:1761` — `static const uae_u8 fetchunits[] = { 8,8,8,0, 16,8,8,0, 32,16,8,0 };`
    an **8-CCK fetch unit in OCS lores *and* hires**;
  - `:1983` — `int starting_last_block_at = (fetch_cycle_at_stop + fetchunit - 1) & ~(fetchunit - 1);`
    **the stop rounded UP to the fetch-unit grid**, which is the amended rule
    reached by another route, with `+ lastfetchunit` on the next line as the
    block that then runs; `:1976` is the same expression on the `start > stop`
    branch (WinUAE's own comment: *"weird case handling"*, where it falls back to
    `hard_ddf_stop` rather than claiming nothing — unlike CC-15);
  - `:1864` — `#define HARD_DDF_STOP 0xd8`, the same clamp F-BP9 gives.
  - **Where it sits:** `:1983` is inside `estimate_last_fetch_cycle` (`:1919`,
    with a second copy at `:2093`) — WinUAE's **estimator**, not its
    authoritative stop path, which is the `ddf_stopping` 1→2→`bpl_dma_normal_stop`
    state machine at `:4782`, `:4830-4840`. The estimator encodes the same rule;
    say so rather than claiming more.

  > **§6.4 correction, ADR-0026 A1's Gate 2 attempt 1, blocker B-2, repaired here
  > as well as in the ADR (attempt 2, blocker B2-1).** Revision 1 of this record
  > cited `:9310-9350`, `:9455-9490` and a "summary formula at `:10437`". **Those
  > anchors are not in the pinned commit** — line 10437 is empty there and
  > `:9300-9360` is blitter register handling. They belong to the *other* local
  > checkout, `d9a702b5`, where `:10437` computes `l->bpllen`, a
  > stored-bitplane-data length inside `LINETYPE_BPL`, not the engine's stop rule
  > at all. A citation that does not carry its claim at the cited place is
  > blocking in this project whether or not the substance survives. **The repair
  > was applied to the ADR and not to this file, which is why attempt 2 blocked
  > again: the same false citation was live in two artifacts.**
- **vAmiga**, commit `db1d4e5a`, `Core/Components/Agnus/Sequencer/SequencerBpl.cpp`:
  `SIG_BPHSTOP` sets `stopreq`; at a fetch-unit boundary `stopreq → lastFu`, and
  the next boundary clears `bprun` — the same "the first fetch unit starting at or
  after the stop is the last" rule. `fetchUnitSize = 1` (8 CCK) for OCS in every
  resolution.

Independence is **not** presumed: this is one shared rule seen twice.

**Recorded dissent — TWO classes, enumerated** (Gate 2 attempt 1 C-2 raised it;
attempt 2 C2-2 found it understated; attempt 3 B3-1 found the class statement
itself wrong. This is the corrected form):

| class | windows | mechanism | divergence |
|---|---|---|---|
| the rounded stop **lands on** `$D8` | **49** | F-BP9's half-block clause, **untouched by the amendment** | **1 word** — e.g. `$18/$D8` 49 vs 50, scroll `$38/$D4` 41 vs 42 |
| the rounding is **suppressed** at the clamp | **24** | **the amendment's own guard**, *"the stop stands unrounded"* | **2 words** — e.g. **`$3C/$D8`** 40 vs 42 |

The primary source governs where it speaks — node0085's printed 49, node008C's
derived 41 — and the model already gives both. **The second class is new with
this amendment**, and is the declared price of the `$D8` guard that keeps
ADR-0026 Decision 2's `$DB` bound true. Neither propagates into the rule: a
literal emulator reading is a hypothesis-grade cross-check, not authority.

---

## 5. The rule Gate 1 should specify — the smallest correct change

Replace ADR-0026 D3's sentence *"The last unit starts at the masked-clamped
DDFSTOP, plus one further unit in hires only, suppressed past the $D8 clamp"*
with:

> The fetch runs in **8-CCK fetch blocks anchored at the masked-clamped
> DDFSTRT** (lores one word per plane per block, hires two — the existing cell
> tables unchanged). The masked, `$D8`-clamped DDFSTOP is compared each colour
> clock; **the last block is the first block whose start is at or after that
> stop.** In hires a block starting at `$D8` fetches only its first half (F-BP9,
> unchanged).

### The orchestrating session's own mechanical check

`docs/analysis/ddf_rule_check.c` is an **independent re-derivation**, written by
the session from the two rules' prose — not copied from `am_chipset.c`, and not
copied from the agent's scratch patch. The proposed rule is implemented by
*enumerating blocks*, so its agreement with the arithmetic shortcut is itself
evidence. Result (`docs/analysis/ddf_rule_check_result.txt`):

| case | AHRM figure | today | proposed |
|---|---|---|---|
| lores `$38/$D0` (printed) | 20 | 20 | 20 |
| hires `$3C/$D4` (printed) | 40 | 40 | 40 |
| lores `$18/$D8` (printed) | 25 | 25 | 25 |
| hires `$18/$D8` (printed) | 49 | 49 | 49 |
| lores `$30/$D0` (node0089 prints the **register**, no count — figure **DERIVED**) | 21 | 21 | 21 |
| hires `$38/$D4` scroll (node008C prints **neither register nor number** — both **DERIVED** through F-BP2's 16 pixels = 4 hires clocks) | 41 | 41 | 41 |
| **hires `$3C/$D0`** (**never printed**) | 39 *by relation only* | 39 | **40** |

Swept over **every legal window in both modes**: the rules differ on **552**
windows, and the checker asserts — with no assertion firing — that every one of
them is **hires**, differs by **exactly +1 word**, and has **span ≡ 4 mod 8**.
**No lores window changes.** The same program prints the falsification of §4:
the relation gives 50 at `$18/$D8` where the AHRM prints 49.

### Cost

For hires windows with span ≡ 4 mod 8 away from the clamp: +1 word per plane per
line, and **+1 claimed colour clock per ACTIVE PLANE, up to four — `min(BPU, 4)`,
not a flat 4**. **The reason is the cell table, not a loop:** `bpl_tick` computes
ONE cell and ONE plane per colour clock (`src/machine/am_chipset.c:4101-4105`)
and sets `bpl_claimed` in that single branch (`:4200`); the extra unit offers
cells `[4,2,3,1]` (`:3872`), each claimed iff `plane <= bpu`. So it is +1 at BPU 1, **+2 at
Kickstart's own BPU 2**, +3 at BPU 3, +4 at BPU 4. Odd cells only at BPU ≤ 2;
even cells too at BPU 3–4, where it is CPU-timing-visible. *(Corrected at Gate 2
attempt 1, C-2: this record first said "4 more claimed CCK per line", which is
the window's widening, not the claim.)* This must be stated in the amendment,
not discovered at Gate 4.

**Measurement comparability** (m-4): at BPU 2 the Kickstart workload gains about
512 fetches per frame, so readings taken across this change are not comparable
under the identical-workload rule. **The RTF-3 stage is unaffected, evidenced at
the artifact that must satisfy it:** the measured guests are not in `src/hal/`
(sweeping there proves nothing) but `tests/execution/busy.c:191-192` and
`busy_real.c:182-183`, both programming `DDFSTRT $0038 / DDFSTOP $00D0` — span
152 ≡ **0** mod 8 — with `busy_real.c:186` setting `BPLCON0 = $1200`, **no HIRES
bit**. Untouched twice over.

### Hardware trigger for the convention

A Visual-derived or logic-analyser trace of the BPL1DAT slots on a hires
`$3C/$D0` line. Owner: Platform Output. Until it fires, the rule stands on the
primary source's own self-correction plus the admitted gross outcome.

---

## 6. Blast radius — swept, not recalled

`grep -rn` over the main tree only (the four old agent worktrees under
`.claude/worktrees/` hold unpushed scratch and are not repository artifacts):

| artifact | disposition |
|---|---|
| `src/machine/am_chipset.c:3931-3936, 3953, 3980-3984` | the rule and its comment — **changed by Gate 3** |
| `tests/machine/test_bitplane_dma.c:949` | group 5's row `39u` → `40u`, with the source re-labelled from "F-BP2's own relation" to **I-8** — **changed by Gate 3** |
| `tests/machine/test_bitplane_dma.c:270-285` `ddf_units` | **the test's own DDF oracle**, deliberately independent of the model (`:51`: *"A test that took its expectation from `am_chipset.c` would prove nothing"*). It transcribes **today's** rule, so changing `:949` alone makes group 5 **fail** — **changed by Gate 3** *(missed by revision 1 of this record; Gate 2 attempt 1, B-3)* |
| `tests/machine/test_bitplane_dma.c:244-254` | the header comment stating the rule the oracle transcribes — **changed by Gate 3** |
| `tests/machine/test_bitplane_dma.c:46-51` | the file-level description of the oracle's independence — **changed by Gate 3** |
| `tests/machine/test_bitplane_dma.c:288-297` `ddf_end` | derives from `ddf_units` and feeds **groups 1 and 3** (`:490` lores `$38/$D0`, `:734` hires `$3C/$D4`). Those windows' figures do not move, but the oracle must be corrected coherently — **changed by Gate 3** |
| `docs/adr/0026-bitplane-dma.md:193-204` | D3's rule sentence and its seven-case sentence — **Amendment A1** |
| `releases/R0410_Bitplane_DMA/docs/bitplane_dma_design.md:117, :195` | historical — **annotate, do not rewrite** |
| `releases/R0410_Bitplane_DMA/tests/README.md:21` | historical — annotate |
| `releases/R0410_Bitplane_DMA/host/validation_report.md:207` | historical — annotate |
| `releases/R0410_Bitplane_DMA/specs/bitplane_dma_implementation.md:29` | historical — annotate |
| `releases/R0410_Bitplane_DMA/docs/gate2_review_attempt{2,3}.md` | review record — **never** altered |
| `tests/machine/test_bitplane_dma.c` **CC-15 case** (`:1456-1466`) | **a HIRES inverted-window case is OWED to Gate 1 and Gate 3.** The existing case is **lores** — it uses `default_setup`, which sets `hires = 0` (`:385`) — where the rounding is a provable no-op. The inverted window is the **one hazard this amendment creates**, and it must not ship without a guard. *(Revision 1 of this record said CC-15 was "unrelated and untouched", which contradicted the ADR's own blast radius; Gate 2 attempt 3, C3-3.)* |
| the live register | no DDF-rule row exists today; **CC-15's own row is untouched** — the convention is unchanged, only its acceptance coverage grows |

Consumers of `bpl_ddf_window` in the model: two — the fetch tick
(`am_chipset.c:4097`) and the engine-profile class (`:9562`). Both follow the
rule automatically; neither needs its own change.

**Exonerated by the evidence above, each explicitly:** ADR-0027 (Copper),
ADR-0037 (Denise), ADR-0040 (interlace), ADR-0044/0048/0052/0058 (display path),
ADR-0061 (drive and medium).

---

## 7. What this release owes next

- **Ratification: ADR-0026 Amendment A1** — Francesco's, because D3's ratified
  text changes. The architecture does not move (one arithmetic clause in one
  static function, the same test group), so this is an amendment, not a new ADR;
  it still goes to a blind Gate 2 before it reaches him, as every amendment to
  ratified text in this project has.
- **Gate 1** then specifies the clause, the cost statement and the test change.
- **Gate 4's bar**, unchanged from the release document: §7.2's run repeated,
  Workbench drawn within 6,000 PAL frames. Measured note for the run sheet — the
  Release-configured host library runs 700 frames in 1.9 s, so the 6,000-frame
  bar is cheap; R0462's "~60 s per 500 frames" came from a different build
  configuration and must not be used to size this run.
