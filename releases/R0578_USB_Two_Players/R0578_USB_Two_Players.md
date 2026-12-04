# R0578 - Two USB joysticks as two players (R-USB-TWOPLAYER)

**Status (2026-12-04, Gate 5): FROZEN 2026-12-04** (his "a: congela e unisci (Recommended)", `docs/gate4/risposte_congela.txt`; record `docs/gate5_freeze.txt`): the sitting S5 PASS (his twelve "si", the reader S5 VERDICT PASS), the verify on a clean clone of the merge commit `eba04871` VERIFY_EXIT=0 (36,294 [PASS], 0 FAIL), the image rebuilt from the merge commit cmp-identical to `kernel8-r0578-f` (3c5fccc2...), delivered as `kernel8-r0578-shipped`; R-USB-TWOPLAYER closed "as far as D5 b allows", R-USB-TWOPAD-REAL and R-TP-* rows opened. The status that stood before follows.

**Status (2026-12-04): revision 5 RATIFIED by Francesco, "a: ratifico (Recommended)"** (`docs/gate3/risposte.md`, question `docs/gate3/domanda_ratifica_r5.md`, its fresh check `docs/gate3/question_check_ratifica_r5.txt`): the sitting plan and the spec's section 13, revision 5. The run sheet is to be run; **Gate 4, the sitting S5, is his alone.** The status that stood before follows.

**Status (2026-12-03): Gate 3 DONE on the host (Opus 5.5), not frozen.** Tests first with their base runs (`docs/gate3/base_fail/`), the code behind `AMINDS_USB_PAD2` (ON by default), the six ADR amendments placed as RATIFIED 2026-12-03; T-ID: the RP2040 image == `kernel8-r0575-shipped.img` (854bb47b...), the default with PAD2 off == `kernel8-r0577-shipped.img` (9fb6c822...), every other image cmp-checked, the host identical by the R0541 method and by the exporter's output; R0578's mutants 55 of 55 killed; the existing runners of R0574-R0577 re-run (no new survivor); the image `kernel8-r0578-f` delivered (3c5fccc2...); the reader `read_s5.py` pinned to it; the Italian run sheet `docs/gate3/run_sheet.txt`. Record: `docs/gate3_record.txt` (with the verify on a clean clone). **G3-Q (found at Gate 3) answered by him 2026-12-03: "c: tutti e due (Recommended)"** (`docs/gate3/risposte.md`): revision 5 of the sitting plan and of the spec's section 13 (the mouse unplugged and replugged twice, d1 in the Workbench and d2 in the game; q7/q8 reworded, q11/q12 added), the reader and the run sheet with it; no code or image change (`docs/gate3/g3q_record.txt`). **Revision 5 awaits his ratification**; the run sheet stays marked not to be run until then. Gate 4 (the sitting S5) is his alone; Gate 5 is a separate step. The status that stood before follows.

**Status (2026-12-03): RATIFIED by Francesco, "a: ratifico (Recommended)"** (`docs/gate2/risposte.md`, question `docs/gate2/domanda_ratifica.md`, its fresh check `docs/gate2/question_check_ratifica_fresh.txt`): specification revision 4, ADR-0034 A3, ADR-0093 A3, ADR-0090 A7, ADR-0068 A3, ADR-0086 A7, ADR-0069 A2 (draft 4), decisions N1-N8. Gate 2: round 1 FAIL, round 2 PASS WITH CHANGES, narrow re-read PASS WITH CHANGES (`docs/gate2/round2_reread.txt`), applied in `docs/gate2/revision4_record.txt`. **Gate 3 next, on Opus.** The status that stood before follows.

**Status (2026-12-03): Gate 1 reworked, Gate 2 round 2 answered (revision 3; his third-pad answer "a: prende subito il posto (Recommended)" recorded).** Round 2 (Opus, `docs/gate2/round2_review.txt`: PASS WITH CHANGES, 1 MAJOR, 7 MINOR, 4 NOTE) is answered in `docs/gate2/revision3_record.txt`; a fresh agent re-reads the MAJOR's clauses before his ratification. Revision 2's status follows. Gate 0 is closed with his five answers (D1 a, D2 a, D3 a, D4 b, D5 b: `docs/gate0/risposte.md`). Gate 1 wrote the specification (`specs/usb_two_players.txt`, revision 1), six ADR amendment drafts and the S5 sitting plan (`docs/gate1/`). The blind Gate 2 round 1 (Opus, `docs/gate2/round1_review.txt`) returned FAIL (1 BLOCKING, 5 MAJOR, 11 MINOR, 3 NOTE; no redesign); revision 2 of the specification and drafts answers every finding (`docs/gate2/revision2_record.txt`).
The one question that was his, the third joystick when one of the first two is unplugged, is ANSWERED (`docs/gate2/risposte.md`: "a: prende subito il posto (Recommended)"); `docs/gate2/ratification_notes.txt` (Italian) keeps the consequences of his answers in plain words, and Part B is the record of that answer.
Revision 4 (2026-12-03): the narrow re-read of revision 3 (`docs/gate2/round2_reread.txt`: PASS WITH CHANGES, 4 MINOR, 7 NOTE, no further review round) is applied (`docs/gate2/revision4_record.txt`); the Italian notes and the ratification question (`docs/gate2/domanda_ratifica.txt`) go through the question check, then his ratification, before any code. No code under `src/` yet.

