# R0578 - Two USB joysticks as two players (R-USB-TWOPLAYER)

**Status (2026-12-03): Gate 1 done.** Gate 0 is closed with his five answers (D1 a, D2 a, D3 a, D4 b, D5 b: `docs/gate0/risposte.md`). Gate 1 wrote the specification (`specs/usb_two_players.txt`, revision 1), six ADR amendment drafts and the S5 sitting plan (`docs/gate1/`); no question is open for him (`docs/gate1/open_questions.txt`: "nessuna").
Next: the blind Gate 2 (Opus) and his ratification, before any code. No code under `src/` yet.

**Milestone (ASSUMPTION, pending his closure-audit answer):** the register row R-USB-TWOPLAYER lives in `NATIVE_USB_INPUT_MILESTONE_STATE.md` (line 96; origin R0576 Gate 0 Domanda 3), a milestone that is being closed in parallel
(its six phases are done: R0577 FROZEN 2026-12-02). R0578 is expected to be re-homed to SIMD Paths' register, as R0565 was. Reason recorded in `docs/gate0/dependency_and_options.md` section 2: the release changes
`src/machine/am_pointing_model.c`, and the Native USB milestone's constraint says nothing enters `src/machine/` (`NATIVE_USB_INPUT_MILESTONE_STATE.md:55`). Until he answers, the release is carried under the Native USB register and its branch is
`r0578-gate0` from `main` 5af848a1. Nothing else in this document depends on the home.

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
| 2 | blind architecture review (Opus) of the specification and the ADR amendments; his ratification | not started |
| 3 | tests and implementation (Opus); the host verify; mutants; T-ID | not started |
| 4 | the sitting S5 on the board (his alone); never attempted or simulated by Claude | not started |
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
