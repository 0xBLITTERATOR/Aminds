# ADR-0082 - Gate 2 history and the ratification

The release-local draft is `docs/adr_0082.md` (revision 1.1, commit `a837e19d`; revision 1 at `1103f599`). `docs/adr/0082-cores-default-flip.md` was created at the ratification (2026-10-13) together with the annotations and amendments of "Amends / Annotates" rows 1-13; the draft is history (banner added). Precedents for the form: ADR-0081 (`releases/R0542_Denise_Core1_Board/docs/adr_history.md`, commit `3240bd38`), ADR-0080 (`d24ccda7`), ADR-0079 (`90ec97ed`).

**Rule-14 note (model).** Gate 0 and Gate 1 (revisions 1 and 1.1) ran on **Sonnet 5.5** (`claude-sonnet-5-5`; Gate Model Policy rules 10, 11 and 13; Gate 0's recorded dependency analysis, "no escalation"); the blind Gate 2 attempt 1 ran on **Sonnet** too, by Francesco's Q12 ("sì, Sonnet"), a recorded deviation from the `gate-architecture-review` agent's Opus default, as at R0539; the recording of the ratification ran on Sonnet 5.5. No fallback was observed. **Gate 3 is next, on Sonnet** (Q12), on branch `r0543-gate3`.

| attempt | revision reviewed | verdict | what changed in response |
|---|---|---|---|
| 1 (blind, Sonnet, 2026-10-13) | 1 (`1103f599`) | **PASS WITH CONDITIONS**, no BLOCKING (byte identity, the refusals, the frozen checks, row (7d) and the one-sided rule reproduced; C1-C6 and N1-N10; `docs/gate2_review_attempt1.md`); the reviewer recorded one `pkill -f` against its own scratch runner, nothing else affected | revision 1.1 (`a837e19d`, Sonnet): **C1** the stale-runner diagnosis corrected and made a question (A-Q2); **C2** an adverse picture or sound statement is a STOP with a finding; **C3** the false "fourteen mutants, each killed by CD2" corrected (three terms killed by CD1's text pin only); **C4** the deny-list hazard closed by rule CD7; **C5** R-FQ-BOARD: `max_step_cck` >= 57,885 (255 lines) as the first trigger's reading, printed per capture; **C6** V7's evidence completed (the 36/37 *State of the Art* Reference pair), H excludes the windows where S held real time, D11.3's bounds worded exactly, the Italian page renamed S1-S5, two A-Q1 items added; **N1-N10** applied as sentences. No second attempt required by the review. |

## Francesco's decisions

- **Gate 0's questions Q1-Q12, 2026-10-13:** *"R0543: Q1 sì, solo l'immagine vera, le tre varianti spente; Q2 a; Q3 sì; Q4 accetto; Q5 otto avvii e i due facoltativi; Q6 sì, con 99 e 1.000; Q7 no, basta il confronto delle righe di stato; Q8 C; Q9 c; Q10 ADR-0082; Q11 fuori; Q12 sì, Sonnet."* (`R0543_Cores_Default_Flip.md`, "Francesco's answers").
- **The ratification, 2026-10-13:** *"R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."*

## Ratification

Ratified by Francesco on **2026-10-13** with the words **"R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."** (as received), on revision 1.1 (commit `a837e19d`), through the Italian page `docs/a_q1_domande.md`. They ratify:

- **S1 = (a): V8 caps the result at tier 2** (a worse output counter is never tier 1; reported with the windows, not a stop). Option (b) is not taken.
- **S2 = A-Q2 (b) restricted:** the mutation runners of R0535 (`mutate_smp.sh`), R0536 (`mutate_smp_bar.sh`) and R0539 (`mutate_flip.sh`) are revived where they live (baseline copies plus the anchor updates the runs report stale, each annotated, the previous text kept; no mutant dropped silently); R0537's `mutate_lprof.sh` is retired by a header annotation (its subject, E-LPROF, was deleted at R0541). A runner that cannot be repaired by anchor updates alone falls back to option (a): its B11, B12, F3 and R8 mutants re-included by name in R0543's own runner. Amends rows 23 and 24 apply at Gate 3; R-MUT-RUNNERS-STALE closes at the freeze.
- **S3 = yes:** the third layer in `tests/r0542_frozen_view.py`, B12's pin moved (previous value annotated) and the comment-only annotation of F3's header in `tests/check_smp_flip.sh`.
- **S4:** the second optional diskette is `MonkIsla_orig.adf`.
- **S5:** the rest of A-Q1 ((i)-(iv), (vi)-(ix), (xi)-(xxi)), every item, ratified as a block; none struck.

**It is a ratification of the text, not of any code or measurement.** The computed default, the declared-hunk third layer, the moved pin, the `.bss` rule, row (7d), `check_cores_default.sh`, the identity scripts, the runners, the rule script with its second reader and the run sheet are Gate 3's; the benchmark sitting is Francesco's alone; the merge waits for the sitting (tier 1, or tier 2 accepted by him) and for his statement on picture and sound.

**Where it was applied** (local, not committed, not pushed, not tagged, at the time of writing): `docs/adr/0082-cores-default-flip.md` (created: Status, "Ratification", the answers resolved inline, "Considered, not chosen"); `docs/adr_0082.md` (banner); the **amendments** in `docs/adr/0079-*` (D11), `0080-*` (D2.4) and `0081-*` (D6.1, D6.4, D16, D17.7) and the **annotations** in `docs/adr/0079-*` (D2.11), `0080-*` (D1.4, D2.1, D2.5), `0081-*` (D6.4, D15.4, A1.D18.4), `0078-*` (D1.3-D1.5, D2.1, D6) and `0072-*` (D9); this file; the Release Document; the ledger row and register rows of `COMPONENTS_ON_CORES_MILESTONE_STATE.md`. **Not done, by design:** `src/`, `include/`, `tests/`, `tools/`, the root `CMakeLists.txt`, `reference/`, the Manifest, the Roadmap (Amends rows 14-24 are Gate 3's; row 21's `NEXT_BENCH_SITTING.md` and `CLAUDE.md` item 1 are the freeze's).
