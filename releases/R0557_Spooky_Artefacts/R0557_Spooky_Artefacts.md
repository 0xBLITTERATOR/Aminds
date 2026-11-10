# R0557 — Spooky Town's two artefacts (the credits' background and the skull columns)

**Status: Gate 0.** Research record: `docs/research/r0557_spooky_artefacts/gate0_findings.md`. No `src/` or `reference/` change has been made.

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`). It runs beside R0555 (the cores schedule). Rows: R-SPOOKY-CREDITS and R-SPOOKY-COLUMNS.

**Model.** Gate 0 on Sonnet 5.5 (the Gate Model Policy's default). Gate 0 finds no new architecture, so no escalation is proposed (findings §8).

## What opens it

His words, 2026-11-10, verbatim: *"R0555: L sì; D1 a; D2 a, apri R0557"*. The two rows came out of the R0556 sitting of 2026-11-09 (his photographs, the same black areas on the board and on the host, identical before and after R0556):
- R-SPOOKY-CREDITS: irregular black areas, flickering, on the background of the credits, t ≈ 300-350 s; his words *"nel backgound presentano aree in nero con flicker"*.
- R-SPOOKY-COLUMNS: holes and black strips in the skull columns behind the skull and crystal, t ≈ 140-150 s.

## Gate 0 result (summary; the record has the evidence)

Both are one fidelity difference, shared by the Frozen Reference: both backgrounds are **sprite** graphics; the demo's Copper loads the sprite pointers at line 24; the machine's sprite DMA fetches each channel's first control pair at **line 1** (convention CC-21, ADR-0028), from the previous field's stale pointers. With the first control fetch at line 25 (PAL) the credits and the columns are complete and stable (scratch switch on the host). The line-25 reading is the demo's lower bound and what WinUAE (`975a167c`) and vAmiga (`7ae95310`) implement (hypothesis-grade); the AHRM is silent on the line. It would move the goldens of *Workbench 1.3* and *State of the Art* (not *Capricorn One*).

## Scope (proposed)

- One Reference correction by base plus patch (ADR-0023 A1), with an ADR-0028 amendment re-deciding CC-21's line, and the machine changed alike.
- The tests that pin CC-21 amended where they live; a new test of the demo's pattern.
- The two goldens re-recorded, after Gate 3 explains why each moves.
- Out of scope: performance (R0555), the HAM scenes' speed, anything not sprite DMA.

## Open questions for him

1. **Evidence class.** Accept "the first control fetch is at line 25 (PAL)" on the demo's own program plus the two agreeing cross-checks, as R0556 accepted C-BL21 (the primary manual is silent)? Or first a real-hardware sitting (a small program that loads SPRxPT at line N and reports the header used)?
2. **The goldens.** Accept that *Workbench 1.3* and *State of the Art* goldens are re-recorded (Oracle stays at ε = 0 with both trees corrected), after Gate 3 shows why each moves?
3. **Scope.** PAL only (the 312-line machine), or NTSC's line named too?
4. **The DMACON corner** (sprite DMA switched off and on during lines 1-24): decided at Gate 1 by the ADR, with his sight.

## Gates

| Gate | state |
|---|---|
| 0 | DONE (this record), awaiting his decisions |
| 1 | the ADR-0028 amendment (CC-21) and the Reference correction's text |
| 2 | blind review |
| 3 | host: test, machine, Reference patch, goldens |
| 4 | host acceptance set; the board sitting is Francesco's alone |
