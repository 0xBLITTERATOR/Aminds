# ADR-0079 - Gate 2 history and the ratification

The release-local draft is `docs/adr_0079.md` (revision 3.1, commit `6e69a010`; revision 3 at `399c4212`; revision 2 at `6739d6b9`; revision 1 at `3daa9c63`). `docs/adr/0079-cores-allocation-and-schedule-contract.md` was created at the ratification (2026-10-11) together with the amendments and annotations of "Amends / Annotates"; the draft is history (banner added). Precedents: `releases/R0539_SMP_Flip/docs/adr_history.md`, `releases/R0538_Go_No_Go/docs/adr_history.md`.

**Rule-14 note (model).** Gate 0 and Gate 1 (revisions 1, 2, 3 and 3.1) ran on **Sonnet 5.5** (`claude-sonnet-5-5`; Gate Model Policy rules 10, 11 and 13); Gate 2 attempts 1-3 ran on **Opus** (configured effort high), by Gate 0's recorded escalation decision (Gates 2 and 3 on Opus) and Francesco's "Q11 Opus"; the recording of the ratification ran on Sonnet 5.5. No fallback was observed. **Gate 3 is next, on Opus.**

| attempt | revision reviewed | verdict | what changed in response |
|---|---|---|---|
| 1 (blind, Opus, 2026-10-10) | 1 (`3daa9c63`) | **FAIL** on B1 (D2.3's "shares no line" false) and B2 (liveness unsound); C1-C13, N1-N10 (`docs/gate2_review_attempt1.md`) | revision 2 (`6739d6b9`, Sonnet): B1 restated as a requirement on ADR-0080; B2 liveness rewritten (wait-for table, Paula processed at each line close, per-progress deadline, proof obligation on ADR-0080); C1-C13 (the second synchronisation point stated, ADR-0072 Q4's difference, ADR-0066 D2 / R-DN4 amended, no `WFE` in counted fields, three-of-four removed, LTO-proof ELF scan, 229-line peak, ...) |
| 2 (blind, Opus, 2026-10-11) | 2 (`6739d6b9`) | **FAIL** on one BLOCKING citation (BL-1: "1,155 line ends at most" misread ADR-0066's "at least 577-1,155"; no hardware bound exists); C-A to C-E; N-1 to N-12 (`docs/gate2_review_attempt2.md`) | revision 3 (`399c4212`, Sonnet): BL-1 withdrawn in four places and restated; C-A the collision-accumulator lock as a named exception; C-B Paula keeps the serial schedule whole on core 0; C-C A-Q2 and A-Q3 raised (Q3 (i) and Q7 (a) reconfirmed); C-D R-Q3-RETURN and the split of logical liveness from the timing bound; C-E two unlisted additions listed; N-1 to N-12 |
| 3 (blind, Opus, 2026-10-11) | 3 (`399c4212`) | **PASS WITH CONDITIONS**; BL-1, C-A to C-E and N-1 to N-12 met, no new BLOCKING; C3-1 to C3-5 (`docs/gate2_review_attempt3.md`) | revision 3.1 (`6e69a010`, Sonnet): text edits only (what Francesco was actually told at Q3; A-Q2 (ii) keeps the deadlines; A-Q3 (c)'s real costs and option (e); A-Q2 answered first with the non-(i) consequences; Amends row 12 annotated, not amended); N3-1, N3-2 named; the Italian page ready for ratification |

## Francesco's decisions

- **Gate 0's questions Q1-Q11, 2026-10-10:** *"R0540: Q1 a, Q2 sì, Q3 i, Q4 sì, Q5 a, Q6 sì, Q7 a, Q8 sì, Q9 sì, Q10 sì, Q11 Opus"* (`R0540_Cores_Allocation.md`, "Francesco's answers").
- **The ratification, 2026-10-11:** *"A-Q2: (i); A-Q3: (a); A-Q1: sì a tutti i gruppi, 256; Manifest: (a)."*

## Ratification

Ratified by Francesco on **2026-10-11** with the words **"A-Q2: (i); A-Q3: (a); A-Q1: sì a tutti i gruppi, 256; Manifest: (a)."** (revision 3.1, commit `6e69a010`, through the Italian page `docs/a_q_domande.md`). They ratify:

- **A-Q2 = (i):** Q3 (i) is kept on the corrected premise: the full-queue wait at the next line's start is a second synchronisation point (not a barrier); no hardware bound exists on the lines a legal step can close; the proof of D2.6 (f) is ADR-0080's; R-Q3-RETURN is the stop. Because A-Q2 is (i), the items of A-Q1 that presuppose the wait (group 1's full-queue wait, (xxxii), (xxii)'s wait, Amends 7, 8 and 10, R-QUEUE-WAIT-READING, R-Q3-RETURN, (xviii)) stand as written.
- **A-Q3 = (a):** Q7 (a) is kept with the corrected rule: no speedup where the Reference is paced, a floor where the new machine is paced, no numeric bar. *State of the Art* may end without a Reference-based figure.
- **A-Q1: every group, (i)-(xxxiv), none struck** ((xix) was struck in revision 2), **with the queue 256 deep** ((xxii)).
- **Manifest = (a):** the reading lives in ADR-0079, citing the ADR-0066 A1 (b) precedent (`0066:438`); **the Manifest is NOT edited and no erratum is written.**

**It is a ratification of the text, not of any measurement.** The Reference baseline sitting (D7, D11 (a)) is Francesco's alone, after Gate 3 writes the run sheet; ADR-0080 owes the proofs and the placements this ADR names.

**Where it was applied** (local, not committed, not pushed, not tagged, at the time of writing): `docs/adr/0079-cores-allocation-and-schedule-contract.md` (created: Status, the answers resolved inline, "Considered, not chosen", the ratification section); `docs/adr_0079.md` (banner); the amendments in `docs/adr/0074-*` (D8.1, D8.2), `docs/adr/0072-*` (Q4), `docs/adr/0066-*` (D2, R-DN4); the annotations in `docs/adr/0074-*` (D7.1), `0075-*` (D8), `0076-*` (D2.6), `0077-*` (D4, D5), `0078-*` (D2.3), `0072-*` (Alternatives 3), `0066-*` (D3, D4), `0067-*` (D3, C-0067-CORES) and `0063-*` (D1); the Gates table and a section of `R0540_Cores_Allocation.md`; the ledger row and the register rows of `COMPONENTS_ON_CORES_MILESTONE_STATE.md`. **Not done, by design:** `src/`, `include/`, `tests/`, `tools/`, `reference/`, the root `CMakeLists.txt` (R0540's Gate 3 writes the recipe, the rule script and the run sheet; no `src/` change), the Manifest, the Roadmap. `CLAUDE.md` item 1 does not state R0540's status and was not edited.
