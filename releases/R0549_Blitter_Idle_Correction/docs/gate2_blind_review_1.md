# R0549: Gate 2 Architecture Review, attempt 1 (blind), of ADR-0036 Amendment A3 (revision 2), `specs/blitter_idle.md` and the implementation as it stands

**Recommended verdict: PASS WITH CONDITIONS (C1-C11).** Four conditions are BLOCKING (C1-C4): Gate 2 counts as passed only once they are discharged, and that must happen before the board sitting and the freeze. Two of them (C3, C4) go back to Francesco for confirmation of D1 and D2. Under the decisions as taken, none of the four needs a change to the code. The approval is Francesco's to give; this is a recommendation.

**Model and effort.** This review ran on Opus 5.5 (`claude-opus-5-5`), the `gate-architecture-review` subagent, on D6's instruction. That is a recorded rule-14 deviation from the Sonnet default, for the reason `gate0_research.md` §8 gives: a ratified reading of a primary sentence is reopened, and the Frozen Reference is corrected. The effort was **high, not Max**: `~/.claude/settings.json` sets `modelSettings.claude-opus-5-5.effortLevel: "high"`, and the project's `.claude/settings.json` holds only `permissions`. The Machine Timing override does not apply. No fallback was observed.

**Tree and posture.** The worktree is `/home/francesco/projects/r0549-wt`, branch `r0549-gate0`. The code was reviewed as `git diff b2557664` (HEAD moved to `9fdd4f2a` during the review: documents and the T-CUT harness only). I edited nothing in the worktree except this file. My builds and probes ran in `/home/francesco/aminds-build/r0549-g2review/`, from copies of the trees. The cross-check sources were fetched into the session scratchpad.

## 1. What is genuinely new

Not a mechanism, and no state or interface: the bus still reads `blt_claimed` through `am_chipset_blitter_claims`, and the field set and the barrier hash are unchanged. What is new is this:

1. **For the first time, a blitter step executes in a slot it does not claim.** Until now, "obtained" (D5) and "claimed" (D6) were the same event. A3 separates them: the slot is used by the blitter's sequencer for time, and left to the 68000 for the bus. Every interaction in which the two used to coincide must be re-read. One such interaction was not re-read (finding B2).
2. **`blt_step_kind` changes role.** ADR-0036's D1 table (`docs/adr/0036-blitter.md:134`) and the header made it "an OBSERVABILITY scalar and nothing else (§16.2): no branch in the engine reads it". It now drives the claim.
3. **The first Reference correction that rests on a secondary-class observation**, with the primary sources ruled undefined (D1 (a)). R0530 rested on primary nodes 029F/02B1; R0531 on arithmetic and node01AA.
4. **The first correction patch to a file that an earlier correction already patched** (`am_chipset.c`, R0530). This shows up as the hunk-offset question in N8.

## 2. The Priority Order (§7.3, Manifest v2.1; scanline determinism above it)

- **Scanline determinism (§4.4), and v1.3's cycle-level rules for the Reference (§28.5, §31.4):** held. The rule runs once per colour clock, at a fixed point in `blt_tick`, reads only bus-process state of the same clock, and adds no state. Both machines change identically. Gate 4 reports the Oracle at ε = 0 on the three titles, and two `refexport` passes gave identical F lines. A3 does not *state* these checks; that is C5.
- **Historical Fidelity:** the ruling (D1 (a)) and the admitted observation (D2) favour A3. Two pieces of the evidence presented were incomplete (C3, C4), and one fidelity consequence was not examined (B2).
- **Architectural Correctness:** the change is the smallest one that expresses the rule. The role change of `blt_step_kind` is an architectural cost that is disclosed in a comment but not in the ADR (N3).
- **Performance:** neutral. One comparison replaces a store on the blit path; nothing changes on the uncontended path.
- **Maintainability, Reproducibility:** the Reference's base-plus-patch procedure is followed and verified (§5). The hunk-offset reading should be written down (N8).

## 3. Boundaries

