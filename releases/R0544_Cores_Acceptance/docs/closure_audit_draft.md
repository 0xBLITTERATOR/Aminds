# Components on Cores - closure audit: OUTLINE and DRAFT (R0544 Gate 5, 2026-10-15)

> **[Annotated 2026-11-07: SUPERSEDED.]** This draft was not brought up to date at R0546's Gate 5, as ADR-0083 D5 asked. The closure audit actually put to Francesco and applied, on 2026-11-07, is `COMPONENTS_ON_CORES_MILESTONE_STATE.md`, section "Closure audit". This file is kept as history.

**Status: a DRAFT and a PROPOSAL, not for Francesco yet.** Written at R0544's Gate 5 (ADR-0083 D5, SPEC 6); to be brought up to date at **R0546's Gate 5**, and only that version is put to him. The closure is his ("Chiudo ..."); nothing here closes anything. **R0544 does not end the milestone.** Every line marked **[R0546 may change]** depends on what R0546 (presentation on a free core; its Gate 0 is written) places or flips. Model: Sonnet 5.5. Grades: **[read]**, **[measured]**, **[computed]**.

## 1. What the milestone was asked

- **Objective** [read, `Aminds_Strategic_Roadmap_v2.1.md:310`, quoted in the state file]: *"The independent components placed on cores, the barrier across them. Allocation is an implementation decision per release (Manifest §13.5), decided from the Reference's profiles and the barrier cost."*
- **Acceptance** [read, same line]: *"the Oracle passes on host and board; the speedup is measured in board units against the Frozen Reference baseline - never as a host share converted."*
- **The tripwire** (R-GNG-TRIPWIRE, ADR-0077 D4): absolute cycles, does not replace the acceptance.

## 2. The evidence, sentence by sentence

| claim | evidence | limit, said once |
|---|---|---|
| The Oracle passes on **host**, with cores, at epsilon = 0 | R0541 and R0543 Gate 4: whole runs of 12,000 and 6,000 fields, three titles [read, ADR-0083 D2.3] | host, whole runs |
| The Oracle passes on the **board** | R0542 sitting (b): *State of the Art*, 3,141-3,168 fields, H H W W PASS [read]. **R0544's D2 (Capricorn One, Workbench 1.3): NOT YET MADE - by A4 (b) the two boots are made on R0546's final image.** | the sentence claiming it will say **"board: first minute"** (ADR-0083 D2.3, R-ORACLE-MINUTE) **[R0546 may change: the boots are on its image]** |
| The speedup in board units against the Reference | `tests/host/speedup_reading.py` on the committed captures is a **PREVIEW on the pre-R0546 image, not the acceptance reading** (`tests/target/preview_reading_image_c.out`): *Capricorn One* heavy phase (t=185-200) **floor (at least) 1.044** = 100 / 95.75, median of the four per-window floors 1.053; *State of the Art* floors 0.990 (t=90), 1.010 (t=100), 1.000 (t=105), the 0.990 read as "no speedup shown; neither speedup nor slowdown established"; *Workbench 1.3* no figure (R paced in 35 of 35). Control: **UNAMBIGUOUS** | UNAMBIGUOUS certifies only "no day-to-day drift detected"; it does not cover R's repeatability or R0460's 6.3 % lottery, which exceeds the 4.4 % margin (ADR-0083 D1.4, D1.5). C is shown at or above the Reference to within the lottery, not by a measured margin **[R0546 may change: the acceptance reading is repeated on its final image, D1.9; the control needs a fresh S boot the same day]** |
| Context in cycles | the Reference's `T_R` 101,526 (t=185-195) beside K's `T_P` 80,525-80,625 (R0542 sitting (c)): about 1.26, two images, two days; never the speedup (D1.6) | different instruments |
| **A different measure, not to be put beside 1.044 without a label** [rev 1.1: N1] | R0543's tier-1 reading of the cores against the **pre-cores** image: *Capricorn One* heavy phase `ratio` 76 (S) to at least 100 (C, paced), **at least 1.31**; against the single-core line, not against the Reference. The Roadmap's 1.4-1.5 Amdahl estimate is a third thing | three different measures |
| The tripwire | R0542 sitting (c): **MET, CLOSED**; `T_P` 77,609-80,625 against the bar 96,450 [read]; R-Q3-RETURN did not fire | |
| The shipped machine | R0543: `AMINDS_SMP_CORES` ON by default, tier 1 on the three titles, Francesco: "tearing uguale a prima, nessun peggioramento." [read] | |

