# R0584 — The games campaign: three small model corrections (the motor latch, the CIA mirrors, port 1 in the Reference)

**Status (2026-12-10): Gate 1 DONE; Gate 2 DONE (blind, PASS WITH CHANGES, `docs/gate2/review.txt`; the changes applied to the texts and specs, `docs/gate2/applied.txt`); PROPOSED — awaiting the fresh-agent check of the ratification questions (D-2), then Francesco's ratification of the amendment texts and the specifications (`docs/gate1/ratification_questions.txt`, seven questions, Italian).** Host only: no `src/` or `reference/` file has changed on any branch; no board run. Nothing in this document or in `docs/gate1/` is ratified. *(Gate 0 said "Gate 0 DONE, PROPOSED — awaiting Francesco's answers"; true only until his answers of 2026-12-10, `docs/gate0/risposte.txt`. Fixed, not worked around.)*

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), row R-DM-GAMES, where R0556, R0557, R0563, R0565 and R0580 (Reference corrections) also sit. His form decision, as received: **"a: come R0565 (Recommended)"** (`docs/research/games_campaign/risposta.txt` on branch `research-games-campaign`): one release under SIMD Paths' register, no Roadmap change.

## Model

- **The model actually in force: Sonnet 5.5** (model id `claude-sonnet-5-5`, stated by the session; his Q7 a, as received: *"a: Sonnet per tutti (Recommended)"* — Sonnet for Gate 2 and Gate 3 too). Read from the settings, as the CLAUDE.md "model policy" requires and not assumed: this repository's `.claude/settings.json` carries a `permissions` block and **no model key** (no `model`, no `fallbackModel`: `grep -c model` = 0); the user-level `~/.claude/settings.json` carries a `modelSettings` entry for `claude-opus-5-5` only (`effortLevel: high`) and no entry for Sonnet. Neither file pins the model; the effort is therefore the harness default for Sonnet, not the `high` that belongs to the Opus entry. Recorded so the audit does not assume it.
- **No deviation from the Gate Model Policy default** (rule 11), subject to D-6 for Gate 2. **Escalation decided once (rule 13): none.** No correction introduces new CPU state or new architecture: A is one condition at an existing latch on a previous level the drive already stores; B is a decode step in the address map (a map change that is his to approve, §6.3, not new machinery: no state, the window table unchanged); C copies guarded, already ratified (R0578) text into the instrument. Gates 2 and 3 stay on Sonnet (his Q7). The `gate-*` subagents are not invoked.
- **The model of each Gate, as recorded (Gate 2 finding 2; his Q7 a asked Sonnet for every Gate).** Gate 0 and Gate 1: Sonnet 5.5, in the session. **Gate 2: the reviewer was invoked by the orchestrator with `model: sonnet`** (the Agent tool's per-invocation override); that is what was REQUESTED and is the model of record. **The reviewer's own note (`docs/gate2/review.txt`, line 1) says "Reviewer: Opus 5.5" and calls that a deviation from this document's "Sonnet" by the coordinator's brief: that claim is not what was requested**, and the session cannot observe which model served the response (CLAUDE.md, the limitation it states); it is recorded here as the reviewer's claim, not as a fact, so that the audit does not assume either. If the reviewer was in fact Opus, that is an unrequested escalation, harmless to the verdict (no BLOCKING finding; every finding is applied to text and checked by the fresh agent and by his questions) and recorded as D-6. Gate 3: Sonnet (his Q7 a), not yet run. The commit trailer of the Gate 2 application is D-1's.

## What opens it

- His request (2026-12-09), as received: *"Dobbiamo fare una campagna di compatibilità software. Nella directory Amiga-floppy ci sono delle Immagini di giochi. Vorrei che Aminds fosse in grado di eseguirle sino alla schermata di gioco vero e proprio (No titoli introduttivi)."* The campaign (branch `research-games-campaign`, Roadmap §6, no Gates): 141 games, 105 reach real play with the Oracle at epsilon = 0, 5 stop on a model defect that the Frozen Reference shares, 17-18 on a protection or a bad disk, 13 open.
- His answers to the campaign's questions (2026-12-10, verbatim in `docs/research/games_campaign/risposta.txt`): Q1 *"a: come R0565 (Recommended)"*; Q2 *"a: piccole, poi prefetch (Recommended)"*; Q3 *"b: regola da WinUAE/vAmiga"*; Q4 *"a: fuori campo (Recommended)"*; *"Audio IM2: a: prima la fonte (Recommended)"*; *"Rainbow dove: a: nella release delle piccole (Recommended)"*.
- His answers to Gate 0's questions (2026-12-10, `docs/gate0/risposte.txt`, as received): Q1 Rainbow *"a: fuori, ricerca breve (Recommended)"*; Q2 CIA mirrors *"a: sì, approvo (Recommended)"*; Q3 motor *"a: sì (Recommended)"*; Q5 audio IM2 *"a: sì, resta aperto (Recommended)"*; Q4 port 1 *"a: con la macro di R0578 (Recommended)"*; Q6 patch *"a: sì, una, come R0565 (Recommended)"*; Q7 model *"a: Sonnet per tutti (Recommended)"*; Q8 sitting *"a: sì, due righe (Recommended)"*.

## Scope

| | title | correction | text (final for ratification, `docs/gate1/adr_amendments.txt`) | verdict |
|---|---|---|---|---|
| A | *Crazy Cars II* | the motor latch takes MTR\* low in the previous pin state OR the new one | ADR-0061 Amendment **A4** (C-DM11') | **IN.** HRM silent (the game violates the 1.4 µs setup); both pinned emulators agree (one lineage); a convention amended |
| B | *Overlander* | $A00000-$BFFFFF resolves to the CIA windows by A13/A12 (A13 = A12 not folded: CC-49) | ADR-0016 Amendment **A2** (H-M2 closed for the CIA block; ADR-0022's disposition annotated) | **IN, a map change he approves (§6.3).** node014B states it; its printed binary patterns have the chips exchanged (A13/A12 and A0), the prose and the two addresses are followed |
| C | *Live and Let Die* | the Reference carries R0578's player-2 pointing model under the same macro AM_CORES_USB_PAD2 | ADR-0034 Amendment **A4** | **IN.** A pure addition to the instrument; the default Reference unchanged; no hardware claim |

**Out, named** (his answers): *Rainbow Islands* (a Copper MOVE to $1FA / $1C0-$1FC halting the Copper: neither pinned emulator has the rule; a separate short research, his Q1 a); *Impossible Mission II* (the audio `datpend` kept across a DMA stop: the HRM does not support clearing it and the trial moves every acceptance golden; open, register row R-AUD-DATPEND, text below and in `specs/spec.md` L, his Q5 a); the 68000 prefetch queue; the 17-18 protection and disk titles; the 13 titles still open; the 8520 datasheet as a source (not admitted). No scratch trial (`AM_COPFIX`, `AM_AUDDATFIX`, `AM_COPCNT`, `AM_MOTORFIX`, `AM_CIAMIRROR`) enters any file.

## ADRs touched

| ADR | amendment | what | convention / row |
|---|---|---|---|
| 0061 (drive and medium) | A4 (A3 is the last on the file) | Decision 3.4's motor sentence and row C-DM11 annotated; CONV-DT1's "PB7 never from `prev_pins`" annotated | C-DM11' (C-DM11 amended); R-DM-MTR-PREV |
| 0016 (address map) | A2 (A1 is the last) | the fold ahead of the table's fall-through; H-M2 annotated closed for the CIA block | CC-49 (the corners); R-CIA-CORNER-00, R-CIA-CORNER-11, R-CIA-NODE014B-PATTERN |
| 0022 (CIA pair) | no amendment (A1, A2 stay) | the H-M2 disposition (:485-492) is annotated | |
| 0034 (input offload) | A4 (A3 is the last) | the Reference carries R0578's guarded text | none |
| 0023 A1 | no amendment | the base-plus-patch procedure is cited, as R0565's | |

B reads node014B's decode sentence against node00D3's "A0 0000 - BE FFFF Reserved. Do not use." (Gate 2 finding 1): the row is taken as a rule for software, not as "the decode refuses"; the reading is declared in ADR-0016 A2.5 and put to him in Q2.

## Authority

Manifest v2.2 → this document → the ratified amendment texts → the specifications (`specs/`) → the acceptance tests → the existing implementation (Manifest §11.1). The Frozen Reference is corrected by base plus patch (ADR-0023 A1; `reference/README.md` "The procedure"): ONE patch for the release, the tenth, tag `frozen-reference-r0584` (his Q6 a). Architectural Authority (§6.3): B is a change of the address map and waits for his approval; nothing else touches core architecture, repository structure or HAL boundaries.

## What Gate 1 corrected in Gate 0's drafts

1. **B's dissent text.** The node's patterns have CIAA/CIAB exchanged in A13/A12 AND in A0, not only in A13/A12 (Gate 0's fresh check, applied here in A2.3).
2. **B's corners.** The draft said "unclaimed" and "vAmiga drives both chips on 00". The emulators' source, reread: for A13 = A12 = 0 BOTH serve both chips by byte lane (and in a write both WinUAE and vAmiga write both chips whatever the lane); for 11 both return bus residue and no chip. His decision "as today" stands; the finding is put to him as Q3 of the ratification questions and carried as two register rows.
3. **A's second sentence.** The previous level of PB7 is read from `prev_pins`. CONV-DT1 (ADR-0061 A1/A3) and the header of `tests/check_drive_event_closure.sh` say PB7 is never read from `prev_pins`; the text names both and annotates them (A4.3).
4. **C's extent.** "A3's guarded additions" is the machine's six guarded blocks and the header's blocks, NOT R0521's hash (the Reference is not hashed) and not R0565's header sentence. The default Reference is shown unchanged by output (preprocessed identity, exporter identity, goldens).
5. **B's form.** Gate 0 folded ahead of the table loop (and in `resolve_timed_cycle`). R0565 measured that shape at +2.4 % / +5.0 % on the host; the specified form folds only on the fall-through of the table and adds an early-out in `cia_for_cycle` that replaces two compares: no instruction on a table hit. Gate 0's form is the named fallback.
6. **Citations.** WinUAE's disk rule is at `disk.cpp:3599-3606` (not 3588-3606), vAmiga's block at `Memory.cpp:871-876`, the H-M2 future-implication at `0016:372-375`; `docs/gate1/citation_check.txt` lists every citation with its result and what could not be checked.
7. **Older guards.** The ten corrections change the patch count in eight older release guards and three CMake echo lines (nine to ten), the CS7 declared hunks (`am_memory.c`, `am_drive.c`), and the pin table of `check_smp_barrier.sh`: each is amended where it lives (`specs/spec.md` F). Gate 0 had not named them.

## Dependencies

- **Base:** `main`; Gate 0 and Gate 1 were cut at `9d7aecb5` (R0583, R0561, R0581, R0582 merged; `main` has moved since only by CLAUDE.md). The Reference patch is cut after R0580's (the ninth, tag `frozen-reference-r0580`); this is the tenth, `frozen-reference-r0584`. Gate 3 starts on a `main` that carries whatever has landed since; if another correction lands first the letters and ids are reread.
- **R0583** changed the board's hot functions; `check_cck_structure.sh`'s base is R0583's F image (ELF sha256 `798f7d63...`). It was read with `nm` at Gate 0 and NOT run.
- **No other release is open** (CLAUDE.md item 1).
- **Rollback and freeze-time guards (Gate 2 finding 5).** The rollback image is `kernel8-r0583-shipped` (sha256 `2863b1049d986b1fa46c5f9f936d705fc3f4c6c2922d6fe3cac522008136c643`). At Gate 5 `check_cck_structure.sh`'s base moves to R0584's F Spooky image (as at R0583, R0561, R0582, R0580) and the tag `frozen-reference-r0584` and "corrected ten times" are recorded. The expected `check_cck_structure.sh --verify` reading is SC1 holds, SC2 DIFFERS accepted, with Spooky Town rule L as arbiter, decided before the image is built (`specs/spec.md` F item 4).

## Specifications

| file | contents |
|---|---|
| `docs/gate1/adr_amendments.txt` | the three amendment texts (ADR-0061 A4, ADR-0016 A2, ADR-0034 A4), each with its source and evidence class, and the register row R-AUD-DATPEND |
| `docs/gate1/citation_check.txt` | every citation reread; the bit tables of the test addresses |
| `docs/gate1/ratification_questions.txt` | seven questions, Italian |
| `specs/spec.md` | rules A-C with the exact statements and sites, the tests named and their assertions, mutants, older assertions read, the Oracle and games list, performance, the verify integration, the board, the order of work, the register rows |
| `specs/reference_correction_plan.md` | one patch, five files, cut after R0580's; the tag |
| `specs/goldens_plan.md` | the acceptance set's goldens are expected UNCHANGED: the plan states the check (and a stop if a line differs), not a regeneration |

## Acceptance tests (Gate 3 runs; Gate 4 reads)

- **Per correction, on the host** (`specs/spec.md`): A's `test_camp_a_motor` (T-A1-T-A11), B's `test_camp_b_cia` (T-B1-T-B11, including the 4,096-address differential and the class), C's `test_camp_c_pad2` (T-C1-T-C6, including the two-tree differential); each ONE source built against the machine and the Reference; each new behaviour FAILS on the base and the regression guards pass; every mutant killed (equivalent ones recorded).
- **What the Oracle shows (Gate 2 NIT 9).** A and B change both trees in the same statement and the twin check enforces text equality, so the Oracle at epsilon = 0 cannot detect an error in the RULE, only a divergence between the trees. The independent evidence is the host tests and the three titles reaching play; the Oracle PASS on them shows the trees agree, not that the rule is the hardware's.
- **The titles the fixes free**, with the Oracle at epsilon = 0 (frames and audio): *Crazy Cars II* (race), *Overlander* (past the poem page), *Live and Let Die* (port-1 joystick, with the PAD2 exporters).
- **The acceptance set** (*State of the Art*, *Capricorn One*, *Workbench 1.3*): the Oracle PASS serial and cores, and the goldens identical field for field (Gate 0 already shows it with the scratch fixes, t3).
- **R0565's nine titles** and **the campaign's regression list** (`specs/spec.md` G): unchanged against the unmodified machine, PASS/PASS (the two titles that change by the port-1 joystick being present are named there).
- **The checks**: the twin texts, the macro-off preprocessed identity, the exporter identity, the Reference guard for the tenth patch (all in `verify`), and the CS7 identity with this release's declared hunks.
- **Performance on the host** (R0563 C-10's benchmark, +3 % stop threshold) before any board image.

## Board sitting (Gate 4; his alone; his Q8 a; `docs/gate0/sitting_plan.txt`)

His standing rule applies: *"dobbiamo ridurre al minimo e all'essenziale i run sulla board"*. Two rows: (1) *Spooky Town*, rule L (mandatory: B changes `am_memory_read16/write16`; `check_cck_structure.sh --verify` is expected to read DIFFERS on SC2); (2) *Workbench 1.3*, the board Oracle. The failure modes foreseen and how each is shown distinguishable on the PC before an image is delivered are in the plan and `specs/spec.md` J. *Crazy Cars II*, *Overlander* and *Live and Let Die* are decided on the PC.

## Register rows (written at the freeze)

C-DM11' (from A), R-DM-MTR-PREV, CC-49, R-CIA-CORNER-00, R-CIA-CORNER-11, R-CIA-NODE014B-PATTERN; H-M2's three rows annotated; R-DM-GAMES gains "A, B, C corrected". The row for E, whose text is written here because the state file is not edited at this Gate:

> **R-AUD-DATPEND** | the audio data word latched by a CPU write to AUDxDAT before a DMA stop is KEPT across the stop and consumed at the next DMA start (ADR-0029 D1/D2, ADR-0041 :293-299, R0432 G7(c)) | convention | trigger: an A500 trace of "AUDxDAT write, DMA stop, DMA start", or his admission of WinUAE's `dat_written` rule (`audio.cpp:2433-2436`, with its other clears at :1876, :1897, :2404; NOT the same rule as the scratch trial "clear `datpend` at 000->001") as evidence for a declared convention | owner: the milestone release flow | *Impossible Mission II* waits on an interrupt that fires when DMA restarts with a stale latched word; the scratch trial is Oracle-clean on the title (PASS 18,000 fields) and MOVES the acceptance set (*State of the Art*: 11,071 of 12,800 fields from 432; *Capricorn One*: 10,924 of 12,000 from 1076), i.e. every golden. The HRM (node00E4, node00E5, node00F2) does not say a latched word is discarded or kept; Figure 5-8 (not in the text corpus) is read in ADR-0029 D2's ratified table as today's behaviour. Not in R0584 (his Q5 a, "a: sì, resta aperto").

## Deviation log

| # | what | why | recorded |
|---|---|---|---|
| D-1 | **The commit trailer.** Gate 1's commits end `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` while the model that ran is Sonnet 5.5. | The Gate 1 brief names the trailer as the owner's standing rule for this repository, and the recent history uses it (`git log`: the last commits carry it, one Gate 0 commit carries Sonnet 5.5). The model in force is stated above, so the audit trail does not depend on the trailer. Gate 0 recorded the same mismatch (`docs/gate0_research.txt`). | here; the trailer is not the audit evidence |
| D-2 | **No fresh-agent check of the ratification questions yet.** | The question-check rule (2026-11-25) applies before they reach him; Gate 1's brief did not include it. Q3 carries a finding that is new since Gate 0 (the corners), the first to verify. | `docs/gate1/ratification_questions.txt` header |
| D-3 | **The `.md` form.** This document and `specs/*.md` are Markdown (the repository's convention for the Release Document and specs, R0565); the Gate 1 records are `.txt`. | convention | here |
| D-4 | **ADR texts not placed in `docs/adr/`.** | Gate 1 writes the final texts; placement is Gate 3, after ratification (R0578's and R0565's order). | `docs/gate1/adr_amendments.txt` header |
| D-6 | **Gate 2's model.** Requested: `model: sonnet` (the orchestrator's invocation, his Q7 a). The reviewer's note claims Opus 5.5 "by the coordinator's brief". | The claim does not match the request; the session cannot observe the serving model. Recorded as stated by both, not resolved. | here; `docs/gate2/applied.txt` finding 2 |
| D-5 | **The ratification of Gate 1 is not "advance".** | R0565 was ratified in advance by his words; nothing of the kind has been said for R0584. | `docs/gate1/ratification_questions.txt` |

## Next

The fresh-agent check of `docs/gate1/ratification_questions.txt` (D-2; Q3 carries the corners, a finding new since Gate 0), then his answers, once. Then Gate 3 (Sonnet) on a `main` that carries what has landed, Gate 4 with his two-row sitting, Gate 5. (Gate 2 is done: order per its finding 2, apply, check, ask.)
