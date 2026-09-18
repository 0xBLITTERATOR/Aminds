# R0465 — The guest-drawn raster shears

**OPENED 2026-09-16** under Manifest §28.3, on Francesco's decision of the
same day, out of **R0462's Gate 4 §7.2 NO-GO**. Owner: the **Platform
Output** track, which survives its milestone's closure and already owns rows
in `PLATFORM_INPUT_MILESTONE_STATE.md`.

## The finding

With `Wb13_1.adf` in DF0, Kickstart 1.3 boots AmigaDOS off the diskette and
runs commands for about 3,200 frames. **Workbench's screen is never drawn**,
and the screen that is drawn — an AmigaDOS screen in the Workbench palette,
carrying the boot's text — has a **sheared raster**: each line's pixels
drift diagonally instead of sitting in rows.

Evidence, committed with R0462's Gate 4:
- `releases/R0462_Drive_And_Medium/docs/gate4/screen_dos_text_f9000.png` — the sheared guest screen;
- `releases/R0462_Drive_And_Medium/docs/gate4/screen_hand_nomedium_f500.png` — the ROM's own hand, drawn correctly in the same session, through the same sink;
- `releases/R0462_Drive_And_Medium/docs/gate4/kickstart_host_run.md` — the run and its reasoning.

## Why it is not R0462's

1. **The disk side is demonstrably healthy:** 131 structurally valid track
   reads, `bad_sectors` 0, the medium byte-identical afterwards, and DOS
   loading and running commands off the diskette. Corrupted sector data
   would give garbled glyphs, not a geometrically sheared raster.
2. **The same instrument renders the ROM's screen correctly.** The disk, the
   hand and the sheared text all reach one display sink; only the
   guest-drawn screen shears.
3. The screen that shears is the **first non-ROM screen this project has
   ever drawn** — a configuration no earlier release exercised.

   > **Corrected at Gate 0, 2026-09-16.** This bullet originally read
   > *"`BPLCON0` reads `$0302` with LACE set and the Copper rewriting it per
   > line"*. **Both halves are false**, and the register snapshot falsifies
   > them: `AM_CHIPSET_BPLCON0_LACE` is bit 2 (`0x0004`), which `$0302` does
   > **not** set, and `$0302` is only the end-of-list value with BPU = 0 — the
   > screen runs at `BPLCON0 = $A302` (HIRES, BPU = 2). The Copper writes
   > BPLCON0 **twice per frame**, not per line. Interlace is not involved in
   > this defect at all. The sentences are corrected here rather than deleted,
   > because they were the reasoning that opened the release.

§6.5 therefore keeps it out of R0462, which is frozen with §7.2's GO owed.

## What this release owes

- **Gate 0: COMPLETE 2026-09-16** (`docs/research_gate0.md`). The question it
  was opened with — model or sink — is answered: **the model's own fetch**.
- **The instrument:** the shear is reproducible on the host with
  `releases/R0462_Drive_And_Medium/tests/host/ks_disk_run.c`, so this
  release does not need the board to start.
- **The bar:** §7.2's run repeated, and Workbench's screen drawn within
  6,000 PAL frames — the budget R0462's Gate 4 fixed by measurement.

## Gate 0's answer, in one paragraph

Kickstart programs `DDFSTRT/DDFSTOP = $3C/$D0` with modulo 0 and 80-byte
bitmap rows. **ADR-0026 D3's stop rule fetches 39 words — 78 bytes — per plane
per line for that pair**, so each line starts one hires word short of its row
and the error accumulates down the frame. Rounding the stop up to the
DDFSTRT-anchored 8-CCK block gives 40, and the **Workbench 1.3 screen is then
drawn correctly at frame 3,500** (`docs/evidence/pat_f03500.png`). The AHRM
never prints the pair `$3C/$D0`; the figure 39 comes from node0072's
programmer relation alone, and that relation is falsified by the manual itself
at `$18/$D8`, where it gives 50 and node0085 prints **49**. An independent
re-derivation (`docs/analysis/ddf_rule_check.c`) shows the amended rule keeps
**all six AHRM figures — four printed, two derived** — and changes only hires windows with span ≡ 4
mod 8, by exactly one word, never in lores.

## Status

**GATE 4 PASSED ON BOTH HALVES. GATE 5 IS BLOCKED ON ONE FILE — 2026-09-17.**