## 3. The placements made, and not made

- **Made:** Denise's replay on core 1 (R0541 host, R0542 board, R0543 default flip).
- **Not made, with the reason** (G0 3, ADR-0083): presentation (3.9-4.3 k of core 0's line), Paula's output (0.4-0.5 k), the HAL halves (0.5-0.65 k, 4.4 k on *Workbench 1.3*): a further placement is worth at most about 5 % of core 0's line and moves no title's `ratio` (the governor holds 100). **[R0546 may change: presentation on a free core is the release R0546 proposes, for the picture's tearing, not for speed.]**

## 4. The register, row by row (the proposal; owners and triggers stand unless stated)

Rows ADR-0083 opens or changes:

| row | state after R0544 | proposed disposition at closure |
|---|---|---|
| **R-READ-DRIFT** (new) | the cross-day control: certifies no day-to-day drift only | closes with the acceptance reading **[R0546 may change: re-run on its image]**; trigger A1 or A2 |
| **R-ORACLE-MINUTE** (new) | the board hash covers the first minute of two titles, on H; "board: first minute" | stays as a stated limit; owner the closing reading; trigger: any change of what the machine computes **[R0546's Gate 0 declares whether it qualifies]** |
| **R-ACC-REPEAT** (new) | the closing reading repeats on the final image (D1.9), as the single acceptance sitting of A-Q2 (b) | closes when R0546's Gate 4/5 supplies the sitting **[R0546]** |
| **R-PRES-FULL / E-PRES-FULL** | kept; expiry weakened to "when presentation moves off core 0" (annotation, A3 (a)); formal amendment of ADR-0072 Q4 at R0546's Gate 0 | **disposition recorded explicitly, trigger "any placement of the log's consumer", even if R0546 places only the flip** [rev 1.1: C4] **[R0546 may change: it is expected to fire it if the consumer moves]** |
| R0510-B | reopened as **R0546** (his words, 2026-10-15) | closes with R0546 or is re-parked by him **[R0546]** |
| G-GIC | trigger-only (ADR-0079 D8.1's trigger); reopened by R0546's Gate 0 only if a placement needs an interrupt | re-home trigger-only to the next milestone that unmasks an interrupt **[R0546 may change]** |
| R-SMP-PREFETCH | not scheduled (`T_P` 80.6 k against the trigger of about 90 k) | **offered once more at the closure** (D4.3) |
| R-DN6 | the shipped image holds `ratio` 100 on the set (R0543 tier 1) | annotation proposed if the reading holds; closing is his |
| R-FQ-BOARD, R-C-OUTPUT | trigger-only / stands (ADR-0082) | carried to the next milestone; the board Oracle runs on H, not C |
| R-PRES-CORES, R-PRES-INSTR-CORES, R-IC-PORTCORE, R-IC-DISKCORE, R-IC-DISKSTOP, R-IC-SERIAL, R-PA6, C-PRES-MIX, R-IP1 | stay (presentation and the HAL halves not placed) | re-homed by the audit: owner the release that places presentation / the HAL halves **[R0546 may change several]** |
| R-FLIP-L1D | observation | recorded by whoever next reads `pmu:` `l1d`; not by R0544 |
| the other rows (the Reference's residual register in `PLATFORM_INPUT_MILESTONE_STATE.md`; disk, input and Paula rows; the SMP Substrate rows) | owners and triggers stand | listed with their owners in the final audit; none opened or closed by R0544 |

## 5. What R0546 does to the above

1. **D1.9 / R-ACC-REPEAT:** if R0546 changes the shipped image (the expected case), the reading is repeated on it with `--c-name` (the script's parameter), which needs Francesco's boots of the new image on the three titles and **a fresh S boot the same day** (the control cannot be re-run from committed captures). Under A4 (b) this is the one acceptance sitting, together with the two H boots of D2 (about 10 minutes more).
2. **R-ORACLE-MINUTE:** R0546's Gate 0 declares whether anything the board hash covers changes; if it cannot, the H boots are on its commit anyway (the recipe `tests/target/build_hash_images.sh <commit>`).
3. **E-PRES-FULL:** fired, or not, by what R0546 places.

## 6. What he decides (the words and the answers)

- Whether to close: the words *"Chiudo Components on Cores. ..."* and, row by row, the answers to Section 4's proposals; the R-SMP-PREFETCH offer; R-DN6's annotation.
- Nothing is decided by this draft. **Not put to him until R0546 has frozen.**