**Milestone (RESOLVED 2026-12-03):** the release is under SIMD Paths: the register row R-USB-TWOPLAYER is in `SIMD_PATHS_MILESTONE_STATE.md` (owner R0578; re-homed there at the closure of Native USB Input, which is closed history), and every register row of the specification's section 14 is written there at freeze. Reason (`docs/gate0/dependency_and_options.md` section 2): the release changes
`src/machine/am_pointing_model.c`, and the Native USB milestone's constraint said nothing enters `src/machine/`. Branch `r0578-gate0` from `main` 5af848a1, main d5b5e180 merged at revision 2.

**Model (Gate Model Policy, decided once at Gate 0):** ESCALATED. Gate 2 and Gate 3 on Opus (`gate-architecture-review`, `gate-new-mechanism-implementation`); Gates 0, 1 and 5 on Sonnet; no further escalation pre-decided
(rule 13's Fable exception only for a recorded Gate 3/4 finding). Reason: genuinely new architecture and new state (the packet contract's one SW_STATE word; the pointing model's per-port ownership and hash; core 3's per-device
assignment; four places that key per-device state on "pointing or switch"). Full argument and citations: `docs/gate0/dependency_and_options.md` section 5. No deviation.

## What opens it
His word of 2026-12-03, "Ok", to the coordinator's proposal "Poi: il gioco a due (R-USB-TWOPLAYER) ... Sono due joystick USB come due giocatori. Il secondo va sulla porta del mouse quando il mouse non e' collegato."
It comes from R0576 Gate 0 Domanda 3: "a: un giocatore ora, due giocatori in una release dopo (Recommended)" (`releases/R0576_USB_Other_Pads/docs/gate0/risposte.md:14-21`).

## Scope (what the Gate 0 record supports; his answers decide)
- In (candidate): the first USB joystick on the Amiga's second port as today; the second USB joystick on the first port when no mouse is attached; per-player held state released on every transition; the F12 menu's two words; the input record and the barrier hash dispositioned;
  rule L read on the release's own image and on the board; a board sitting with two real pads (his Domanda 5).
- Out (unless he decides otherwise): the RP2040 firmware and image (Domanda 1); a joystick emulated by the keyboard (none exists: research 2.10); XInput and non-HID pads (R0576's D2 a); a second mouse (R-USB-PTR-MULTI stands); any change to the Frozen Reference or the Oracle.

## Documents
| file | what |
|---|---|
| `docs/gate0/research.md` | the facts: the Amiga side (AHRM sweep with dispositions), the model, the wire, core 3, the Pico, the cases (hot-plug, mouse, F12 menu, rule L, determinism, the Oracle) |
| `docs/gate0/dependency_and_options.md` | the dependency analysis, the declared regions, the scope options S0-S3, the RP2040-path question, the model decision, what Gate 1 must produce |
| `docs/gate0/domanda.txt` | the five questions for Francesco, in Italian, with options (draft, to be converted) |
| `docs/gate0/question_check_gate0.txt` | the author's check of every claim in the questions (a fresh agent's second pass is owed before they reach him) |

## Gates
| Gate | what | state |
|---|---|---|
| 0 | facts, dependency analysis, model decision, questions | DONE 2026-12-03; his answers D1 a, D2 a, D3 a, D4 b, D5 b received |
| 1 | specification: the wire's spelling, where the player is decided, the model's per-port owner, the exact regions, tests first, the sitting plan | DONE 2026-12-03 (`specs/usb_two_players.txt` rev 1, `docs/gate1/`, `docs/gate1/gate1_record.txt`); no question open |
| 2 | blind architecture review (Opus) of the specification and the ADR amendments; his ratification | DONE 2026-12-03, RATIFIED ("a: ratifico (Recommended)"; `docs/gate2/`) *(Gate 3, 2026-12-03: this row said "not started" after the ratification. Fixed, not worked around.)* |
| 3 | tests and implementation (Opus); the host verify; mutants; T-ID | DONE 2026-12-03 on the host (`docs/gate3_record.txt`); G3-Q answered (c), revision 5 of the plan and section 13 awaiting his ratification (`docs/gate3/g3q_record.txt`) |
| 4 | the sitting S5 on the board (his alone); never attempted or simulated by Claude | not started; the image `kernel8-r0578-f` delivered, the run sheet `docs/gate3/run_sheet.txt` (revision 5, after his ratification) |
| 5 | freeze | not started |

## Standing constraints carried (CLAUDE.md, the milestone state)
Architecture before implementation (Manifest 4.1); No Magic; No Fabricated Knowledge (every claim in the record cites file:line or an AHRM node); Smallest Correct Change; scanline determinism above the priority order (4.4);
the Frozen Reference and the Perceptual Oracle untouched; the default images byte-identical where the new code is off (the U8 / ADR-0086 D8 precedent); this release's tests in its own `tests/`. Circle (GPL-3.0) consult-only;
WinUAE and vAmiga hypothesis-grade only (neither consulted at Gate 0). Bare-Metal Target Validation is Francesco's alone.

## Gate 1 documents
| file | what |
|---|---|
| `specs/usb_two_players.txt` | the specification: clauses TP-n.m, tests, mutants M1-M25, AT-1..AT-10, the S5 plan, the register |
| `docs/gate1/adr_0034_a3_draft.txt`, `adr_0093_a3_draft.txt`, `adr_0090_a7_draft.txt`, `adr_0068_a3_draft.txt`, `adr_0086_a7_draft.txt`, `adr_0069_a2_draft.txt` | the amendment drafts, placed at Gate 3 after ratification |
| `docs/gate1/sitting_plan.txt` | the Italian run sheet of the board sitting S5 (one boot; player 1 and the mouse only: his D5 b) |
| `docs/gate1/open_questions.txt` | "nessuna", with two consequences of his answers recorded |
| `docs/gate1/gate1_record.txt` | what was written, the design choices, the findings |