| boundary | touched? | how |
|---|---|---|
| Layer Responsibility §14.2 | no | Arbitration stays the bus's job; the chipset still records its request scalar and the bus reads it. |
| No Leakage §14.3 | no | The bus reads one predicate. No blitter internals cross. |
| HAL §14.4 | no | No HAL file changes. The board image rebuilds because `am_chipset.c` is in it. |
| State Ownership §15.6 | no | `blt_claimed` still has one writer, `blt_tick`: the head clear and one assignment, which the structure check counts. `blt_step_kind` is written only by `blt_tick` (clear) and `blt_step`. |
| Component Isolation §16.2 | yes, disclosed only in code | An observability scalar becomes a decision input (N3). |
| No Hidden Coupling §16.3 | yes, visible | The claim now depends on `blt_step`'s transfer record and on the template position read *before* the call. Both are commented at the statement and pinned by T-ORDER and M3. A3 should name the coupling (N3). |
| Barrier contract §17.3 | no | The blitter and the 68000 are bus-process members. No barrier input, no publication change. |
| ADR-0064 D1 ("the arbitration is the Reference's … C-BL1's idle claims") and ADR-0063:56 | text only | Both name C-BL1 as part of the new machine's bus process. Their principle holds, because the Reference changes identically, but their text names the old rule (N4). |

## 4. A new ADR, or an amendment?

**No new ADR. An amendment to ADR-0036 is the right instrument**, for the same reasons as A1 and A2:
- C-BL1 is a convention in ADR-0036's own register (D10), resting on ADR-0036's own D5.
- What changes is a decision of that ADR about one existing scalar.
- No new mechanism, component or interface appears.

The Reference correction follows ADR-0023 A1's procedure and does not need an ADR of its own (R0531 precedent). The amendment text does need two things it lacks: an exact Amends list (N4), and the §2.3.1 reading stated (C5).

## 5. What I checked, and how

| check | result |
|---|---|
| The eight cited AHRM nodes, re-read in `txt/` | Every quotation in `gate0_research.md` §3 is exact. The A3 citations carry their *literal* claims: node023B/023E "BLS* Blitter slowdown I"; node0005 "the custom chips steal memory cycles from the 680x0 … cycles normally used for processor access". |
| My own sweep (BLTPRI, BLITHOG, nasty, steal, idle, BLS, slowdown) | Same node sets as Gate 0. Two dispositions are incomplete (N7). |
| WinUAE `975a167c` `blitter.cpp`, fetched at the pin | The quoted "Blitter Idle Cycle … same in both block and line modes" is at :139-146, as cited. The fill comment says the extra idle "still requires free bus cycle", consistent with A3's "an idle entry still needs an open slot". |
| vAmiga `7ae95310` (the files are under `Core/Components/Agnus/`) | `SlowBlitter.cpp:1104-1105`: "Check if the Blitter needs a free bus to continue … `if (busidle && !agnus.busIsFree…) return;`". `Agnus.cpp:489` is `executeUntilBusIsFree`. As cited; hypothesis grade. |
| The patch, strictly | A clean extract of `8aa205e5`, then `git apply --check` and `git apply` of R0530, R0531 and R0549, gives `reference/src` and `reference/include` byte for byte. GNU `patch -p1 --fuzz=0` applied sequentially leaves no `.orig` and gives the same tree. The patch alone on the base applies with `git apply` at offset −25 on all four hunks. The patch's ± lines equal both trees' diffs exactly. |
| `mutate_idle_claim.sh` (scratch TMPDIR) | M0 passes. M1–M5 are each killed in both trees, by the cases the spec names. |
| `blt_finish` and the claim | `blt_finish` does not reset `blt_step_kind`, so the claim on the last step reads the last transfer. The `NONE` sentinel is unreachable as `kind`. |
| Re-derived assertions (`test_blitter` group 6, R0496 cases 1, 2, 4, 5) | Hand-checked against the template (`$40` A0, `$41` D with nothing pending, `$42` A1, `$43` D0, `$44` A2, `$45` D1, `$46` flush). Every moved number follows, and each assertion still asserts what it asserted, over the moving span. Case 4's second request window (`$47`–`$4A`) is all moving words. |
| Probes, both trees (22×50 blits, a CPU read loop until BBUSY falls) | The tables under B2 and N1. |

## 6. Findings

### B1 — BLOCKING (text; no decision changes). A3's rule contradicts the implementation for a D entry with nothing pending.

