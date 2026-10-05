# ADR-0071 — Gate 2 history (moved out of the ratified text)

The ratified text is `docs/adr/0071-disk-swap-in-amiga-time.md`. This file keeps what the clean ADR does not carry: the review attempts and their dispositions, the model in force and the ratification. Written 2026-10-04 at ratification.

## Model in force and a recorded deviation

Gate Model Policy (decided once at Gate 0): **Sonnet for every Gate**, no escalation. **Rule-14 deviation (C12):** Gate 2 attempt 1 ran on **Opus** (`claude-opus-5-5`, effort high), by the orchestrator's escalation and not by Gate 0's decision; reason: a numbered ADR that changes what the guest observes at a HAL boundary (Manifest §6.3). The review found no machine change and no change in the meaning of a guest-visible state, so Gate 0's re-decision trigger did not fire: **Gate 3 stays Sonnet**.

## Attempt 1 — blind, Opus, PASS WITH CONDITIONS (C1–C12)

Reviewer: the `gate-architecture-review` subagent, blind, against the draft at `f01d4370`. Recorded verbatim in `docs/gate2_blind_review_1.md`, with each condition's disposition. The conditions, in one line each (the dispositions are in that file):

| # | condition | where it landed |
|---|---|---|
| C1 | Context 9 reworded to what A2 says; A2 `:969`/`:1095` annotated (the number 0071 reused) | ADR Context 9, Amends 13–14 |
| C2 | R10 (n) reconciled with the driver's prints | spec §4.2, mutant S26 |
| C3 | interval accessor (eighth function) printed instead of the macro | spec §2.4, §3; ADR D10, D11 |
| C4 | second floor (longest DSKLEN write, 25.91 PAL fields) derived and tested; "always contains a poll" limited to the idle guest | ADR D2(b), spec §2.2, T-U, T-X (4) |
| C5 | the write that runs across the insert disclosed and characterised | ADR D8, T-X (5), R-SW-INSERT-WRITE |
| C6 | T-ROM idle-phase sweep added; the burst sweep's premise corrected | spec §6 |
| C7 | R0525's frozen `ks_disk_swap` pinned in R0525's own `ref/`, header note, assertion file unchanged | spec §6, ADR Consequences |
| C8 | `AMINDS_DISK_IMAGE=wbtest.adf` pinned; step 6's return gesture and attribution | spec §7.8, §8 |
| C9 | burst instruction on the sitting sheet | spec §8, Gate 4 run sheet |
| C10 | edition caveat; Q1 wording; register alignment; I-DM4 named | ADR, release document |
| C11 | `SHA256SUMS` self-line | Gate 0 scratch |
| C12 | rule-14 record of this Gate's model | R0529 documents |

Also N1 (printing the bus's own field count), applied as a considered-and-rejected alternative.

## Revision 2

The draft was revised the same day (revision 1 is `f01d4370`; revision 2 is `9887cb78`) applying C1–C12. No second review was run: the review's own verdict was that no finding changed the design.

## Ratification

2026-10-04, Francesco: **"ratifico ADR-0071, 1 sì, 2 sì, 3 sì, 4 sì"**.

- Q1 yes: A alone (the drive left empty), no motor interlock; R-SW-LOSS stays a register row with Francesco as owner.
- Q2 yes: N = 100 fields (2.0 s), convention C-SW1, above the 26-field floor.
- Q3 yes: a gesture during the interval is refused with a message, not queued.
- Q4 yes: the sitting ends with the immediate-swap step on the sacrificial copies.

Applied the same day: the draft moved to `docs/adr/0071-disk-swap-in-amiga-time.md` with the history removed; the fourteen sentences of its Amends annotated inline in ADR-0068, ADR-0059, ADR-0061 and ADR-0070; the release document's Gates row 2 set to RATIFIED and row 3 to running.

## Erratum E1 (2026-10-05)

R0529's Gate 3 found, in T-DIFF-Z, one difference outside the intended list: after a load that succeeded, the governor is re-anchored (D3 (6)) also when the later insert is refused, where R0525's frozen text returned before its re-anchor. Francesco approved the correction on 2026-10-05 ("Approvo", answering whether to add it as a fifth intended difference by an erratum). It is recorded as **Erratum E1 to ADR-0071** (a note after the status block; register E-0071-1); no decision changes. The specification's T-DIFF-Z section and the test follow it.
