# DISK MENU MILESTONE — Persistent State

**Read this file first** when working on the Disk Menu. It is the resumption point for this milestone. It is not normative: where this file and the Manifest, the Roadmap or an ADR disagree, **they win** (§11.1), and this file is the one to fix.

**OPENED 2026-11-16 at Gate 0.** It is the milestone that Roadmap v2.2 adds (§7, §8, §9B *Disk Menu*). Francesco approved v2.2 the same day: *"Roadmap v2.2: «approvo» ; Q5, il font: a, disegnato da noi"*. He then chose to open it **beside SIMD Paths**, with its own state file: *"1:a;2:a;"* (question 1, "accanto, con un suo file di stato").
- **SIMD Paths stays open:** `SIMD_PATHS_MILESTONE_STATE.md` is still active, with R0561 held and R0563 (R-SPEED-SPOOKY closed 2026-11-16, "ok chiusa spooky a ratio=100").
- **Release numbers** continue in one sequence across both milestones.
- **Integration** into `main` is serialized under `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`.

## What to read, and in what order

1. `Aminds_Strategic_Roadmap_v2.2.md` §9B *Disk Menu*, and `docs/roadmap_v2_2_covering_note.md`: his five answers and why.
2. The research:
   - `docs/research/osd_hal/findings.md`, the board side: drawing on core 0, font, input, Amiga time, catalogue, the clauses touched;
   - `docs/research/osd_drives/findings.md`: why DF1–DF3 are not in this milestone.
3. `Aminds_Development_Manifest_v2.2.md`:
   - §6.3: HAL boundaries are Francesco's;
   - §1.8 and §2.7: "does not attempt to improve the Amiga"; "closer to turning on a computer than launching an emulator application";
   - §4.4.
4. **The ADRs this milestone touches:**
   - ADR-0034 (the RP2040 packet contract, D4; A1 the precedent for a new packet type);
   - ADR-0068 (the input port; D3 step 2, A1); *(2026-11-16, R0564 Gate 0: this said "D2 step 2"; the observer rule is D3 step 2, `docs/adr/0068-hal-models-at-the-barrier.md:205-210`. Fixed, not worked around.)*
   - ADR-0070 (D1: hash images refuse a swap);
   - ADR-0071 (the swap in Amiga time);
   - ADR-0059 and ADR-0060 (storage; FatFs call sites S3.4);
   - ADR-0058 (A2: no per-pixel test; A3; A4);
   - ADR-0081 (D8.3/D8.4: the frame hash ahead of the framebuffer);
   - ADR-0084 (core 2 never writes a pixel, D4.3).
5. R0479 (`releases/R0479_Runtime_Disk_Change/`, the gesture and the catalogue) and R0529 (the swap in Amiga time).
6. `docs/guides/GATE0_RESEARCH_PROTOCOL.md` and `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`.

## The objective, from the Roadmap

*"**Choosing the diskette from a menu, not by cycling.** ... **F12** opens it, the arrow keys choose an image from the catalogue, Return inserts it through ADR-0071's own eject, interval, insert, Escape or F12 closes it."* (`Aminds_Strategic_Roadmap_v2.2.md` §9B.)

His decisions, each a premise:
- **DF0 only** (Q2 a);
- **F12, never seen by the guest,** through a new RP2040 packet type (Q3 a);
- **the machine keeps running** (Q4 a);
- **a font drawn by the project** (Q5 a).

## The acceptance, as the Roadmap states it

*"on the board, *Eon (The Black Lotus)* runs from disk A to its title on disk B with the swap made from the menu; with the menu never opened, the shipped image's Oracle verdict and *Spooky Town*'s rule L reading are unchanged; with the menu open, core 0's cost is measured on the board and the guest receives no key it did not see pressed."*

## Standing constraints

- **No machine code.** The menu, the catalogue and the input filter are HAL-side. The swap is the machine's existing insert and eject. The Reference is not touched.
- **Architecture before implementation.** Every clause the research lists as amended goes into an ADR or amendment, with a blind Gate 2 and his ratification, before any code (§6.3).
- **The RP2040 firmware and the Pi image ship together.** Flashing the RP2040 is a step on his hardware: it is his, like every board step.
- **Bare-Metal Target Validation** is Francesco's alone.
- **No ROM bytes, no Topaz.** The font's drawing is recorded as its provenance (`src/hal/rpi4/flip_cal.c:39-50` holds the first glyphs).
- **The 16-image limit** (`AM_DISK_SELECT_MAX`) has no recorded reason (No Magic, §7.2). The first release states the bound and its reason.

## Release ledger

| release | scope | state |
|---|---|---|
| **R0564** | The Disk Menu, first release: the F12 packet, the input filter, the menu on core 0, the font, the catalogue bound | OPENED 2026-11-16 at Gate 0 (`releases/R0564_Disk_Menu/`); **ADR-0086 RATIFIED 2026-11-17** (*"R0564: ratifico; tutte a»."*, as received: every question (a)); Gate 1 (spec rev 2) and Gate 3 began 2026-11-17; **T-ID failed** (the ratified per-line test changed `fb_on_line`); **Amendment A1 (the sink switch, his "S") RATIFIED 2026-11-18** ("a: ratifico (Recommended)"; "a: sì, anche aperto (Recommended)"); Gate 3 resumes on spec revision 3. |

## Register

