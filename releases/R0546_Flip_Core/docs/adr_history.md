# ADR-0084 - Gate 2 history and the ratification

The release-local draft is `docs/adr_0084.md` (revision 5; conditions A applied at `dddead98`, the confirmation read at `81ab743c`). `docs/adr/0084-flip-core.md` was created at the ratification (2026-10-15) together with the annotations and amendments of "Amends / Annotates" rows 1-14; the draft is history (banner added). Precedents for the form: ADR-0082 (`releases/R0543_Cores_Default_Flip/docs/adr_history.md`, commit `6c5b1c34`), ADR-0081 (`3240bd38`), ADR-0080 (`d24ccda7`), ADR-0079 (`90ec97ed`).

**Rule-14 note (model).** Gate 0 and Gate 1 (revisions 1-5) ran on **Sonnet 5.5** (`claude-sonnet-5-5`; Francesco's Q10: Gates 0, 1, 4 and 5 on Sonnet, Gates 2 and 3 on Opus, Concurrent Release Protocol rule 13, decided once at Gate 0); the five blind Gate 2 reviews ran on **Opus** (the `gate-architecture-review` default); the conditions A of attempt 5 were applied on Sonnet 5.5 and confirmed by an Opus read; the recording of the ratification ran on Sonnet 5.5. No fallback was observed. **Gate 3 part A is next, on Opus** (rule 13), on branch `r0546-gate3`.

## Revisions

| rev | commit | author model | what |
|---|---|---|---|
| 1 | `107155c8` | Sonnet | the first draft: a flip worker on core 2, F1-F9 |
| 2 | `830e0e0e` | Sonnet | attempt 1's B1-B3, C1-C13, N1-N12 |
| 3 | `eb7d6052` | Sonnet | attempt 2's B1-B2, C1-C10, N1-N15 (Phase A and Phase B, hold reply + 2P + 1 ms) |
| 4 | `df7884b9` | Sonnet | by subtraction, after attempt 3 and his F-1 (a), F-2 (b), F-3 (a): Phase B, O3, the refinement sitting removed; A-Q2 and A-Q3 withdrawn |
| 5 | `7aedb18e` | Sonnet | attempt 4's B1, C1-C6, N1-N12: D12 restored with seven deltas |
| 5 + conditions A | `dddead98` | Sonnet | attempt 5's C-A1 to C-A8, N1-N5; C-B1 to C-B7 carried by Gate 3 |
| 5 + confirmation | `81ab743c` | Opus | all conditions A confirmed except a C-A5 residue, fixed here; Italian page ready |

## Gate 2 attempts

| attempt | revision reviewed | verdict | commit | what changed in response |
|---|---|---|---|---|
| 1 (blind, Opus) | 1 | **FAIL**, back to Gate 1: B1 the hold makes four buffers behave as three, B2 cadence rules fail on jitter, B3 D11's table misreads the physics; C1-C13, N1-N12 | `17e97ae9` | revision 2 |
| 2 (blind, Opus) | 2 | **FAIL**: B1 sitting (a) cannot decide O2, B2 "H1 safe for any model" false; C1-C10, N1-N15 | `923f8588` | revision 3 |
| 3 (blind, Opus) | 3 | **FAIL**: the mechanism converged; B1 F2's latency check unpassable, B2 the exact latch locator; C1-C6 | `f0457fef` | his F-1 (a), F-2 (b), F-3 (a) (`a25eed96`), revision 4 |
| 4 (blind, Opus) | 4 | **FAIL** on one document defect, B1: revision 4 deleted D12 while 37 references remain; C1-C6, N1-N12 | `514ba957` | revision 5 |
| 5 (delta, Opus) | 5 | **PASS WITH CONDITIONS**, no BLOCKING, no new question; conditions A (C-A1 to C-A8), B (C-B1 to C-B7), N1-N5 | `b85363f9` | conditions A applied (`dddead98`), confirmation read (`81ab743c`) |

## Francesco's decisions

- **Gate 0's questions Q1-Q10, 2026-10-15:** *"R0546: Q1 a; Q2 a; Q3 a; Q4 una release; Q5 sì; Q6 sì, foto; Q7 a; Q8 a; Q9 sì; Q10 sì, ADR-0084, Opus."* (`R0546_Flip_Core.md`, "Francesco's answers").
- **After Gate 2 attempt 3, 2026-10-15:** *"R0546 F-1 a; F-2 b; F-3 a"*.
- **The ratification, 2026-10-15:** *"R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"*

## Ratification

Ratified by Francesco on **2026-10-15** with the words **"R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"** (as received), on revision 5 (conditions A applied, `dddead98`; `81ab743c`) through the Italian page `docs/a_q1_domande.md`. They ratify:

- **A-Q1 = yes to every group A-K, items (i)-(xl), none struck**, including (xl) Amends 12, which replaces ADR-0052 A1.1's start rule and the invariant `back_parity == last_flip_parity ^ 1` in the started mode - a rule he ratified at R0456.
- **A-Q4 = (b)**: the cadence is recorded, not judged (options (a) and (c) not chosen).
- **A-Q5 = (b)**: R0544's frozen files are untouched; the H identity is proved against the base `62c53946` byte for byte (option (a) not chosen).
- **A-Q6 = (b)**: hold of reply + 2P + 1 ms with five or six buffers (options (a) and (c) not chosen).

**It is a ratification of the text, not of any code, measurement or photograph.** The worker, its checker, the cells, the cut, the instrument, the two images, the run sheets and the numbers sitting (a) sets are Gate 3's; the sittings are his alone.

**Where it was applied** (the ratification commit): `docs/adr/0084-flip-core.md` (created); dated notes in `docs/adr/0052`, `0058`, `0059`, `0072`, `0074`, `0075`, `0079`, `0081`, `0082`, `0083`; `docs/adr_0084.md` (banner); this file; the Release Document; the ledger row and register rows of `COMPONENTS_ON_CORES_MILESTONE_STATE.md`; `CLAUDE.md` item 1; the pins of `docs/sources/verify_quotes.sh` and `verify_quotes_gate1.sh`. Frozen release test files are not edited; Gate 3 amends assertions where they live.

## Gates 4-5: sitting (b2) read and the freeze (2026-10-31, Opus 5.5)

**Gate 4.** Sitting (b2) (`docs/gate4_sitting_b2.md`) read **D12.4 row 10, PASS** by `flip_sitting_rule.py` and its Perl second reader, `lag_noticed: no`; his statement: tearing "sparito" on the three titles, picture and sound as usual, no stutter, firmware the same.

**Gate 5.** ADR-0084's Register disposes of the rows as written, so no ADR text is edited at the freeze: **R0510 / R0510-B** closes (a pass); **C-PRES-MIX** closes (the cut ships); R-VS-DORMANT stands for the closure audit; R-FLIP-LATENCY, R-FLIP-CADENCE, R-FLIP-POWER not fired; R-ACC-REPEAT and R-ORACLE-MINUTE executed by (b2). **D8.5 executed:** the diagnostic options removed (`f17adfc2`, the note of 2026-10-31), then the default of `AMINDS_FLIP_CORE` and `AMINDS_FLIP_CUT` computed ON for the shipped image (`90bf0479`), the fourth layer re-cut and its pin moved, D16's assertions and D16.3's identity rows amended where they live; the freeze's proofs (ADR-0082 D11.4's form) in `docs/gate5_freeze.md`.

**Where it was applied** (committed on `r0546-gate3`, merged to `main` at the freeze by D8.5): `src/hal/rpi4/CMakeLists.txt` and the sources of `f17adfc2`; `tests/` and the release folders of R0542, R0543 and R0546 named in `docs/gate5_freeze.md` section 4; the root `CMakeLists.txt`; the Release Document; this file. On `main` after the merge: the state file's ledger row and register, `CLAUDE.md` item 1, `NEXT_BENCH_SITTING.md`.

