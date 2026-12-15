# R0590 - State of the Art, the final acceptance sitting

**Status: FROZEN 2026-12-15** (his "a: congela e unisci (Recommended)"; record `docs/gate5_freeze.txt`; the acceptance of State of the Art met: F, C, K, `docs/gate4/reading.txt`). Earlier status line, kept: **(2026-12-15): Gate 1 COMPLETE (Sonnet 5.5). His answers of 2026-12-15 (`docs/gate0/risposte.txt`): Q1 "a: ratifico A-5 (Recommended)", Q2 "a: si rifà (Recommended)", Q3 "b: appena pronte, anche il 16". ADR-0084 Amendment A-5 is RATIFIED and placed in `docs/adr/0084-flip-core.md` (Frozen at this release's freeze); the F reader's specification is final; the acceptance tests and register rows are below. Next: Gate 2 (Sonnet review plus his question check), then Gate 3.** Research, specification and the ADR text only: no `src/` line, no image built, nothing run on the board. The sitting is his alone. Branch `r0590-gate0` from main `d2d78f5c` (R0591 FROZEN; shipped image `kernel8-r0591-shipped`, sha256 `f7a90334...852ad`).
line, no image built, nothing run on the board. The sitting is his alone. Branch `r0590-gate0` from main `d2d78f5c` (R0591 FROZEN; shipped image `kernel8-r0591-shipped`, sha256 `f7a90334...852ad`).

**Milestone.** *State of the Art* (`STATE_OF_THE_ART_MILESTONE_STATE.md`), ledger row R0590 "the final acceptance sitting", after R0589 (the unpaced tool) and R0591 (the custom mirror), both FROZEN
2026-12-14. Goal: read the three clauses of Roadmap v2.4 section 9B on the machine in force and close the milestone for "Aminds 1.0" before 2026-12-24: **F** fluid (paced, ratio 100, the bound he set),
**C** correct (the Oracle on the board's own hash stream), **K** capacity (unpaced, recorded, no bar).

## Model

- **In force at Gate 0 and the Gate 1 drafts: Sonnet 5.5** (`claude-sonnet-5-5`, stated by the session; `.claude/settings.json` carries no model key). Commits carry the trailer the brief gave
  ("Claude Opus 5.5"), which names the brief's family, not the model that ran.
- **Escalation decided once (rule 13): none. Sonnet for every Gate** (his Q4 "a: Opus per il meccanismo nuovo", R0588's `docs/gate0/risposte.txt`: R0590 on Sonnet; R0588's Release Document, Model
  section). Proven patterns only (R0586/R0588 readers and builders, R0589's reader and builder), no new architecture, no CPU state, no HAL line. No blind Gate 2; Gate 2 is a Sonnet review plus his
  question check. Any deviation is recorded here.

## Scope

**In:** one board sitting of five rows (table below) on images built at one commit; the F reader with the new dropped/repeated term and the all-window rule; the H reader and builder copy-adapted
from R0588's; the merge of R0588's and the dropped-frames research's branches (the readers and records reach main here); ADR-0084 Amendment A-5 (the bound in the ADR); the readings (F, C, K with the
twin and AT-2b's list); the freeze and the milestone-closure question. **Out, named:** any machine, HAL or `config.txt` change; a shipped image (none is delivered); Capricorn One and Workbench 1.3 F/H
rows; a bar on K; the Reference arm (R-UNP-REFARM); the reductions of dropped fields (R-PRES-DROPS); the games block.

## The sitting (proposed; the images do not exist yet, they are built at Gate 3 from the release's commit C*)

| # | kernel | log name | what to check |
|---|---|---|---|
| 1 | `kernel8-r0590-f-sota` (F: the shipped configuration, State of the Art, `arm_boost=1`; power-on to t >= 270; no input) | `r0590_f_sota.log` | `read_f_sota_r0590.py`: "F READING: VALID" and T1-T5 hold (ratio >= 100 and throttled 0 in every window, no window below -5,000 us, never shown <= 80 and repeated <= 80 per 1000 over t = 30..270); his eye and ear; this capture is also K's paced twin and the idle calibration, so it is read first |
| 2 | `kernel8-r0590-h-sota` (H: board hash, USB input, State of the Art; no input; about 5 minutes) | `r0590_h_sota.log` | `tools/board_compare_exit.sh` then `read_h_sota_r0590.py`: PASS with COVERAGE FULL or PARTIAL n of 12,770 (n >= 3,100) |
| 3 | `kernel8-r0590-u-sota` (U: unpaced, State of the Art; no input; to t >= 270) | `r0590_u_sota.log` | `read_k_unpaced_r0589.py --title sota --commit C* --twin r0590_f_sota.log`: valid, K recorded with the clock beside it, the twin equal |
| 4 | `kernel8-r0590-u-capricorn` (U; to t >= 205) | `r0590_u_capricorn.log` | the K reader, `--title capricorn` |
| 5 | `kernel8-r0590-u-wb13` (U; to t >= 200) | `r0590_u_wb13.log` | the K reader, `--title wb13` |

Order as listed. No input on any row. Five rows (his Q2 "a"); the images are delivered as soon as they are ready (his Q3 "b"). About 30 minutes of board time (an estimate, `docs/gate0/gate0_research.txt` section 3.5). The Italian run sheet is
a Gate 1 product (after his answers).

## Dependencies, in order

1. His answers to the questions (the amendment, the H row, the machine staying still until the closure).
2. Gate 3 starts by merging `origin/r0588-gate0` and `origin/research-dropped-frames` (documentation and tests only, no conflict); R-UNP-READER closes there.
3. No machine-moving release on main between C* and the closure (M5); otherwise the sitting is repeated.

## Schedule (target: freeze and the milestone-closure question before Thursday 2026-12-24; the sitting is the critical path)

| day | what |
|---|---|
| Mon 12-14 | Gate 0 and the Gate 1 drafts; questions after the fresh check |
| Tue 12-15 | his answers; Gate 1 final; Gate 2 (Sonnet review) |
| Wed 12-16 | Gate 3: merges, readers, builder, injector, images at C*, PC failure injection, identity checks; delivery by the coordinator |
| **Thu 12-17** | **his sitting** (slack Fri 12-18) |
| Fri 12-18 | Gate 4: the readings; questions after the reading |
| Mon 12-21 | Gate 5: freeze, merge, full verify on a clean clone (about 97 minutes at R0591), the freeze question |
| Tue 12-22 | the closure record and the closure question: State of the Art closed, "Aminds 1.0" |
| Wed 12-23 | buffer. The latest sitting day that keeps the closure question on 12-23 is Mon 12-21. |

## What Gate 0 found (`docs/gate0/gate0_research.txt`, every claim graded)

- Five rows are the minimum: F and H on State of the Art (clauses F and C name only State of the Art), three U runs (K has no figure on any machine). Capricorn One and Workbench 1.3 need no F/H row:
  R0591's own record shows their PC output identical to the base's (goldens unchanged, zero hits of the new decode).
- The H row is the one judgement call between two of his own rules (his minimum rule would skip it; M5 keeps it): put to him.
- The F bound's figures on R0588's own capture, under four counting conventions, sit 17-22 per 1000 under 80; the spec takes windows t = 30..270 (49 windows, 12,230 fields: 60.18 never shown, 62.55
  repeated) and reads every window for ratio, lead and throttled.
- **Contradictions and gaps found:** the register row R-PRES-DROPS is named in the state file but has no text anywhere (drafted); R0588's Release Document and ledger are stale; R0588's note that input
  cannot be seen on the F row is superseded by ADR-0095 D5's USB counters; R0589's `load_twin` does not enforce "same commit" (a twin of another prefix is accepted), so R0590's reading script must; the
  durations 270/205/200 s are confirmed in ADR-0095 D5, the K reader's table and R0589's ratification.
- **Not measured:** the host replay time of a 14,000-field board comparison; the U image's thermal behaviour; the spread of the F counters between boots on State of the Art (one reading exists).

## Gates (all Sonnet)

Gate 0 (this) -> Gate 1 (his answers; A-5 and the reader spec final; register rows; run sheet) -> Gate 2 (Sonnet review and question check) -> Gate 3 (build, inject, deliver; no machine change) -> Gate 4
(his sitting, the readings) -> Gate 5 (freeze record, merge, verify, closure question). Foreseen failures and how Gate 3 injects each: `docs/gate0/gate0_research.txt` section 8.

## Files

| path | what |
|---|---|
| `docs/gate0/gate0_research.txt` | the research record |
| `docs/gate0/domande_draft.txt` | the questions for him (Italian, three, each with a source note) |
| `docs/gate0/inherited/` | his answers and R0588's reading, byte for byte (so this release does not depend on the two branches) |
| `docs/gate1/adr0084_a5_draft.txt` | the ADR-0084 A-5 draft (RATIFIED 2026-12-15 and placed in the ADR; kept as the source of the placed text) |
| `docs/gate1/f_reader_spec.txt` | the F reader's specification, FINAL: the new term, rc semantics, the t=30 start, per-1000 computation, the input term, the twin-prefix check |
| `docs/gate1/register_rows_draft.txt`, `docs/gate1/register_rows.txt` | R-PRES-DROPS and the rows the reading may add: the draft and the FINAL text |
| `docs/gate1/gate1_record.txt` | Gate 1: what changed, why, every deviation from the drafts |

## Authority

Manifest v2.2 -> this document -> the Roadmap v2.4 section 9B and section 14 -> ADR-0084 (A-Q4, A-5 once ratified), ADR-0095, ADR-0083 D1.8, D2 -> the tests -> the implementation (section 11.1).
Nothing here amends a governing text before his ratification of A-5.

## Gate 1: the approved specification (2026-12-15)

**Rows (five, his Q2 "a"):** F `kernel8-r0590-f-sota`, H `kernel8-r0590-h-sota`, U `kernel8-r0590-u-sota`, `kernel8-r0590-u-capricorn`, `kernel8-r0590-u-wb13`; the table above, in that order, no input on any row.
**Images:** built at Gate 3 at one commit C*, with `src/` identical to main `d2d78f5c` (no machine, HAL or `config.txt` change; his premise "ok non facciamo altro"); delivered to the delivery folder as soon as ready, even on 2026-12-16 (his Q3 "b"); sha256 of each kernel and `config.txt` recorded in the Italian run sheet (Gate 3).
**Readers:** F: `tests/target/read_f_sota_r0590.py` per `docs/gate1/f_reader_spec.txt` (final; terms T1-T5, the input term, rc 0/1/2/3/4); H: `read_h_sota_r0590.py` with `tools/board_compare_exit.sh` (coverage floor 3,100 of 12,770); K: R0589's `read_k_unpaced_r0589.py` unchanged (frozen), called by the reading script `reading_r0590.sh`, which enforces the U-sota twin's build prefix (r0590-f with r0590-u-sota).
**Merges:** at the start of Gate 3 the branch merges `origin/r0588-gate0` and `origin/research-dropped-frames` (`--no-ff`, documentation and tests only, no conflict found at Gate 0, section 5 of `docs/gate0/gate0_research.txt`); R0588's Release Document is annotated, not edited (R-UNP-READER closes).
**AT-2b statement in the reading:** the reading prints R0589's AT-2b result as stated in R0589's record (`gate4_record.txt` N3, `gate5_freeze.txt:56`): the ON/OFF function diff lists `handle_move_generic.lto_priv.0` (`am_cpu.c`, source unchanged, LTO layout) and a twelve-function list, reported not failed; R0590 re-runs AT-2b on its own ELFs and prints the list it finds, with the twin witness (AU-8) as the behavioural evidence.
**Register rows:** `docs/gate1/register_rows.txt` (R-PRES-DROPS final text; rows the reading may add), written into the state file at Gate 5.

### Acceptance tests (Gate 3 implements each; each with its declared expected result BEFORE the run; the pass line is "ALL CASES READ AS DECLARED")

| id | test | expected |
|---|---|---|
| AT-1a | F reader rc 0: a valid capture, T1-T5 all hold | rc 0, "F READING: VALID, bound holds (T1-T5)" |
| AT-1b | F reader rc 1, each term alone: T1 (ratio 99 at t=5, t=20, t=40), T2 (throttled), T3 (lead -5001 FAILS, -5000 HOLDS), T4, T5 | rc 1, the term named with its figure |
| AT-1c | F reader rc 3, each validity name: SHORT, DAMAGED (cut line, lost window, t falling, first window not t=5), WRONG-IMAGE (r0588 banner, other diskette, hash banner, `unpaced=on`), NO-BANNER, FATAL, NO-FLIP, BOOST-REFUSED, INPUT, fields = 0 | rc 3, "INVALID (not read; the row is repeated)", the name |
| AT-1d | F reader rc 2 (unreadable file) and rc 4 (usage) | rc 2; rc 4 |
| AT-1e | NUL bytes are counted, not a fault; the original capture is never modified | read as valid |
| AT-2a | per-1000 rule at exactly 80.0 never shown and 80.0 repeated (integer comparison 1000*n <= 80*fields) | HOLDS, rc 0 |
| AT-2b | per-1000 rule at 80.1 never shown and 80.1 repeated, each alone | FAILS, named with the number, rc 1 |
| AT-2c | a window after t=270 carrying a huge cdrop is printed and not counted; the t=30 window is counted (a case moves one drop across t=25-30) | as stated |
| AT-3a | t=270 completeness: a real capture cut at t=265, and at t=255 | SHORT, rc 3 |
| AT-3b | last frame below 13,020 with a window at t>=270 | SHORT, rc 3; the first failing condition is named |
| AT-3c | a window at t>=270 and last frame >= 13,020 | VALID |
| AT-3d | the input term: a USB input counter increased (K reader's `INPUT_COUNTERS` and idle test imported read-only); idle pattern from R0588's no-input capture | INVALID INPUT, rc 3 (if the import faults, the fallback is recorded in Gate 3's record) |
| AT-4 | mutants of T1-T5 (each comparison, the t=30 and t=270 limits, the integer comparison perturbed; R0562's P1-P9 shape) | the selftest goes red for each |
| AT-5 | twin prefix check: R0588's F capture as the twin of a synthetic `r0590-u-sota` capture; a twin of the same prefix; a twin differing at one t | "TWIN OF ANOTHER BUILD", K reader not called; same prefix accepted; the t listed, exit 1 |
| AT-6a | `check_not_shipped_r0589.sh` on every F image and the H image | exit 0 (no `unpaced=on`); the line recorded |
| AT-6b | the same guard on each U image | exit 1 (HIT, REFUSED), expected |
| AT-6c | the guard's `--selftest` and on the shipped image (read only) | PASS; exit 0 |
| AT-7 | H reader and `board_compare_exit.sh`: R0588's 60 cases carried (names changed): ORACLE-FAIL at field k, PASS FULL and PARTIAL, DAMAGED before and after the verdict, garbled and well-formed `[BI]` in the tail, SHORT (< 3,100), WRONG-IMAGE, NO-EXIT, NOT-ADMISSIBLE, NO-BANNER, exporter at the wrong id | as declared per case |
| AT-8 | U rows through the K reader: SHORT, WEDGE, DAMAGED, WRONG-IMAGE (including the capricorn diskette under `--title sota`), BOOST-REFUSED, THROTTLED (current and sticky), INPUT, FATAL and `wait=fq`, RE-ANCHOR, a banner missing a shipped token, the synthetic ratio 130 / cyc 6.92e9 case | as declared per case |
| AT-9 | images and delivery: banners carry the expected names; the three U kernels differ only in diskette strings and image name; commit id equals C* and refexport's id; sha256 recorded; `src/` diff against `d2d78f5c` empty; F `config.txt` equals the shipped one (bytes) | as declared |
| AT-10 | every foreseen sitting failure injected on the PC and shown distinguishable (`docs/gate0/gate0_research.txt` section 8, in full, F, H, U and images lists); the failures only the board or his eye shows are stated, not injected | "ALL CASES READ AS DECLARED" |
| AT-11 | the reading script end to end on declared synthetic and re-bannered captures: order, AT-2b list printed, R-UNP-LAYOUT sentence printed, the cause sentence printed once; the re-bannered R0588 capture reads VALID, T1-T5 hold, never shown 60.18, repeated 62.55 per 1000 (declared before the run) | as declared |
| AT-12 | the merges at the start of Gate 3: no conflict; zero `src/` lines in the merged diff; R0588's annotation present | as stated |

## Model, Gate 1

Sonnet 5.5 (`claude-sonnet-5-5`); no escalation (decided once at Gate 0). Gate 1's record: `docs/gate1/gate1_record.txt`.

## Gate 3 (2026-12-15, Sonnet 5.5): images built, failures injected, run sheet written

Merges done (AT-12), readers and tests written (AT-1..AT-12 and Gate 2's G1..G10; five `add_test` entries and the verify chain; the full `verify` NOT run), the five images built at C* = `d6822129b2d4c60a3d4ba91c3b5936ac5d5f216b`
in `/home/francesco/aminds-build/r0590-g3/images/out/` (not delivered), 115 injected cases and 32 mutants as declared, the Italian run sheet `docs/gate3/run_sheet_it.txt`, the record `docs/gate3/gate3_record.txt` (decisions D-F3..D-F12,
D-G10, D-X1..D-X3; the finding that the diskettes are NOT embedded in the images but loaded from the card by name). Awaiting delivery and his sitting. No `src/` line changed; nothing run on the board.