| row | what | owner | trigger |
|---|---|---|---|
| R-DM-DRIVES | External drives DF1–DF3 (his original "sino a 4"). On the host model they fail the Oracle against the Reference. Options B (a machine profile) and C (a Reference extension, which needs a Manifest ruling) are in `docs/research/osd_drives/findings.md` §4. | Francesco | after the menu ships, or at his word |
| R-DM-WPROT | Write protect per diskette: absent today (`am_drive.h:451`). Adding it is a machine change (ADR-0061, ADR-0059). | Francesco | a title that needs it, or his word |
| R-DM-GAMES | Video games after *Eon* (his order of 2026-11-15). Not in v2.2; whether they need a milestone is his decision. | Francesco | *Eon* closed |
| **C-DM1** (new) | the catalogue's bound, 256 entries, a convention with a stated reason (D6.1) | Francesco | a collection larger than the bound, or his word |
| **R-DM-FWHASH** (new) | the unmodified firmware rebuilt here is `f65bab8c…`; the one recorded at R0472's sitting 3 is `b7de1f53…`; the sources are identical since `f7781bd0`; the cause is not found (Context 17). **Consequence: the firmware on his RP2040 now is the only known copy of a known-good firmware, and boot 0 overwrites it**; no copy of the `b7de1f53…` file was found in the two build locations searched (the one firmware file in R0564's tree is the rebuild, `/home/francesco/aminds-build/r0564-gate0-rp2040/`); hence D8.5 and Question 18. Gate 3 records both hashes and searches for the file; boot 0's failure rule uses the rebuild to separate toolchain from change | the milestone | the cause found (a reproducible build), the file found, a firmware rollback needed, boot 0's failure rule fired, or the saved flash's comparison with the rebuild (Question 18 (a)) |
| **R-DM-OLDIMG** (new; **narrowed in rev 2**) | the old-image behaviour with HOST packets is shown over the probe's domain (one HOST press after an aligned stream, every next packet, a fixed tail); Context 6's rule says why no other ARG can phantom in an aligned stream; a stream already misaligned (line damage) is today's bad-frame regime and is not claimed | the milestone | a phantom or a loss seen on an old image with the new firmware; any later HOST code or type (D1.2's rule and T-OLD re-run) |
| **R-DM-COST** (new) | core 0's cost of the panel is computed, not measured (D4.6), under the assumption of D4.5 **Restated by A1 (RATIFIED 2026-11-18; A1-2 (a)):** with the menu open the copy is added, not net: computed +340..375 µs a field, 680..750 µs in the field of the open or of a change; rule L must hold in every window of boot 4 with the menu open; a failure returns the release to Gate 1, with F (a full second line function, about zero net) as the alternative. With the menu closed, nothing is added in the line function; LTO changes inlining in unedited core-0 code (A1 Context 7), guarded by boot 2. | R0564's sitting (boot 4) | the board reading; a rule-L failure with the menu open returns the release to Gate 1 |
| **R-DM-SINGLEBUF** (new, rev 2) | a single-buffered framebuffer can show a panel change half drawn for one field (D4.3) **Restated by A1.9 (RATIFIED 2026-11-18):** and, under A1, each covered row holds Denise's pixels between the base's stores and the copy, every field, which scan-out can show as a speckle inside the panel. Flip images are unaffected. | the milestone | a sitting on a single-buffered grant |
| **R-DM-STOPFRAME** (new) | the load's stop shows a frozen frame (the `Inserting` frame if Question 7 is a; the last published one when the take is made by D7.3's 6-field bound, counted `dm_take_late`) | R0564's sitting (boot 5) | his eye judges the stop unacceptable, or `dm_take_late` non-zero on a sitting |
| **R-DM-CP437** (new) | names with bytes outside `0x20..0x7E` show substitutes; two such names can look alike (D5.1) | the milestone | a name on his card that the panel does not let him tell apart |
| **R-DM-FONTCMP** (new; **limit added in rev 2**) | the provenance comparison covers only the fonts installed on the build machine (no Topaz, no C64 ROM) (D5.3 (4)); **and the "no font file opened" statement certifies what was opened, not the drafting model's recall** (D5.3 (3); Context 12) | Francesco | his word to compare with another source |
| **R-DM-CALFONT** (new) | 6 of `flip_cal.c`'s 16 glyphs are identical to Hebrew-VGA8's (Context 12); they stay as they are by Question 13's recommended answer | the milestone | the next release that edits `flip_cal.c`, or its glyphs entering a shipped image |
| **R-0070-SWAP** | Disk swaps in the board comparison (media provenance, the disk change against /KBRST, R-0069-M2) (ADR-0070 D1). OPEN. **Re-homed from SIMD Paths' register 2026-11-17** by his Question 12 (a) of ADR-0086 ("R0564: ratifico; tutte a»."). Comparing a swap on the board needs the swap run in the hash image (a change of ADR-0070 D1), the board's field count related to the exporter's key, and R-IC-ADFSIZE and R-SW-EXP first; those two stay in SIMD Paths' register with owner "R-0070-SWAP's release", now this milestone's. Its own release (§6.5). | the milestone | **restated: the first sitting that wants a swap compared** |

Rows from ADR-0086 (ratified 2026-11-17), as its *Register rows it opens* table states them. E-DM-CITE was closed in revision 3 and is not carried.