- **What A3 says.** `adr_0036_a3.md:22`: "**Every other entry is unchanged.** A, B, C and D entries … claim exactly as before." Before A3, the word-0 D of a sourced blit *claimed*: ADR-0036 `:134`, rendering R-2, says such slots "hold the slot (C-BL1) but record IDLE".
- **What the code does.** `blt_step` turns that entry into `IDLE` (`src/machine/am_chipset.c:7238-7243`), and the new claim releases it.
- **What the tests pin.** T-IDLE1 and T-IDLE0 assert exactly that release. Mutant M5, a claim made from the template entry, which is A3's literal rule, is *killed* by them.
- **Why the code's form governs.** The measured form (R0547, R0507's hunk) is the code's. It is also what Table 6-2 prints: row F's fourth entry "A0 B0 C0 **-**" (node0127). Under §11.1 the code may not override the approved text, so the text is what must move.
- **Fix.** Restate D5-A3.1 and the C-BL1 row as: "a step that moves no word claims nothing: a template IDLE entry, or an AREA D entry that finds nothing pending (word 0 of a sourced blit, Table 6-2's '-')". Retitle accordingly. D1's own wording ("un ciclo vuoto del blitter") already covers this case, so no decision changes.

### B2 — BLOCKING (text plus one choice to record). At BLTPRI = 0, A2's release lands on no-move entries and delays the blit. D5-A3.3 and spec R5 are false there.

- **The order in the code.** `blt_tick` takes A2's release decision *before* the step (`:7446-7454`, A2 clause (ii)). When the count reaches 3, the next open slot is released and no step executes, whatever that step would have been.
- **The common case.** With the blitter's own moving entries as the refusers, the count often reaches 3 exactly at an IDLE entry. For example, B+C+D is `[B][C][D][-]`: refused at B, C and D, the count is 3 at the idle slot.
- **The probe.** Built from copies of both trees; the release counter was instrumented in a third scratch copy.

| blit, BLTPRI = 0 | alone | with a CPU loop | releases (on a no-move entry) |
|---|---|---|---|
| B+C+D (USE 7), new tree | 4,458 CCK | **4,738 CCK** | 273 (**257**) |
| C+D (USE 3), new tree | 3,344 | 3,362 | 15 (15) |
| A→D (USE 9), new tree | 2,231 | 2,795 | 557 (0) |
| B+C+D, old tree (C-BL1) | 4,458 | 5,589 | — |

- **What this contradicts.**
  - D5-A3.3, "A blit's duration is unchanged by whether the 68000 uses an idle slot. The idle entry still waits for an open slot and executes there" (`adr_0036_a3.md:33`), is false for these releases. The 68000 receives the idle slot *through a release*, the idle entry does **not** execute there, and the blit loses the colour clock.
  - Spec R5, "A blit's duration does not depend on the 68000" (`specs/blitter_idle.md:28`), is false at BLTPRI = 0 in general, as it already was under A2.
  - T-DUR does not catch this: its single access never brings the count to 3.
- **A3's own reading points the other way.** A3.2 reads /BLS as the forced release of a cycle **the blitter would use**. Releasing an idle entry, which the 68000 would have had anyway, costs the blit a clock for nothing.
- **What the rendering is.** It is unstated (§7.2). The code follows A2's ratified clause order literally, but that clause was written when idle entries claimed.
- **What must happen.** Disclose the interaction as a convention, with owner, trigger and the alternative. Restate D5-A3.3 and R5 as exact at BLTPRI = 1, and at BLTPRI = 0 dependent on the 68000 through A2's release (sourced, P5). Pin the chosen form with a test and a mutant (for example the USE 7 case above).
- **The choice for Francesco.**
  - **(i) Keep the measured form.** Recommended: it is what produced D5's measured effects and the new `golden/`, and it is A2's clause order unchanged.
  - **(ii) Let the idle step execute when a release would fall on a no-move entry.** This counts as the 68000 satisfied and resets the count. It would move the goldens wherever nasty-off blits with idle entries meet a contending 68000. That probably includes *Workbench 1.3*, but this is not measured.
- **D-impact.** None under (i). Under (ii), D5's measured effects reopen.
- **A2's evidence base is untouched.** The replayer's blit (R0495, A→D, USE 9) has no template idle entry: 0 of 557 releases above fall on one.

### B3 — BLOCKING (D1 must be confirmed). One of C-BL1's two ratified grounds, node012B's P4, is not answered by A3.

