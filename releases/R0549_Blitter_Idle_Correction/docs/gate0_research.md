# R0549 — Gate 0 research record: the blitter's idle template cycles (R-BL-IDLE, R0507's rule 1)

**Model in force: Opus 5.5** (`claude-opus-5-5`). This step ran as a delegated fork of the orchestrating session. **Recorded deviation (rule 14):** Gate Model Policy rule 11 puts Gate 0 on Sonnet. Opus was the model in force, and no fallback was observed. Settings were read, not assumed: `.claude/settings.json` carries no model pin.

**Tree:** `main` at `b2557664`. This is research only: nothing in `src/`, `include/`, `reference/`, `tools/`, `tests/`, `golden/`, the ADRs, the Manifest or the Roadmap was edited. The ROM and the ADFs were read in place, and no content byte is quoted. The measurements are R0547's (`docs/research/r0547_sota_music_tempo/`), taken on scratch clones under `/home/francesco/aminds-build/`. This record cites them and does not repeat them.

## 1. The question

C-BL1 (ADR-0036 D5, D10) reads: **"every blit step, idle included, holds one obtained slot"**. R0507's rule 1 says the opposite: **an IDLE entry of the per-word template advances the blit but does not claim the slot, so the 68000 may use it.** The one exception is a LINE pixel's D slot, which stays claimed even when SING suppresses the dot.

