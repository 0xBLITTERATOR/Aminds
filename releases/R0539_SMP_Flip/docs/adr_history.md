# ADR-0078 - Gate 2 history and the ratification

The release-local draft is `docs/adr_0078.md` (revision 2, commit `aa473ed1`; revision 1 at `98fad7aa`). `docs/adr/0078-substrate-in-shipped-images.md` was created at the ratification (2026-10-10) together with the annotations of "Amends / Annotates"; the draft is history (banner added). Precedents: `releases/R0538_Go_No_Go/docs/adr_history.md`, `releases/R0537_Line_Profile/docs/adr_history.md`.

**Rule-14 note (model).** Gate 0, Gate 1 (revisions 1 and 2), the blind Gate 2, the recording of the ratification and Gate 3 run on **Sonnet 5.5** (`claude-sonnet-5-5`; Gate Model Policy rules 10, 11 and 13; Gate 0's recorded dependency analysis, "no escalation"; Francesco's choice of Sonnet for Gates 1-5). The blind Gate 2 reviewer also ran on Sonnet, a recorded deviation from the `gate-architecture-review` agent's Opus default, at the invoking session's instruction. No fallback was observed.

| attempt | revision reviewed | verdict | what changed in response |
|---|---|---|---|
| 1 (blind, Sonnet 5.5, 2026-10-10) | 1 (`98fad7aa`) | **PASS WITH CONDITIONS** - no BLOCKING; conditions C1-C8 and notes N1-N12 (`docs/gate2_review.md`) | revision 2 (`aa473ed1`, Sonnet): C1 block criterion for the heaviest phase (options (b)/(c) offered); C2 stop vs repeat and both silent-hang signatures; C3 the scan cannot pass vacuously; C4 numeric-range mutants; C5 the runners copy the declared directory; C6 `CPTR_EL3` reset 0x400 and the graded chain; C7 five unlisted additions (ix)-(xii) and the plain statement about the 2 % line; C8 where Gate 3 lives; N1-N12 (the revision log of the draft) |

No second blind attempt was asked for; revision 2 was put to Francesco as the text he ratifies directly (A-Q1, Italian version `docs/a_q1_domande.md`).

## Francesco's decisions

- **Gate 0's questions Q1-Q9, 2026-10-10:** *"R0539: Q1 sì, Q2 sì, Q3 B, Q4 sì, Q5 sì, Q6 ADR-0078, Q7 sì, Q8 sì, Q9 no"* (`R0539_SMP_Flip.md`, "Francesco's answers").
- **The ratification, 2026-10-10:** *"A-Q1: sì; C1 a; C8 ramo"*.

## Ratification

Ratified by Francesco on **2026-10-10** with the words **"A-Q1: sì; C1 a; C8 ramo"** (revision 2, commit `aa473ed1`). They ratify **D1-D8** of ADR-0078 as written, **including the twelve points the draft added to his answers**, (i)-(xii) of A-Q1, none struck; **C1 (A-Q1 (xiii)) = option (a)**, the five-window blocks beside the median (options (b) and (c) not taken); **C8 (A-Q1 (xiv)) = the branch**: Gate 3 on a pushed `r0539-gate3`, merged to `main` after the tier is read (tier 1) or Francesco decides (tier 2).

**It is a ratification of the text, not of the benchmark's outcome.** R-SMP-FLIP closes only at the freeze, on tier 1 or on a tier 2 he accepts, after his sitting.

**Where it was applied** (local, not committed, not pushed, not tagged, at the time of writing): `docs/adr/0078-substrate-in-shipped-images.md` (created: Status, Questions answered with the unchosen options under "Considered, not chosen", Consequences C8, Amends preface); `docs/adr_0078.md` (banner); the annotations in `docs/adr/0074-*` (D1.1, D1.3, D1.4, D1.5, D5.4, D5.5, D8.3, D10, D11; register rows R-SMP-FP0, R-SMP-FLIP, R-SMP-COMMENTS, R-PROBE-FRAGMENT, R-SMP-DDI0487, R-SMP-ASYNC), `docs/adr/0057-*` (D6.0), `docs/adr/0008-*` (Amends 1 and 2), `docs/adr/0075-*` (D1.4), `docs/adr/0076-*` (D1.4), `docs/adr/0077-*` (D5, GO) and `releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md` (frozen, annotated in place); the Gates table and a section of `R0539_SMP_Flip.md`; the ledger row, the register rows in place and the new section of `SMP_SUBSTRATE_MILESTONE_STATE.md`. **Not done, by design (Gate 3's, on the branch):** `src/`, `include/`, `tests/`, `tools/`, the root `CMakeLists.txt`, the amended assertions (Amends rows 13-16), the three comments' rewording, the run sheet. `CLAUDE.md` item 1 does not state R0539's status and was not edited. The Roadmap is named, not edited.

**Checks at the ratification:** `docs/sources/verify_quotes.sh` 54 checks, "ALL QUOTATIONS PRESENT"; `verify_quotes_gate1.sh` 16 checks, "ALL QUOTATIONS PRESENT (16)"; `tests/verify_repository.sh` passes; no tool under `tools/` or `tests/` reads `docs/adr` annotations (no ADR index or ratification-phrase checker exists).