- **The two grounds.** ADR-0036 D5 (`:475-489`) reversed the record's C-BL1 on **two** primary statements: node002F (P1), and node012B: "If DMAF_BLITHOG is a 1, the blitter will keep the bus for every available Chip memory cycle. This could potentially be every cycle" (P4). A3.1 lists both.
- **What A3 answers.** A3.2 re-reads only P1's "stealing". A3.4 ("it holds node002F's literal reading") and A3.5 ("P1 leans against A3") name only P1.
- **What Francesco was shown.** The D1 question showed only node002F (`domande_ratifica.md`, D1).
- **Where P4 was handled.** Gate 0 §3 classes P4 as an abstention by an argument ("It does not say whether the blitter asks for a cycle it has nothing to move in"). That argument is defensible, but it never reaches the amendment or the question.
- **Why this matters.** The evidence class that D2 relies on is admitted "never overriding a primary-source statement" (ADR-0036 A1.5). So D1's ruling ("the sources leave idle-slot ownership undefined") must visibly cover **every** primary sentence that leans, and P4 leans at least as literally as P1. P4's "available" is node012B's own word for slots not taken by higher-priority DMA, and an idle entry's slot is such a slot.
- **A point in A3's favour that the record misses.** Under A3, the USE codes without template idles (ABCD, A+D, A+C, A+B+D, A+B+C) still keep every available cycle except word 0's D. P4's "potentially every cycle" is therefore still reachable.
- **Required.** A3.2 and A3.5 answer P4 explicitly, carrying Gate 0's argument and the "potentially" reading. Francesco confirms D1 (a) with P4 shown.
- **My assessment.** P4 does not defeat the reading. It is his to confirm, because he was asked on one sentence of two.

### B4 — BLOCKING (D2 must be confirmed). O2's reliability evaluation omits a recorded counter-instance by the same observer.

- **The counter-instance.**
  - At the R0506 board sitting (2026-10-01), Francesco's words were "Ok schermata gialla e fine musica con video". R0506 and R0507 recorded this as the end page arriving with the music's end at frame 12,770 (`releases/R0506_CPU_Slot_Parity/R0506_CPU_Slot_Parity.md:201`; `R0507_Blitter_Idle_Cycles.md:109`, `:174`).
  - That machine is the Reference: `8aa205e5`, and R0530/R0531 did not move *State of the Art*'s goldens.
  - R0547 measured the gap on it at **158 fields, 3.15 s** (`findings.md:78`).
  - So the same observer judged "music ends with the picture" on the machine whose 3.15 s gap O2 is now said to discriminate against.
- **Why it matters.**
  - Telling 3 s from 0 at the end of a 4-minute demo, by eye and ear, is close to the class's own exclusion ("never a timing figure the observation cannot carry").
  - `gate0_research.md` §5 evaluates O2's reliability in writing without this instance.
  - The SMDau8msLrY dissent points the same way.
- **A related framing error.** D2's question cites A2's precedent as "confermando di persona sul tuo A500". The record holds his later words "Non ho un A500 reale" (R0507, 2026-10-01).
- **Required.** Put both to Francesco. He either confirms O2 as admitted, or demotes it to supporting, like O3.
- **If demoted.** A3.1 ("disagrees on both", "That is what the hardware shows") and A3.5 change. A3 then stands on O1, the trigger's own observation, plus the D1 ruling. My assessment is that D1 and the correction survive a demotion. But this changes D2's scope, so under the release's own rule it returns to him before the freeze.

### Non-blocking findings (N1–N11)

- **N1. Where rule 1 acts in *State of the Art* is misdescribed.**
  - A3.1 (`:15`) makes "the demo's fills, the critical case". Under rule 1 alone (C-BL19 unchanged), an A→D fill (USE 9) frees only word 0's D. Probe at BLTPRI = 1: 3 CPU reads in 2,232 CCK.
  - The D-only clears free one slot in two (1,101 reads in 2,230 CCK, duration unchanged), and the line blits free two slots in four.
  - R0507's "an A→D fill use[s] one bus cycle in two (rows 1 and 9)" holds for row 1 but not for row 9 without rule 2.
  - Fix: restate. The citation (R0507: these blits run under BLTPRI) stands, and the premise that a BLTPRI = 0-only rule changes nothing stands.
- **N2. Scope, and asymmetric annotation.**
  - `include/aminds/am_chipset.h` gained comment annotations. The Release Document ("Out of scope: … `include/`"), spec R6 and the correction plan all exclude `include/`.
  - Keep the annotation: without it, "no branch in the engine reads it" would be a false comment (§7.2). Amend the three scope texts instead.
  - The **Reference's** header still states the old rule ("which a blit does NOT give away", "no branch in the engine reads it", `reference/include/aminds/am_chipset.h:1254-1266`), while the three `.c` annotations were made in both trees. R0530's A1.D3 rewrote Reference comments "that state the rule as the model's behaviour".
  - Either annotate it (a second file in the patch: re-cut and re-pin) or disclose the drift in A3.6. Disclosure is the cheaper honest option.