Rule 2 of R0507 (fill mode with D and without C costs one more idle per word, which is C-BL19's territory) is **not** part of this release.

**The register row.** R-BL-IDLE (`FROZEN_REFERENCE_MILESTONE_STATE.md:131`) has held this question since R0507. Its trigger is: "a primary statement on either point (the errata, if admitted), or an observation on original hardware of the opening hands scene". C-BL1's own trigger in ADR-0036 D10 is: "hardware trace showing the CPU inside a blit's idle slots with BLTPRI = 1".

**What fired.** On 2026-11-01 Francesco reported an observation on original hardware, recorded in `q_domande.md` and in §4 below.

## 2. Family A — the completeness sweep (A-i, A-ii, A-iv-bis, A-iv-quinquies)

The corpus is the AHRM, ADCD 2.1 HTML, at `/home/francesco/ahrm_adcd21/`: 745 nodes, each as `nodeNNNN.html` plus a `txt/` text layer.

**Method.** The node list is built per pattern with a bare `LC_ALL=C /bin/grep -a -q -E -i` over every `node*.html`, so the command that finds nodes is not the command that prints context. Context was printed afterwards from the `txt/` files, after flattening newlines. The output is in `logs/r0549_gate0_sweep.txt`, which is outside git.

| pattern | nodes returned |
|---|---|
| `BLTPRI` | 002F 0170 024B |
| `BLITHOG` | 012B 025F 0264 |
| `nasty` | 002F 012B 0170 024E |
| `/BLS` | 002F |
| `\bBLS\b` | 002F 023B 023E |
| `idle` | 00F2 01A3 02AB |
| `steal` | 0005 002F 0048 012B 025E 02A1 |
| `free cycle\|free memory cycle\|available.*cycle\|cycles? (are\|is) available` | 0005 012B |
| `blitter.*(cycle\|bus)` | 002F 0060 011B 0123 0127 012A 012B 0170 023F 024B |
| `DMAF_BLTPRI\|DMAB_BLTPRI\|DMAF_BLITHOG` | 012B 025F 0264 |
| `Blitter Speed` | 0118 012A |

A note on the `BLS pin` pattern: it returns nothing because "BLS pin" is broken across an HTML line. The node that carries it, 002F, is already returned by `/BLS`.

**Disposition of every node returned** (A-ii):

| node | what it is | disposition |
|---|---|---|
| **002F** | Appendix A register summary, DMACON bit 10 | **USED**. Quoted in §3 (P1) |
| **0170** | ch. 7, DMA Control, Table 7-6 | **USED**. Quoted in §3 (P2) |
| **012B** | ch. 6, Blitter Operations and System DMA | **USED**. Quoted in §3 (P3, P4, P5) |
| **0127** | ch. 6, Pipeline Register, Table 6-2 | **USED**. Quoted in §3 (P6) |
| **012A** | ch. 6, Blitter Speed | **USED**. Quoted in §3 (P7) |
| **023B**, **023E** | Appendix J, Agnus and Fat Agnus pin lists | **USED**. "BLS* Blitter slowdown I" (P8) |
| **0005** | ch. 1, Amiga Memory System | **USED** as adjacent text (A-v). The custom chips use the 68000's free cycles, and "the Copper and the blitter in the custom chips steal time from the 680x0" (P9) |
| 011B | ch. 6, DMA Channels | consulted. The blitter moves data "whenever the data bus is available" says nothing about idle entries: an abstention (B-iii). *(Completed after the blind Gate 2, N7, 2026-11-01: the same node, line 48, says of a disabled channel "When disabled, no memory cycles will be executed for that channel". That is adjacent text **in A3's favour**, now **USED** in A3.2 to read P4: a disabled channel's place in the sequence executes no memory cycle.)* |
| 0123 | ch. 6, Blitter Done Flag | consulted and irrelevant: BBUSY and the processor running concurrently, with no slot ownership |
| 0048 | ch. 2, About the Copper | consulted and irrelevant: the Copper steals cycles once its WAIT is satisfied. *(Corrected after the blind Gate 2, N7: not irrelevant. "the Copper steals memory cycles from either the blitter or the 680x0" uses "steal" in §4's sense, taking a cycle from a would-be user; it supports §4 and is cited in A3.2.)* |
| 0060, 023F, 024B, 024E, 025E, 025F, 0264 | Appendix B index, the list of tables, index pages | consulted and irrelevant: pointers only, whose targets are listed above |
| 0118 | the chapter 6 table of contents | consulted and irrelevant |
| 00F2, 01A3, 02AB | the audio state machine "idle", the serial "idle", the Zorro PIC "idle" | consulted and irrelevant: not the blitter |
| 02A1 | Zorro bus master "stealing time from the CPU" | consulted and irrelevant: the expansion bus |

**No on-topic node is left "not read".**

**Figures (A-iv-quater).** Outbound links were taken from the USED nodes: 002F, 0170, 012B, 0127, 012A, 0005, 011B, 023B and 023E. The only figure node among them is **node02D4, `Hard_Pics/6-9.pic`, Figure 6-9 "DMA Time Slot Allocation"**, linked from 012B. It was opened and read at R0414 (ADR-0030), and our `am_chipset.h` transcribes it, including its box "slots available for Blitter, Copper and 68000". It allocates slots to devices. It does not show how a running blit uses its slots, so it is an abstention on this question.

Figures 6-10, 6-11 and 6-12 are drawn inline in node012B's text layer (ASCII). They describe the 68000's even-cycle pattern and the bitplane slots, not the blitter's template, so they are abstentions as well.

node012C (Figure 6-13, the blitter's block diagram, linked from 012B) is a single bit slice of the datapath with no bus timing: consulted and irrelevant.

**Outside the AHRM.**
- The ROM Kernel Reference Manuals and the MC68000 PRM say nothing about Agnus's slot ownership. They are consulted for the 68000's own timing only, and that timing is not in question here.
- `docs/A500_R6 Glossary 1989.pdf` is an amigawiki schematic rebuild that R0451 found unauthorized (§4.3.1). It is not used.
- **The 1985 AHRM errata that WinUAE cites (R0507) is not in the admitted corpus and was not admitted.** It concerns rule 2, which is outside this release.

## 3. The primary statements, quoted exactly (from the `txt/` layer, newlines flattened)

- **P1. node002F**, DMACON bit 10:
  > "BLTPRI Blitter DMA priority (over CPU micro) (also called "blitter nasty") (disables /BLS pin, preventing micro from stealing any bus cycles while blitter DMA is running)"
- **P2. node0170**, Table 7-6:
  > "BLTPRI Blitter priority. Also known as "blitter-nasty." When this is a 1, the blitter has full (instead of partial) priority over the 680x0."
- **P3. node012B**:
  > "As mentioned above, the blitter normally has a higher priority than the processor for DMA cycles. There are certain cases, however, when the blitter and the 68000 can share memory cycles. If given the chance, the blitter would steal every available Chip memory cycle."
- **P4. node012B**:
  > "If DMAF_BLITHOG is a 1, the blitter will keep the bus for every available Chip memory cycle. This could potentially be every cycle (ROM and Fast memory are not typically Chip memory cycles)."
- **P5. node012B**:
  > "If DMAF_BLITHOG is a 0, the DMA manager will monitor the 68000 cycle requests. If the 68000 is unsatisfied for three consecutive memory cycles, the blitter will release the bus for one cycle."
- **P6. node0127**, Table 6-2. Idle entries are printed as "-", for example row F: "A0 B0 C0 - A1 B1 C1 D0 A2 B2 C2 D1 D2", and row 1: "D0 - D1 - D2". Its stated conditions are "No fill." and "No competing bus activity." `rule1_correction_prep.md` §1 quotes its disclaimer: "This Table is only meant to be an illustration of the typical order of blitter cycles on the bus. Bus cycles are dynamically allocated based on blitter operating mode; competing bus activity from processor, bitplanes, and other DMA channels; and other factors. Amiga, Inc. does not guarantee the accuracy of or future adherence to this chart."
- **P7. node012A**:
  > "The minimum blitter cycle is four ticks; the maximum is eight ticks. Use of the A register is always free. Use of the B register always adds two ticks to the blitter cycle. Use of either C or D is free, but use of both adds another two ticks."

  and, of its formula:

  > "They also ignore DMA contention."
- **P8. node023B** (Agnus) and **node023E** (Fat Agnus): "BLS* Blitter slowdown I". This is an **input** of Agnus.
- **P9. node0005**:
  > "The custom chips use the memory bus during these free cycles, effectively allowing the CPU to run at full speed most of the time. There are some occasions though when the custom chips steal memory cycles from the 680x0."

  and, later in the same node:

  > "the Copper and the blitter in the custom chips steal time from the 680x0 for jobs they can do better than the 680x0"

**What the corpus states, and what it does not (A-v, B-iii).**

- **What it states.**
  - Who has priority: P2, P3 and P4.
  - What BLTPRI disables: P1, the /BLS pin, which P8 shows to be an Agnus input named "Blitter slowdown".
  - The nasty-off release rule: P5.
  - The tick cost of a blit cycle, idle ticks included: P7.
  - The typical order of a template's entries: P6, as an illustration.
- **What it does not state.** No sentence says whether a template entry that transfers no word **occupies the bus**: whether, in an idle tick, the bus belongs to the blitter or is open to the next claimant.
- **How each source sits on that point.**
  - P6 and P7 count the idle ticks in the blit's duration. That is about time, not about the bus, so they are abstentions.
  - P4 says the blitter keeps "every available Chip memory cycle" with BLITHOG = 1. It does not say whether the blitter asks for a cycle it has nothing to move in. That is an abstention on the precise point, read either way.
  - **P1 is the one sentence that leans.** "preventing micro from stealing any bus cycles while blitter DMA is running", read literally, closes every cycle of a running nasty blit to the micro, idle ticks included. **This is ADR-0036 D5's reading, ratified on 2026-09-02.**

## 4. The reconciliation reading — a reading, not a fact (B-ii, B-iv)

**ADR-0036 D5 resolved this on the record.** Reopening it needs new evidence, stated explicitly (B-iv). The new evidence is the observation in §5. This record also offers a reading of P1 that makes the observation compatible with it. **It is offered as a reading, for Francesco to accept or refuse. It is not established.**

- **The /BLS mechanism.** What BLTPRI disables, by P1's own words, is "/BLS pin". By P8, BLS* is an Agnus **input** called "Blitter slowdown". The mechanism through which the 68000 asks for the bus is the one P5 describes for BLITHOG = 0: the 68000 is "unsatisfied" and the blitter "will release the bus for one cycle".
- **What "stealing" means under that mechanism.** It is the micro obtaining a cycle **the blitter would otherwise use**. P9 uses the same verb from the other side: the custom chips "steal" cycles from the 680x0, meaning cycles the 680x0 would have used, as opposed to "these free cycles" that the custom chips use without stealing.
- **Read that way.** P1 says BLTPRI stops the micro from forcing the blitter to give up a cycle it is using. It says nothing about a cycle the blitter does not use. An idle template entry moves no word. Under this reading it is a free cycle, which no one steals by using.
- **What the reading needs.** It needs "stealing" to mean taking a cycle from its user, not using any cycle at all while a blit runs. The corpus uses the word in the first sense in P9. It never defines it.

- **More uses of the verb (added after the blind Gate 2, N7).** node012B's P3 ("If given the chance, the blitter would steal every available Chip memory cycle") and node0048 ("the Copper steals memory cycles from either the blitter or the 680x0") use "steal" in the same sense as P9: taking a cycle from the one that would use it.
- **P4 (added after the blind Gate 2, B3).** node012B's "the blitter will keep the bus for every available Chip memory cycle" is read as every cycle in which the blitter has a memory cycle to execute; node011B says a disabled channel executes none. Francesco confirmed D1 (a) with P4 shown: "B3 sì" (A3.2).

**Why this is not a B1 tally.** The resolution, if Francesco accepts it, would rest on what P1 names as its mechanism (/BLS, an input, P8) read with the verb's sense in P9. It would not rest on the emulators agreeing (§6), which are hypothesis grade and are not counted as votes.

**The alternative reading stays possible.** P1's "any bus cycles while blitter DMA is running" is not limited to the blitter's used cycles. ADR-0036 took it literally, and that is a defensible reading too. Accepting the reconciliation is therefore **a ruling that the primary sources leave idle-slot ownership undefined**. On the 2026-09-10 terms, that is the only case in which a secondary observation may decide.

## 5. The observation on original hardware (secondary class)

**The class.** Francesco's ruling of 2026-09-10 (ADR-0036 A1.5, `GATE0_RESEARCH_PROTOCOL.md`) admits "the universally observed behaviour of original Commodore system software on the original machine it shipped with", on stated terms: only what original hardware visibly shows; never a timing figure the observation cannot carry; never over a primary statement; reliability evaluated in writing.

*State of the Art* is **not Commodore system software**. ADR-0036 A2 (R0495, ratified 2026-09-23) used a third-party program (the same demo's replayer) as evidence, admitted by Francesco's own confirmation on his A500 ("confermo che su Amiga 500 i buchi non ci sono e si sente tutto alla perfezione"). **This release asks him to admit the observation below on the same footing as A2, case by case** (question D2).

**The observation. Video `https://www.youtube.com/watch?v=6LQZejQ3t54`.**
- The page title, read from this host, is "Amiga 500 running the State of the Art demo". The description, channel and date could not be read from this host.
- **Francesco's words, verbatim:**
  - 2026-11-01, on finding it: "Ho visto un video https://www.youtube.com/watch?v=6LQZejQ3t54, qui senzaombra di dubbio è un A500 che fa firare State of the art e non presenta e si comporta come Aminds con la regola 1."
  - Asked what is seen, how one knows it is a real A500, and whether any accelerator or expansion is named: "1: no; si; FUNNY NICE CODE: 00:56; VERY CRAZY MUSIC: 01:26. 2. IL Video, viene ripreso con un telecaremera un vero A500 che carica la demo dal floppy. niente."

**What it carries, within the class (only what is visibly seen):**
- **(O1) No comb of hand outlines** in the opening hands scene. This is the trigger's own observation. Under C-BL1 the Reference drops 29 animation steps there; under rule 1 it drops none (R0507). It is a visible yes or no, inside the class.
- **(O2) The music ends as the dancer leaves.** This is a coincidence seen and heard, not a figure. Under C-BL1 the Reference shows a 3.15 s gap; under rule 1 the gap is 2 fields (R0547).
- **(O3) The two text screens appear at 0:56 and 1:26, an interval of 30 s**, read to the second, so ±1.5 s. The Reference gives 33.1 s and rule 1 gives 31.0 s (`findings_where_late.md` §3). **This is a timing figure.** Under the class terms it is recorded as supporting only. It is not a ground, because the class "never [carries] a timing figure". It is listed because it locates where the time is gained: the disk-free scene between the two screens, where rule 1 gains 103 fields.

**Reliability, evaluated in writing.**
- **A different machine.** "niente" means the description names no expansion. It does not prove a stock machine. An accelerator would shorten the demo, but by R0507's own record a faster CPU on its own does not remove the comb in a cycle-exact model (Amiberry at a faster CPU setting was clean; at cycle-exact 1× it showed the comb). So O1 and O2 together are not explained by "an accelerated A500" alone, though a faster machine is not excluded.
- **A different version of the demo.** The 89wq5EoXy-0 video and our ADF run the same Skid Row re-release (the same end page, R0547). The version in 6LQZejQ3t54 was not read. Francesco said nothing about its end page.
- **A camera.** The camera films a monitor. The visible yes/no observations (O1, O2) survive a camera; O3's seconds come from the video's own timeline.
- **A different defect producing the same symptom.** `findings_where_late.md` §1 excludes the drive. A faster drive moves the music and the picture together, so it cannot close the gap. No other mechanism measured so far removes both the comb and the gap together. That is weaker than "none exists".

**After the blind Gate 2 (2026-11-01): O2 demoted, and a framing corrected. Not rewritten above.**
- **O2's counter-instance (B4).** At the R0506 board sitting (2026-10-01) Francesco wrote "Ok schermata gialla e fine musica con video". R0506 and R0507 recorded it as the end page arriving with the music's end, on the Reference, where R0547 later measured a 3.15 s gap. The same observer therefore judged "together" on the gap O2 is said to rule out. The reliability evaluation above omitted this instance.
- **His decision: "B4 ristretta".** O1 (no comb) is the deciding observation; O2 and O3 are supporting only (A3.1, A3.5).
- **The A2 framing (B4).** The "class" paragraph above says A2 was admitted "by Francesco's own confirmation on his A500". A2's ratification words are "confermo che su Amiga 500 i buchi non ci sono e si sente tutto alla perfezione" (2026-09-23). The record later holds "Non ho un A500 reale" (R0507, 2026-10-01) and "non ho un A500 vero" (2026-10-31). The record does not settle on which machine A2's confirmation was made, so "on his A500" is withdrawn; the D2 question, which repeated it, is corrected in `domande_ratifica.md`.

**Other observations of the same demo, recorded with their weight.**
- **Video `89wq5EoXy-0`** ("Spaceballs - State of the Art - Amiga Demo (HD 50fps)", RetroDemoScene, 2014). Its provenance was not read; the description says "i have recaptured this classic Amiga demo in native Pal 50fps" and names no machine. Francesco's readings, verbatim: "Comunque su quel video l'audio termina a 4.07"; "la ballerina scompare su fondo bianco esattamente a 4minuti e 07 secondi"; "nel video funny nice code: 00:53; very crazy music 1:23"; and, on the hands scene, "1: no". It agrees with 6LQZejQ3t54 on O1, O2 and O3 (30 s). **Not admitted as hardware evidence**: an emulator recording would look the same.
- **Video `SMDau8msLrY`** (Amiga 500 with an ACA500+ "used mainly for RAM extension", R0507, 2026-10-01). Francesco's reading as R0507 recorded it: "the music ends a few moments before the end page". **This reading is contrary**: it sits with the Reference's gap. R0507's caveat: an ACA500+ is an accelerator, and its clock and fast RAM are not stated. Its hands scene was never read. It stays on the record as the dissent (B-iv) and is put to Francesco (question D2): can he read its hands scene and its music end again, against 6LQZejQ3t54?
- **Amiberry, cycle-exact 1×, floppy 100 %.** Francesco's words: "una precisazione su AMiberry la musica finisce contemporanemente a quando la ballerina su sfondo bianco scompare dalla scena e si vedono i titoli di coda su sfondo bianco", "2:si" (cycle-exact) and "no era 100%" (floppy). On 2026-10-01, with the same settings, it showed the comb. **Emulator captures are not admitted** (circular). Recorded as context only: Amiberry is WinUAE-derived, and WinUAE carries rule 1 (§6) yet drops the hands steps for another reason (R0507).

## 6. Secondary sources, hypothesis grade (Francesco's 2026-09-11 ruling)

These are quoted from R0507's record, lines 76–84. **The sources are not on this host and were not re-read for this record.** If Gate 2 asks for that, re-reading them at the pinned commits is a Gate 1 task.

- **WinUAE 5.0.0 `975a167c` `blitter.cpp:139`**: "Blitter Idle Cycle: cycles that are free cycles (available for CPU) and are not used by any other Agnus DMA channel. Blitter idle cycle is not 'used' by blitter, CPU can still use it normally if it needs the bus. same in both block and line modes."
- **vAmiga `7ae95310` `SlowBlitter.cpp:1105`**: an idle micro-step tests `busIsFree` and does not allocate the bus; the CPU takes it (`Agnus.cpp:489`).
- **Neither conditions the rule on BLTPRI.** Their independence is not presumed: they may share one rule.
- **WinUAE says "same in both block and line modes"**: it makes no exception for the LINE D slot. The R0507 exception ("the write cycle happens; the dot does not") has **no source in either direction**. It is a convention of the experiment (question D3).

## 7. Measured consequences (R0547, scratch clones; summarised, not re-measured)

From `rule1_correction_prep.md` §2–§3 and `findings_where_late.md`:

- **Equality.** The shipped machine stays equal to the corrected Reference: with the hunk in both trees, the Oracle frames and audio give PASS at epsilon = 0 on all three titles.
- ***State of the Art*.**
  - First difference at field 240.
  - The end page arrives at 12,564 against 12,770; the music ends at 12,562. A gap of 2 fields instead of 158.
  - The comb is gone.
  - Four `golden/` stage pictures no longer occur, so the stage fields need new anchors.
- ***Capricorn One*.**
  - First difference at field 219.
  - The picture is the same through `light_scene_end`. From `first_red_scene` onward it arrives 75 fields (1.5 s) earlier: 8,925 against 9,000, and the end at 11,825 against 11,900.
  - The music moves from field 218. Music against picture was not measured for this title.
  - The R-CAPRI-LINE dash stays.
- ***Workbench 1.3*.**
  - The screen opens at 1,190 against 1,191.
  - The settled desktop differs only in the title bar: "887200 free memory" against "887144", 56 bytes.
  - **The cause is not traced.** The likely reading is that the figure is sampled at a different moment of the boot, while a 56-byte allocation is or is not outstanding. Tracing it is offered to Gate 3 (question D5).
- **Tests.** `ctest`: 11 of 281 fail.
  - The two blitter suites assert C-BL1 itself: `test_blitter` (4 checks) and `test_blitter_nasty_unit` (8 checks: cases 1, 2, 4 and 5 of A2).
  - Pins of the machine tree: `reference_recipe_check`, `smp_barrier_check` B12, `cores_off_preprocessed_identity`, `cores_structure_check`, `r0543_default_flip_mutants`, and probably `cores_mutants`.
  - Timing under `-j4`: `smp_barrier_unit` and `cores_wake_lat` pass when re-run alone. `cores_live` timed out under `-j4` and was not re-run.
  - **Not run:** the custom `verify` scripts, the bus-trace sequences against node0127, the Denise golden traces, the board baselines.

**A note on duration.** ADR-0036's rejected alternative says idle slots left open "would also make a blit's duration depend on the CPU's instruction mix in a way no source describes". **The R0507 hunk does not do this.** The idle step still waits for an open slot (`blt_tick`'s open test runs first), and it advances the blit whether or not the CPU then uses the slot. The blit's duration is unchanged by the CPU's use of an idle slot. The rejection's second ground does not apply to this form; Gate 1 must state that in the amendment.

## 8. Dependency analysis and the model decision (rules 3, 10, 13)

- **What changes.** One existing scalar's assignment (`blt_claimed`) in `blt_tick`, in `src/machine/am_chipset.c` and, by patch, in `reference/src/machine/am_chipset.c`.
- **No new state and no new interface.** The bus already reads `blt_claimed` through D6's predicate. This is a **re-decision of an existing convention (C-BL1)** in an existing mechanism.
- **Rule 13's trigger is not met.** This is not genuinely new architecture or new CPU state, so by rule 11 every Gate would run on Sonnet.
- **But it reopens a ratified primary-source reading (B-iv), and it corrects the Reference.** The precedents are R0530 and R0531: Reference corrections with an ADR amendment, each with a **blind Gate 2 on Opus** although rule 13 was not met (R0531, line 99). **Recommendation, decided once here:** Gates 1, 3, 4 and 5 run on Sonnet, and Gate 2 runs as a blind review on Opus (`gate-architecture-review`), recorded as a deviation under rule 14 with this reason: a ratified reading of a primary sentence is reopened. The session's actual model at each step is stated in that step's artifact.
- **It is a singleton**: not batched (rule 3).
- **Its relation to the other open work:**
  - **R0548** (level 2 of B1-HANG) is reserved and not opened. It changes `src/hal/rpi4/` only, so the two releases share no file. They are serialised for integration (each has its own board sitting).
  - **The Components on Cores closure audit** is a proposal still to be written. R0549 moves `golden/`, the Reference's tag and every board baseline the milestone measured against. If the audit runs first, it records a Reference that is about to change; if R0549 runs first, the audit records the corrected one, with the milestone's acceptance readings (R0546 sitting (b2)) taken on `frozen-reference-r0531`, which must be stated.
  - **Recommendation:** R0549 next (his priority, "io vorrei dare priorità al riatdo su state of art ed alla lineetta su capricorn"), then R0548, then the closure audit. This is question D4.

## 9. Gate 0 result

The trigger of R-BL-IDLE has fired, in the form the row names: an observation on original hardware of the opening hands scene (O1). The primary sources, swept completely, do not state whether an idle template entry occupies the bus. P1 leans against rule 1 under BLTPRI = 1. A reconciliation reading exists (§4), and accepting it is Francesco's ruling. **Gate 1 may draft ADR-0036 Amendment A3**; the draft is `adr_0036_a3.md`, PROPOSED. The correction would follow the procedure in `correction_plan.md`. Nothing is implemented before he ratifies.
