# R0557 — Spooky Town's two artefacts (the credits' background and the skull columns)

**Status: FROZEN 2026-11-14** (`docs/gate5_freeze.md`): the columns and the credits whole on the board (*"SI"*), *State of the Art*'s music and picture together (*"si"*), rows 3-6 skipped (*"le salto"*); tag `frozen-reference-r0557`; merged to `main`; shipped image `kernel8-r0557-shipped.img`.

**Earlier status:**  ADR-0028 Amendment A1 RATIFIED 2026-11-10 ("R0557: S1a a, S1b a, S1c a, S2 a, S3" (S3 without a letter; asked, he answered) "S3 b"); Gate 2 closed on its two attempts, all findings answered, no third pass (the coordinator's call: revision 3 discharges attempt 2 textually and the design is unchanged). Gate 3 next, on branch `r0557-gate3` cut from `r0555-gate3` (R0555 not yet frozen; R0557 rebases onto `main` after R0555's freeze).** *(Before: Gate 1 revision 3.)*

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`). It runs beside R0555 (the cores schedule). Rows: R-SPOOKY-CREDITS and R-SPOOKY-COLUMNS.

**Model.** Gate 0 on Sonnet 5.5 (the Gate Model Policy's default). Gate 0 finds no new architecture, so no escalation is proposed (findings §8).

## What opens it

His words, 2026-11-10, verbatim: *"R0555: L sì; D1 a; D2 a, apri R0557"*. The two rows came out of the R0556 sitting of 2026-11-09 (his photographs, the same black areas on the board and on the host, identical before and after R0556):
- R-SPOOKY-CREDITS: irregular black areas, flickering, on the background of the credits, t ≈ 300-350 s; his words *"nel backgound presentano aree in nero con flicker"*.
- R-SPOOKY-COLUMNS: holes and black strips in the skull columns behind the skull and crystal, t ≈ 140-150 s.

## Gate 0 result (summary; the record has the evidence)

Both are one fidelity difference, shared by the Frozen Reference: both backgrounds are **sprite** graphics; the demo's Copper loads the sprite pointers at line 24; the machine's sprite DMA fetches each channel's first control pair at **line 1** (convention CC-21, ADR-0028), from the previous field's stale pointers. With the first control fetch at line 25 (PAL) the credits and the columns are complete and stable (scratch switch on the host). **AHRM node0169 (found by Gate 2 attempt 2) puts the pointer-update interval at lines 0-25 on PAL and 0-20 on NTSC**: a line-1 fetch contradicts the manual's procedure for rewrites at lines 2-24, and 25 is the interval's end. That the fetch is *at* 25 and not at 26 stays a convention (the demo is consistent with 25-43, an intent bound whose premise is [inferred]; WinUAE `975a167c` and vAmiga `7ae95310` count as one hypothesis). It would move the goldens of *Workbench 1.3* and *State of the Art* (not *Capricorn One*).

## Scope (proposed)

- One Reference correction by base plus patch (ADR-0023 A1), with an ADR-0028 amendment re-deciding CC-21's line, and the machine changed alike.
- The tests that pin CC-21 amended where they live; a new test of the demo's pattern.
- The two goldens re-recorded, after Gate 3 explains why each moves.
- Out of scope: performance (R0555), the HAM scenes' speed, anything not sprite DMA.

## His answers to the Gate 0 questions, verbatim, 2026-11-10

*"R0555 A1: ratifico. R0557: Q1 a, Q2 a, Q3 a"*. Only the second sentence concerns R0557. The questions as asked (Italian; summarised):

- **Q1:** (a) accept line 25 as the first control-fetch line, on the demo's evidence plus the two emulators, the same evidence class as R0556; (b) a real-Amiga test first. **His answer: a.**
- **Q2:** (a) re-record the *Workbench 1.3* and *State of the Art* goldens, **but only after Gate 3 has explained every difference and checked that the new frames are the right ones**; (b) stop. **His answer: a.**
- **Q3:** (a) PAL only; (b) name NTSC's line too. **His answer: a.** *(Re-asked as S3 after node0169 and node018A gave NTSC's interval end, 20.)* Q1 a likewise re-asked as S1a-c.

## What Gate 3 owes for Q2 a (named, binding)

0. **Candidate causes (widened by Gate 2 C6):** the 68000's grants in line 1's sprite slots; the blitter's odd-slot rule; a header read at line 25 from words or a pointer that changed after line 1 (the mouse-pointer sprite's header first: the OS moves it from the vertical-blank interrupt); a sprite with VSTART in 2-24; the armed flag on lines 1-24. *Capricorn One* identical does not discriminate between them.
1. **Run down why *Workbench 1.3* moves from field 530** (17 F lines in the scratch run) **and *State of the Art* from field 238** (a 32 × 139-pixel strip in one field, then a one-sample audio shift from field 244, 11,032 F lines in all): which sprite, slot and instruction sequence each starts at.
2. **Check that the moved frames and the moved sound are the right ones** (what the manual and the program intend), not merely different.
3. **If they are not, return to Francesco** before any golden is touched.
4. Only then re-record the two goldens, by the procedure R0549 and R0551 used. ***Capricorn One* must stay identical** (it did in the scratch run).

## Carried to the register at Gate 3's close (Gate 2 N3)

Both emulators also suppress sprite DMA on the field's **last** line; the machine does not, and A1 does not propose it. A row: trigger, a sprite channel reaching VSTOP = the last line, or hardware evidence.

## Gate 1 (drafted)

- `docs/adr_0028_a1.md`: ADR-0028 Amendment A1 (the first amendment of that file), CC-21 re-decided to line 25 on PAL; hypothesis-grade evidence and the carried-over trigger; the design points decided (DMACON corner, a channel active across the wrap, interlace, NTSC out of scope with a note and no refusal); the base-plus-patch shape and the tests amended where they live.
- `specs/test_sprite_control_line.md`: the new test (stale pointers at line 1, the Copper's SPRxPT write at line 24, the header read at line 25), failing on the unchanged tree.
- `docs/domande_ratifica.md`: the ratification questions in Italian (S1 the rule's text with the §2.3.1 reading and the corrected evidence label, S2 the DMACON corner, S3 NTSC's behaviour; revision 2 tells him what the review found).

**Ordering.** R0555 (branch `r0555-gate3`) freezes and merges to `main` before R0557. R0557's Gate 3 rebases onto `main` after that freeze. Gate 1 touches no code.

## Gates

| Gate | state |
|---|---|
| 0 | DONE 2026-11-10; his Q1 a, Q2 a, Q3 a |
| 1 | DRAFTED 2026-11-10 (ADR-0028 A1, the test spec, the ratification questions); his S1-S3 pending |
| 2 | blind review, on the A1 draft (the coordinator) |
| 3 | after R0555 freezes: rebase on `main`; the test first; machine, Reference patch, mutants; the Q2 a duties; goldens |
| 4 | host acceptance set and a host Oracle on *Spooky Town*; the board, his alone: the H-image Oracle on all three titles, his eye on *Workbench 1.3* and *State of the Art* at the moved fields and on *Spooky Town*'s two scenes, his ear on *State of the Art*'s sound from field 244 |


## His ratification, verbatim, 2026-11-10

The questions as asked are in `docs/domande_ratifica.md` (revision 3). His first reply: *"R0557: S1a a, S1b a, S1c a, S2 a, S3"*. S3 had no letter, so the session asked him, without interpreting, whether he meant (b), NTSC at line 20, or (a), NTSC kept at line 1 with a note. His reply: *"S3 b"*.