- **N3. Name the role change of `blt_step_kind` in A3** (§16.2, §16.3). State the alternative: `blt_step` returning "moved", which keeps the scalar observational. State why it was not taken: the measured form, and the same TU. Also annotate ADR-0036 `:134`.
- **N4. A3 has no exact Amends list** (A1's form; R0531's C7). At least these must be annotated in place:
  - ADR-0036 `:134` (R-2 "hold the slot (C-BL1)"; "an observability scalar");
  - D5 `:475-489`;
  - D6 `:610-613` ("set to 1 in exactly one place — when the blitter takes the slot (D5's 'obtained')": obtained is no longer claimed);
  - D7's "With BLTPRI = 1 it never yields" (`:697`, to read "a slot it uses");
  - D10 C-BL1 (`:783`);
  - D11.5 (a) (`:910`, "every even slot of the blit's span in `steal_wait`");
  - Alternatives `:932-934`;
  - Consequences "Liveness" (`:1009-1021`, "denies the CPU every CPU-eligible slot for its whole span");
  - ADR-0064 `:34` and ADR-0063 `:56`;
  - the live C-BL1 register rows (`CUSTOM_CHIPSET_MILESTONE_STATE.md:632`, `HISTORICAL_BOOT_MILESTONE_STATE.md:233`), with register text given in A3, as A2's E-C4 did.
- **N5. The C-BL24 row is narrower than the rule.**
  - The row says "even when SING suppresses the dot" (`:48`).
  - The code claims position 3 unconditionally (spec R3): also when USED = 0 makes the entry IDLE, and when USEC = 0 means nothing is drawn (C-BL23).
  - Write the broad form, as D5-A3.2's first bullet already does. Name owners for C-BL1 (rewritten) and C-BL24, as A2 did for C-BL22.
- **N6. Say what fired, and what did not.**
  - A3.1 should state plainly that C-BL1's **own** ratified trigger (a hardware bus trace) has **not** fired. The reopening rests on R-BL-IDLE's trigger, set at R0507's Gate 0, and on D1/D2.
  - Carry Gate 0 §5's limits into A3.1: Amiberry cycle-exact carries rule 1 in its code and still shows the comb; and "no other measured mechanism" is weaker than "none exists".
- **N7. Two Gate 0 dispositions are incomplete (Family A/B).**
  - node011B `:48`, "When disabled, no memory cycles will be executed for that channel", is not quoted. The node was summarised by another sentence. It is adjacent text in A3's favour.
  - The §4 verb-sense argument cites only node0005 for "steal". node012B's P3 ("the blitter would steal every available Chip memory cycle") and node0048 ("the Copper steals memory cycles from either the blitter or the 680x0") also use the verb. Both read as "take from a would-be user", so they support §4. They should be listed rather than dispositioned "irrelevant" (node0048).
- **N8. The hunk offsets and the procedure.**
  - The patch carries the base's context lines with the line numbers of the sequential application. README step 1 says "a unified diff against the named commit", and A3.6 (`:81`) says "against `8aa205e5`".
  - Verified: strict in both senses (§5). The README row discloses the cut.
  - Record the reading where the procedure lives: step 1 means "the base's context; hunk line numbers as for the sequential application". The README text is ADR-0023 A1's, so Francesco's. Otherwise record it in A3.6. The next correction to `am_chipset.c` will meet the same question.
- **N9. Gate 3 ran before Gate 2.** That is a deviation from Manifest §31.5 ("completed architecture review") and §4.1. `gate4_host.md` records it. The Release Document's Gate table should record it too, with its reason and Francesco's acknowledgement. It is not blocking: nothing is merged, and this review covers the implementation.
- **N10. Tests.**
  - Add a continuous-CPU case: a D-only blit at BLTPRI = 1, with the 68000 served in every idle slot and the duration unchanged. It is cheap, and it exercises template IDLE entries end to end; the present cases reach them only through the claim scalar.
  - Add B2's pin.
  - T-DUR at BLTPRI = 0 should say it does not reach A2's count.
