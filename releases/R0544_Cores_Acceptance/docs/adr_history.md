# ADR-0083 - Gate 2 history and the ratification

The release-local draft is `docs/adr_0083.md` (revision 1.1, commit `0b77e35a`; revision 1 at `d45232f4`). `docs/adr/0083-cores-acceptance-reading.md` was created at the ratification (2026-10-15) together with the annotations and the one amendment of a reading of "Amends / Annotates" rows 1-8; the draft is history (banner added). Precedents for the form: ADR-0082 (`releases/R0543_Cores_Default_Flip/docs/adr_history.md`, commit `6c5b1c34`), ADR-0081 (`3240bd38`), ADR-0080 (`d24ccda7`), ADR-0079 (`90ec97ed`).

**Rule-14 note (model).** Gate 0 and Gate 1 (revisions 1 and 1.1) ran on **Sonnet 5.5** (`claude-sonnet-5-5`; Gate Model Policy rules 10, 11 and 13; Gate 0's recorded dependency analysis, "no escalation"); the blind Gate 2 attempt 1 ran on **Sonnet** too, by Francesco's Q9 ("sì, ADR-0083, Sonnet"), a recorded deviation from the `gate-architecture-review` agent's Opus default, as at R0539 and R0543; the recording of the ratification and Gates 3-5 ran on Sonnet 5.5. No fallback was observed.

| attempt | revision reviewed | verdict | what changed in response |
|---|---|---|---|
| 1 (blind, Sonnet, 2026-10-15) | 1 (`d45232f4`) | **PASS WITH CONDITIONS**, no BLOCKING (`docs/gate2_review_attempt1.md`) | revision 1.1 (`0b77e35a`, Sonnet): **C1** thresholds 1/2/5 kept with first-principles derivations, what UNAMBIGUOUS certifies and does not; **C2** 1.044 labelled a floor, "never a slowdown" withdrawn; **C3** D1.9 completed, A-Q2 added; **C4** D3 a weakening, "presentation off core 0" defined, A-Q3 added; **C5** control-identity proof on three titles and against the recorded sha256; **C6** `tools` in the diffs; **C7** committed-capture invalid = report, A-Q1 completed; **N1-N7** as sentences. No second attempt required. |

## Francesco's decisions

- **Gate 0's questions Q1-Q9, 2026-10-15:** *"R0544: Q1 b; Q2 sì; Q3 a; Q4 confermo; Q5 b; Q6 a; Q7 a; Q8 a; Q9 sì, ADR-0083, Sonnet"*, and later the same day, superseding Q7 (a): *"R0510-B: riapri come R0546, prima della chiusura."* (`R0544_Cores_Acceptance.md`, "Francesco's answers").
- **The ratification, 2026-10-15:** *"R0544 A-Q1: A1 a; A2 a; A3 a; A4 b; A5 sì in blocco."*

## Ratification

Ratified by Francesco on **2026-10-15** with the words **"R0544 A-Q1: A1 a; A2 a; A3 a; A4 b; A5 sì in blocco."** (as received), on revision 1.1 (commit `0b77e35a`), through the Italian page `docs/a_q1_domande.md` (choices A1-A5; A1, A2 and A5 are A-Q1, A4 is A-Q2, A3 is A-Q3). They ratify:

- **A1 = (a):** the day-to-day control's thresholds 1 / 2 / 5, with the stated limits (UNAMBIGUOUS certifies only "no day-to-day drift detected"; not R's repeatability, not R0460's 6.3 % lottery, which exceeds the 4.4 % margin).
- **A2 = (a):** one H boot each for *Capricorn One* and *Workbench 1.3*, with D2's pass rule as written.
- **A3 = (a):** E-PRES-FULL weakened by **annotation now**; the formal amendment of ADR-0072 Q4's text at R0546's Gate 0.
- **A4 = (b):** R0544's acceptance sittings (the speedup reading and the two board-Oracle boots) **deferred to R0546's final image**; R0544 has no sitting of its own and delivers ADR-0083, the tools and the closure-audit outline and draft.
- **A5:** everything else, A-Q1 (i)-(xvii), as a block, the second readers (viii) included; none struck.

**It is a ratification of the text, not of any code or measurement.** The tools, the host checks and the freeze are Gates 3-5 of R0544; the sittings are R0546's and Francesco's alone.

## Where it was applied (local, not committed, not pushed, not tagged, at the time of writing)

- **Created:** `docs/adr/0083-cores-acceptance-reading.md` (Status, "Ratification", the answers resolved inline, "Considered, not chosen", the Amends table with each row's place, the revision log).
- **Draft banner:** `docs/adr_0083.md` (SUPERSEDED).
- **Annotations** (label: "Annotated by ADR-0083 (R0544), RATIFIED by Francesco 2026-10-15 (...)"): `docs/adr/0079-*` D11 "Named, not decided" (row 1), D7.5 (row 2), D11 (b) (row 3), D8.3 (row 7), D9.1 (row 8); `docs/adr/0081-*` A-Q1 (xlix) (row 4); `docs/adr/0082-*` D12 (row 4); `docs/adr/0072-*` Q4 and the Register row R-PRES-FULL (row 5; by A3 (a) an annotation, not an amendment of the text).
- **Amendment of a reading:** `docs/adr/0079-*` D10's register line "R-PRES-FULL, R-PRES-CORES, ..." (row 6; "Amended by ADR-0083 (R0544)", the previous reading kept).
- **The freeze's** (Gate 5, row 9): `COMPONENTS_ON_CORES_MILESTONE_STATE.md`, `CLAUDE.md` item 1, the Release Document. **Not done, by design:** `src/`, `include/`, root `tests/`, `tools/`, `reference/`, the Manifest, the Roadmap.

## Gates 3-5

See `R0544_Cores_Acceptance.md`, "Gate 3" and "Result of Gate 5".
