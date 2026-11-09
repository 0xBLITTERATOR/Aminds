# R0556 — Spooky Town's missing pictures

**Status: Gate 4 host evidence DONE and the six board images BUILT 2026-11-09 (`docs/gate4_host_evidence.md`; the run sheet `tests/target/run_sheet_r0556_it.md`); the board sitting is next, and it is Francesco's alone.** *(Before: Gate 3 DONE on the host 2026-11-08 (on Opus, the `gate-new-mechanism-implementation` subagent): `docs/gate3_implementation_notes.md`.)* *(Before: RATIFIED 2026-11-08; Gate 3 next (on Opus).)* His words, verbatim: *"R0556: R1 a, R2 a, R3 a, R4 a, R5 a, R6 a»"* (`docs/domande_ratifica.md`: R1 a, ADR-0036 A4; R2 a, ADR-0026 A2 and ADR-0037 A2; R3 a, the dead D stores kept with a comment; R4 a, one patch `reference/corrections/R0556_spooky_pictures.patch` and one tag `frozen-reference-r0556`; R5 a, Gate 3 on Opus; R6 a, the six-kernel sitting). *(Before: Gate 1 revision 2 WRITTEN (2026-11-08), after Gate 2 attempt 1 PASS WITH CONDITIONS** (`docs/gate2_blind_review_1.md`: B1 the evidence-class label, B2 the §2.3.1 reading; C1-C14). Gate 0 DONE: family B's cause found (`docs/research/r0556_missing_pictures/gate0_findings.md` F1), family A prototyped (F3). His decisions, verbatim: *"Accetto questa base per cambiare la regola C-BL21"* and *"1.si"*. **B1 disclosed to him:** revision 1 mislabelled C-BL21's evidence as R0450/R0504's class; it has no original-hardware observation. His reconfirmation, verbatim: *"C-BL21:Confermo;  BPU = 7: Confermo"*. The drafts: `docs/adr_0036_a4.md`, `docs/adr_0037_a2_0026_a2.md`. Next: the Italian question page and his ratification.)*

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`). It runs beside R0555 (Gate 1, revision 2 pending): R0555 changes the cores schedule (`am_bus.c`, `am_machine.c`, `am_memory.c`, the board's presentation); this release changes the Frozen Reference and the machine's chipset and Denise. The two meet at integration only (`CONCURRENT_RELEASE_PROTOCOL.md`, dependency gating; the later of the two to freeze rebases).

**Model.** Opus 5.5, the session in force (a rule 14 deviation; the default is Sonnet). A Reference correction changes ratified conventions, so Gate 2 runs blind on Opus (`gate-architecture-review`), as R0549's and R0551's did.

## What opens it

He sent nine pictures of *Spooky Town*, with the words *"Queste sono delle immagini di quello che Aminds non mostra ma i video su youtube e la demo su amiberry mostrano."* They are mapped onto the host run in `docs/research/spooky_town/findings.md`, F5. Not committed: they are ADF-derived.

His answers, verbatim, 2026-11-08: *"1.si, 2.non lo so, 3.niente è stato un errore mio, quello aminds lo mostra bene, 4. R0556: si, apri"*. They answer the four questions asked after F5, in order:
1. *"si"*: he accepts the indirect evidence on BPU = 7 (the ECS-Agnus photograph, WinUAE, vAmiga, the demos themselves) as a sufficient basis (`docs/research/spooky_town/bpu7_sources.md` §6 item 1, the gate it names as his).
2. *"non lo so"*: whether the YouTube videos were recorded on real hardware is not known.
3. Picture 3 (the skeleton) is shown correctly: *"niente è stato un errore mio"*.
4. *"R0556: si, apri"*.

## Scope: two families

**Family A — BPU = 7 ("HAM7"), his pictures 4, 5, 6 and 9.**
- *Spooky Town* writes BPLCON0 = `$7A00` at t = 100-110, 155-165 and 200-210. The machine and the Reference draw those stretches black, by conventions CC-14 (Agnus fetches nothing) and C-DN3 (Denise masks every plane).
- **The decision on the trigger is taken** (answer 1).
- **What Gate 0 must settle before an ADR:**
  - the exact rule, lores only:
    - Agnus fetches with the 4-plane pattern (planes 5 and 6 get no slot, no pointer increment, no modulo);
    - Denise decodes 6 planes, with planes 5 and 6 from the current BPL5DAT and BPL6DAT;
    - EHB and HAM then follow their existing six-plane rules;
    - hires BPU = 7 stays as today;
  - where planes 5 and 6 get their value in the machine's Denise (the record's BPLxDAT writes, the copy at the BPL1DAT write);
  - that the acceptance set never writes BPU = 7 (checked, not assumed);
  - the tests that pin the old convention (`test_bitplane_dma.c` group 8, `test_denise_playfield.c` `:1951-1968`), amended where they live;
  - the hypotheses recorded as such: OCS = ECS (the one photograph is ECS-Agnus), and the HAM case inferred, not observed (answer 2 leaves no direct capture).

**Family B — blitter-drawn objects missing or broken, his pictures 1, 2, 7 and 8.**
- **The scenes (F5):**
  - picture 1, the dancer (t ≈ 283-296): orange blocks with black lines;
  - picture 8, the crystal over the skull wall (t ≈ 136-150): holed pillars, no crystal;
  - picture 2, the white runner (t ≈ 252-264): absent;
  - picture 7, the cathedral: located at Gate 0, t ≈ 121–127 (F1).
- **The cause was found at Gate 0** (`docs/research/r0556_missing_pictures/gate0_findings.md` F1: LINE blits with BLTCPT ≠ BLTDPT under C-BL21). What Gate 0 had to find, as the document opened:
  - which blits draw these objects (the demo's BLTCON0/1, fill and line modes, the D-only and no-C cases, the sizes) and what the machine does differently from the AHRM;
  - R-BL-IDLE's held rule 2 (fill mode with D and without C) is one candidate, untested;
  - R-SPOOKY-CREDITS (the credits' black strips) and the pillars' holes may share the cause.
- A host prototype must then reproduce his pictures (compared by eye, by him; ADF-derived pixels are not committed).

## What it is not

- Not performance: that is R0555.
- Not *Capricorn One*'s presentation counters (R-PRES-F13, accepted as a disclosed difference).

## Gates

| Gate | state |
|---|---|
| 0 | DONE 2026-11-08: F1 (family B's cause), F3 (family A's prototype) |
| 1 | revision 2 written (after Gate 2 attempt 1): the ADR(s): the Reference correction (ADR-0023 A1's base-plus-patch), CC-14 and C-DN3 amended for A; B's by its cause |
| 2 | blind, Opus |
| 3 | DONE 2026-11-08 (host): the ADR texts applied; the specification first; the test failing 17 of 42 checks in each unchanged tree, then 0; the machine; the Reference by one patch (`R0556_spooky_pictures.patch`, sha256 `7f06f2bc…`); all 11 mutants killed in both trees; README step 6 with the patched Reference: the three titles' F lines equal `golden/`; the Oracle at epsilon = 0 on the three titles and *Spooky Town*; the counters 0/0 on the three titles, 108,597 / 3 on *Spooky Town*; `verify` on a clean clone PASS at `5f3ff291` (exit 0, 33,108 `[PASS]`; the first run, at `87b8e184`, stopped at R0445's hoists test, a test-side chain re-derived) |
| 4 | host: the acceptance set at epsilon = 0 (goldens unchanged unless a title uses BPU = 7 or the B mechanism, which would be a finding); the board: his eye on the scenes |
| 5 | freeze, the Reference's new tag |


## Coupling with R0555

R0556 changes *Spooky Town*'s Denise work: six-plane HAM in the three stretches, and drawn and filled objects in the four LINE scenes. R0555's *Spooky Town* readings (K and F) are therefore re-taken on the integrated tree (G2 C12).