- **N11. Small text.**
  - A3's status line lists D1, D2, D3 and D5, and omits D4.
  - The `blt_claimed` field comment ("set in exactly one place, where the blitter takes the slot", `am_chipset.h:2477-2481`) should read "where the claim is decided".
  - Spec R2's third kind should cite C-BL23 for LINE mode.

### C5 (non-blocking text, confirmed in the same return as C3/C4): the §2.3.1 reading and v1.3's cycle-level checks

**What A1.D5 did, and A3 does not.** ADR-0023 A1.D5 stated how Manifest §2.3.1's condition ("only to correct a behaviour shown wrong against the Authorized Technical Ground Truth") is met, and Francesco confirmed it (point 4). R0531's Gate 2 asked the same of A2 (its C4). A3 states neither.

**Why it matters here.** The condition is met here only through §4.3.1's "validated observations": the admitted video, under D1 (a)'s ruling that the primary text is undefined. That is a weaker basis than R0530's, and a new reading of his Manifest.

**What A3 must state:**
- the §2.3.1 reading;
- the cycle-level checks: evaluated once per CCK at a fixed point, no state added, the two-run determinism already in the Gate 3 notes;
- the citation of Roadmap v2.1:278 alongside §2.3.1.

**Confirmation.** Francesco confirms the reading together with C3 and C4.

## 7. Conditions, in one place

| # | condition | blocking | goes to Francesco |
|---|---|---|---|
| C1 | B1: D5-A3.1, the C-BL1 row and the title state the claim as "a word moves", with word 0's D named | **yes** | no |
| C2 | B2: disclose the release-on-idle interaction; restate D5-A3.3 and R5; pin the chosen form with a test and a mutant | **yes** | **yes**: choose (i) or (ii) |
| C3 | B3: A3 answers P4; D1 (a) confirmed with P4 shown | **yes** | **yes** |
| C4 | B4: O2's counter-instance and the A2-precedent framing shown; D2 confirmed or narrowed | **yes** | **yes** |
| C5 | the §2.3.1 reading and the cycle-level checks stated in A3 | no | confirm with C3/C4 |
| C6 | N4: an exact Amends list, cross-ADR annotations, register text | no | no |
| C7 | N1, N5, N6, N11: text corrections | no | no |
| C8 | N2: scope texts amended; the Reference header annotated or the drift disclosed | no | no |
| C9 | N3, N7: the role change named; Gate 0 dispositions completed | no | no |
| C10 | N8, N9: the offset reading recorded; the Gate-order deviation recorded | no | acknowledge N9 |
| C11 | N10: the continuous-CPU test | no | no |

All of C2, C3 and C4 that need Francesco can be asked in one message.

## 8. Effect on Francesco's decisions D1–D5

| decision | effect of this review |
|---|---|
| **D1 (a)** | **Confirmation needed** (B3). D1 was asked on node002F alone, and node012B's P4 is the other ratified ground. I do not expect it to change the ruling. |
| **D2** | **Confirmation or narrowing needed** (B4): O2 has an unrecorded counter-instance by the same observer. O1 is unaffected. |
| **D3 (a)** | No change. The C-BL24 text needs widening to match the code (N5). |
| **D4** | No change. |
| **D5** | No change under B2 (i). B2 (ii) would reopen D5's measured effects. The 56-byte Workbench trace (Gate 3 §5) is consistent with the rule. |

## 9. Verdict

**PASS WITH CONDITIONS (C1–C11), recommended for Francesco's approval.**
- **The code stands.** The implementation does what the specification and the measured R0547 form say, in both trees. The Reference correction follows the ratified procedure, and its strictness was verified independently. The new tests and the mutants kill the alternatives they name. The re-derived assertions still assert what they asserted.
- **The text does not yet stand.** The amendment's text contradicts the code on one entry (B1). It makes a duration claim that is false at BLTPRI = 0 (B2). It answers one of the two ratified grounds it reverses (B3). It admits one observation without its recorded counter-instance (B4).
- **What happens next.** Gate 2 is passed when C1–C4 are discharged: the text corrected, and Francesco's word on B2's choice and on D1/D2. The board sitting should wait for that.
- **If he changes something.** If he narrows D2 or changes D1, this becomes a FAIL path for A3 as drafted, and Gate 1 re-drafts it. If he chooses B2 (ii), Gate 3 and Gate 4 re-run for the goldens.