Gate 0 complete; ADR-0026 Amendment A1 **RATIFIED** 2026-09-17 (*"Ratifico A1
rev 5"*); Gate 1 closed the same day; Gate 3 the same day; Gate 4 below.

- **Host half: GO** (`docs/gate4/host_half.md`). Workbench 1.3 is drawn
  **unsheared at frame 3,190** of the 6,000-frame budget and still drawn,
  pixel-identical, at 6,000. `BPL1PT`/`BPL2PT` advance **+80 on all 255
  line-to-line deltas, drift 0**, where the frozen pre-repair dump re-parsed
  reads +78. The committed implementation reproduces Gate 0's scratch-patch
  evidence **exactly** — `lines_f00700.txt` byte-identical, 0 differing pixels
  of 284,544 against `pat_f00700.png` and `pat_f03500.png` — which is what
  proves the clause that shipped is the clause that was measured. §7.2's five
  disk figures are unchanged from R0462, so **R0462's owed §7.2 GO is
  discharged on the host**.
- **Board half: the screen is clean.** On the Pi 4 (image `r0467-ks-after`,
  UART in `R0466/docs/evidence/uart_board_boot2.txt`) the AmigaDOS window was
  drawn over the Workbench backdrop with its text rows aligned and the window's
  **right border straight** — the discriminating feature, because the defect
  drifted each line by one hires word and turned exactly that border into a
  staircase. It is the same screen class R0462 committed **sheared** as
  `R0462/docs/gate4/screen_dos_text_f9000.png`.

**Why this is not yet frozen, and it is not a formality.** Manifest §32.4 makes
validation evidence part of Documentation Completion, and the board half's
evidence is **a photograph that lives outside this repository**. The record
cannot show what the verdict rests on. Freezing here would mean writing *proved
on the board* into Aminds history with the proof held somewhere the history
cannot reach.

**The one thing owed: Francesco drops that image into `docs/gate4/`.** One file
copy, and this release freezes with everything else already in place — host
`verify` **rc=0, 29,365 `[PASS]`, 0 `[FAIL]`**, the A1 Gate 2 history moved to
`docs/adr_history.md`, and every residual carrying an owner and a trigger.

## FROZEN — Gate 5, 2026-09-18

**The photograph landed** (`docs/gate4/screen_board_dos_unsheared.jpeg`, given a
citable name; Francesco took it on 2026-09-17) **and the session inspected it
before writing this line**, as his standing rule requires of any bare-metal
capture: the AmigaDOS window's text rows are aligned and **its right border is
straight top to bottom** — the discriminating feature, because the defect drifted
each line by one hires word and turned exactly that border into a staircase. The
title bar is solid, the startup-sequence's own output is legible (`AMINDS R0462
disk write test`, `wrote DF0:aminds.txt`, the `1>` prompt with its cursor), and
the Workbench backdrop with its drawer icon sits below. It is the same screen
class R0462 committed **sheared** as `R0462/docs/gate4/screen_dos_text_f9000.png`.

**Definition of Done (§32), item by item.** *Functional:* Workbench 1.3 drawn
unsheared at frame 3,190 of the 6,000-frame budget on the host, and the board
screen clean. *Technical:* the committed implementation reproduces Gate 0's
scratch-patch evidence byte for byte — `lines_f00700.txt` identical, 0 differing
pixels of 284,544 against `pat_f00700.png` and `pat_f03500.png` — so the clause
that shipped is the clause that was measured; `verify` read **29,365 `[PASS]`,
0 `[FAIL]`** at Gate 4 and the tree reads **29,384 / 0** today, two guards having
joined it since. *Validation:* host and board both, and §7.2's five disk figures
unchanged from R0462, which discharges **R0462's owed §7.2 GO on both halves**.
*Documentation:* this document, `docs/research_gate0.md`, `specs/`,
`docs/gate4/host_half.md`, ADR-0026 Amendment A1 with its Gate 2 history moved to
`docs/adr_history.md`, and every residual carrying an owner and a trigger.

**What it cost:** one clause in `am_chipset.c`, seven test sites, and four blind
Gate 2 attempts over five revisions.

**What it bought:** the first non-ROM screen this project ever drew comes out
right. The rule was independently confirmed four times by four blind reviewers,
each re-deriving it from scratch, and the dissent it creates is disclosed in two
classes rather than averaged away.

**The gap that held this release open for a day was not technical.** Gate 4
passed on both halves on 2026-09-17; the freeze waited because the board
evidence was a photograph outside the repository, and §32.4 makes validation
evidence part of Documentation Completion. Freezing then would have written
*proved on the board* into Aminds history with the proof held where the history
cannot reach it — the same failure, in a nicer suit, as a citation to a document
that does not carry the claim.

### What Gate 2 cost, and what it bought

**Four blind attempts over five revisions** — `docs/gate2_review_attempt{1,2,3,4}.md`
with their dispositions. The fourth returned **PASS WITH CONDITIONS, no
blockers**, and recommended against a fifth.

**The rule never moved.** It was independently confirmed **four times by four
blind reviewers**, each re-deriving it from scratch rather than inheriting: 552
differing masked windows, 11,040 raw, 0 lores, 0 differing by other than one
word, 0 with clamped span ≢ 4 mod 8. The fourth reviewer also enumerated both
dissent classes itself, rebuilt the committed checker and diffed its output byte
for byte, and re-ran the equivalence script to a byte-identical result.

**What failed, three times, was this project's own documentation**, and each
round taught a sharper lesson about why:

1. claims written furthest from the artifact that must satisfy them;
2. claims repaired in one artifact and not in its twin;
3. a **phrase** sweep cannot find a **finding** restated in different words;
4. and even a finding-list pass leaves residue where a finding sits inside a
   narrative sentence rather than a claim.

Two substantive corrections came out of it and are in the ratified text: the
emulator dissent is **two classes**, not one — 49 windows at one word through
F-BP9's untouched clause, and **24 at two words through the amendment's own `$D8`
guard**, a class *created* by this change and disclosed as the declared price of
keeping Decision 2's `$DB` bound true — and the cost is **`min(BPU, 4)`** claimed
colour clocks, **+2 at Kickstart's own BPU 2**, not a flat 4.

### What Gate 3 owes

Six test sites, not one: `:949`'s figure, the oracle `ddf_units` (`:270-285`,
**independent by construction**, so the figure and the oracle move together or
group 5 fails against itself), its header comment, the file description,
`ddf_end` (`:288-297`), and **a new HIRES inverted-window case** — the one hazard
this amendment creates, and one the existing lores CC-15 case cannot guard.
