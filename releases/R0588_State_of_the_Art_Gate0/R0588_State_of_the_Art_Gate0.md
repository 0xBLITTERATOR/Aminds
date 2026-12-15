# R0588 — State of the Art, Gate 0

**Annotation, 2026-12-15 (R0590's freeze).** This release's records, readers and tests reached main through R0590's merge (his "a: congela e unisci (Recommended)", 2026-12-15), together with the research `research-dropped-frames`. R0588 is annotated, not frozen: it has no freeze of its own. R-UNP-READER (its F reader's absolute cyc rule at ratio != 100) is closed by this merge; no `.py` was edited. The status line below is as written at Gate 0.

**Status (2026-12-14): Gate 0 DONE, awaiting his sitting and his answers.** Research only: no `src/` line changes, nothing run on the board. The board sitting is his alone.

**Milestone.** *State of the Art* (`STATE_OF_THE_ART_MILESTONE_STATE.md`), the acceptance milestone of Roadmap v2.4 §9B. Opened on his answer of 2026-12-13, verbatim: *"a: apri con R0588 (Recommended)"*
(option text: "Il Gate 0 parte subito, in parallelo alla ricerca sui giochi. Ogni passo te lo porto per approvazione."; `docs/closures/2026-12-13_simd_paths/risposte.txt`).

## Model

- **The model actually in force: Sonnet 5.5** (`claude-sonnet-5-5`, stated by the session; this repository's `.claude/settings.json` carries no model key). Commits carry the trailer the opening brief gave,
  "Co-Authored-By: Claude Opus 5.5", which names the brief's model family, not the model that ran.
- **Escalation decided once (rule 13), recorded in `docs/gate0/gate0_research.txt` section 7:** R0588 itself: **none**, Sonnet for every Gate (proven recipes, no new architecture, no CPU state).
  **R0589** (the unpaced harness, if he starts K): a new HAL mechanism, so **Gate 2 (blind) and Gate 3 on Opus**, Gates 0, 1, 5 on Sonnet, his ratification before code. **R0590** (the acceptance sitting): Sonnet.
  The decision is put to him as Q4 in `docs/gate0/domande_draft.txt`; until he answers it is the recommendation, not a decision.

## Scope

**In:** (1) the state of each clause F, C, K on today's machine (main `e884ae3e`), with the status-line counters traced in `src/` (`docs/gate0/gate0_research.txt` section 1); (2) the board Oracle's coverage limit and what
bounded R0563's 6,121 fields (section 2, 3); (3) the unpaced harness: what exists, the design questions, the releases that follow and their model (sections 4, 7); (4) ONE board sitting of two rows
(`docs/gate0/run_sheet_it.txt`), the images built from main, their readers, and every foreseen failure injected on the PC (`docs/gate0/evidence/inject_sitting.txt`: 57 cases PASS, 0 FAIL);
(5) at most four questions for him (`docs/gate0/domande_draft.txt`).
**Out, named:** the bound on late and dropped fields (his number, filled from the sitting's reading); any machine or HAL change; the unpaced harness itself (R0589 if he opens K); Capricorn One and Workbench 1.3
on the board (not rows, argued in section 3); the acceptance sitting (R0590).

## What is here

| path | what |
|---|---|
| `docs/gate0/gate0_research.txt` | the research record: clause states, counters, the first-minute limit, the harness design, the releases and the model, what is missing |
| `docs/gate0/run_sheet_it.txt` | the sitting table (kernel / log name / what to check), the reading commands, each failure's meaning, the image sha256 |
| `docs/gate0/domande_draft.txt` | the questions in Italian |
| `docs/gate0/evidence/` | `inject_sitting.txt` (the run of every foreseen failure), `build_images.txt` (the builder's output), the readers' selftests, an example reading of the F reader on a real 1.8 GHz capture (Spooky Town, with a State of the Art banner added: it exercises the reader, it is not a State of the Art reading) |
| `tests/target/build_r0588_images.sh` | the images from a commit in a clean clone (R0586's recipes), F and H on State of the Art; the comparison tools at the H image's id |
| `tests/target/read_f_sota_r0588.py` | the F row's reader: validity (rc 3), ratio and throttled (rc 1), the counters per window, B1/B2/B3 printed and not judged |
| `tests/target/read_h_sota_r0588.py` | the H row's reader (R0586's, adapted): PASS with its coverage FULL/PARTIAL, FAIL, INVALID |
| `tests/target/mk_case_r0588.py`, `inject_sitting_r0588.sh` | the case maker and the injector |

## Authority

Manifest v2.2 → this document → the Roadmap v2.4 §9B and §14 → ADR-0079 (A-Q3 (c)), ADR-0083 (D1.8, D2), ADR-0078 → the tests → the implementation (§11.1). Nothing here amends a governing text.
A machine or HAL change (the harness) is Architectural Authority (Manifest 6.3) and waits for his ratification.

## Dependencies

- **Base:** main `e884ae3e`. The games research runs beside this release under its own register and holds the PC's emulator lock (`/home/francesco/aminds-build/.timing.lock`): the whole-demo host replay time
  was queued behind it for 11 minutes and cancelled: it is NOT measured (research section 2, 8).
- **Later releases:** R0589 (the harness) only after his answers to Q3 and Q4 and the ADR's ratification; R0590 (the acceptance sitting) on the image in force then. Games corrections that move the machine
  after the sitting make F and C read again on the final image (the closure's M5).

## Annotation (R0590 Gate 3, 2026-12-15; the text above is not edited)

- **R-UNP-READER** (STATE_OF_THE_ART_MILESTONE_STATE.md, opened by ADR-0095 D4): this release's F reader (`tests/target/read_f_sota_r0588.py`) judges BOOST-REFUSED by the absolute rule
  `median pmu cyc >= 8.25e9` per 5 s window. That rule holds only at `ratio` 100 (the paced image): it does NOT apply at `ratio` != 100. R0590's F reader (`read_f_sota_r0590.py`, copy-adapted, this file's
  reader untouched) refuses an unpaced capture by its banner (`unpaced=on` is WRONG-IMAGE), and on an unpaced capture the standing rule is the K reader's `CLOCK = cyc x ratio / 500` (R0589's
  `read_k_unpaced_r0589.py`). The row closes at the merge of this branch into main (R0590's Gate 5 edits the row's text with the other register rows).
- Status words above ("Gate 0 DONE, awaiting his sitting") are history: the sitting was done and read (his answers in `docs/gate0/risposte.txt` and the later record), and the bound he set
  (80 never shown and 80 repeated per 1000, 2026-12-14) is now judged by R0590's reader under ADR-0084 Amendment A-5.
