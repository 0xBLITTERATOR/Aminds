# ADR-0081 - Gate 2 history and the ratification

The release-local draft is `docs/adr_0081.md` (revision 2.1, commit `9247425b`; revision 2 at `fa8e7893`; revision 1 at `ffc72de9`). `docs/adr/0081-denise-replay-on-core-1-board-instruments.md` was created at the ratification (2026-10-12) together with the amendments and annotations of "Amends / Annotates"; the draft is history (banner added). Precedents: `releases/R0541_Denise_Core1/docs/adr_history.md`, `releases/R0540_Cores_Allocation/docs/adr_history.md`.

**Rule-14 note (model).** Gate 0 and Gate 1 (revisions 1, 2 and 2.1) ran on **Sonnet 5.5** (`claude-sonnet-5-5`; Gate Model Policy rules 10, 11 and 13); Gate 2 attempts 1 and 2 ran on **Opus**, by Gate 0's recorded escalation decision (Gates 2 and 3 on Opus) and Francesco's "Q6 Opus"; the recording of the ratification ran on Sonnet 5.5. No fallback was observed. **Gate 3 is next, Part A, on Opus, on branch `r0542-gate3`.**

| attempt | revision reviewed | verdict | what changed in response |
|---|---|---|---|
| 1 (blind, Opus, 2026-10-12) | 1 (`ffc72de9`) | **FAIL** on B1 (the H/W/K observation wiring broke frozen R18 (a)-(c) and R16 (g) (ii), which the ADR said stood; the project had once taken an equivalent amendment to Francesco, who refused it: R0532 Q2b, ADR-0072 Q2b); C1-C8 and 14 notes (`docs/gate2_review_attempt1.md`) | revision 2 (`fa8e7893`, Sonnet): B1 the wiring redesigned and its pins run in a scratch tree (D17; the frame hash inside `fb_on_line`, the `cores:` block printed by the stage; A-Q2 for Francesco naming the Q2b precedent); C1 the K cell's seqlock (D9); C2 the taint at the interval's end (D10.6); C3 A-Q3 (`fqw` and `wws`); C4 the `[CH]` pooled histogram; C5 clamps on `pend`/`lag`; C6 `always_inline` helpers; C7 amend vs annotate, the counted-interval reading; C8 the host `[BF]` end-to-end test; 14 notes |
| 2 (blind, Opus, 2026-10-12) | 2 (`fa8e7893`) | **PASS WITH CONDITIONS**; no BLOCKING; B1 closed in design (the committed check passes; the ON view shows exactly R18's three plus an unrun R17 (e) (2)); C1's seqlock proved on ARMv8 (DDI 0487 B2.3.7, B2.3.9); CA-CD, CE (i)-(iii), eleven notes (`docs/gate2_review_attempt2.md`) | revision 2.1 (`9247425b`, Sonnet): CA the full row (17) run in the ON view (R18 (a) 11 paths at 22 sites, R18 (b) x2, R17 (e) (2) x2, R17's R0541 item), the wiring compiled for C, H, W, K; CB the HAL's read of `am_cores_t` listed as Amends row 32; CC A-Q2 rewritten honestly (an amendment of ADR-0072 D9's inventory, what Q2b refused); CD a drain-switch stall is the ratified `FATAL cores-stall ... site=switch`; CE `bh_flush`, the `cores:` guard and `AM_CORES_FORCE_WAIT`, the "indeterminate" bin; A-Q3 states its dependence on A-Q2; A-Q1 (i)-(lxxxvi); the Italian page `docs/a_q1_domande.md` |

## Francesco's decisions

- **Gate 0's questions Q1-Q6, 2026-10-12:** *"R0542: Q1 a, Q2 S-1, Q3 a, Q4 iv, Q5 a, Q6 Opus."* (`R0542_Denise_Core1_Board.md`, "Francesco's answers").
- **The ratification, 2026-10-12:** *"R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."*

## Ratification

Ratified by Francesco on **2026-10-12** with the words **"R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."** (as received), on revision 2.1 (commit `9247425b`), through the Italian page `docs/a_q1_domande.md`. They ratify:

- **A-Q1: every group, (i)-(lxxxvi), none struck**, including (lxv), (lxvi), (lxxxi), (lxxxii) (A-Q2 (a)) and (lxxix) (A-Q3 (c)).
- **A-Q2 = (a):** ADR-0072 D9's closed inventory is amended, for the cores images, by declaration instead of by text. Row (7c) of `tests/check_component_observation.sh` runs all of row (17) in the cores view and requires exactly D17.4's list (R18 (a): one finding of eleven paths at 22 sites; R18 (b): two; R17 (e) (2): two; plus R0541's R17 item); R16, R17 and R18 are not edited in their text. Amends rows 26 and 32 apply (row 32: ADR-0080 D4.2 amended for the single HAL read of `pub`). **Francesco accepted this knowingly as a change of the kind he refused at R0532 Q2b**, as the A-Q2 text put it: an amendment of ADR-0072 D9's inventory that lets the stage name more of the machine, plus an amendment of one sentence of ADR-0080 D4.2. Options (b), (c) and (d) are not taken.
- **A-Q3 = (c):** the forced-wait pair is valid only if `fqw > 0` and `wws > 0`. Options (a) and (b) are not taken.

**It is a ratification of the text, not of any code or measurement.** The mechanism, the edit of row (7c), the amended frozen assertions of D16, the checks, the images and the proofs are Gate 3's and Gate 4's; sittings (b) and (c) are Francesco's alone.

**Where it was applied** (local, not committed, not pushed, not tagged, at the time of writing): `docs/adr/0081-denise-replay-on-core-1-board-instruments.md` (created: Status, the answers resolved inline, "Considered, not chosen", the ratification section); `docs/adr_0081.md` (banner); the **amendments** in `docs/adr/0080-*` (D2.4, D4.2, D4.4, D12.1, D12.3, D15.1, D15.3), `0079-*` (D5.5), `0070-*` (D4) and `0072-*` (D9, by declaration); the **annotations** in `docs/adr/0080-*` (D3.1, D3.5, D5.4, D9, D10.3, D10.4, D14 four readings, D15.2, D15.4, D15.6), `0079-*` (D3 W2, W3, W4, W5, W9; D4; D5.2, D5.3, D5.4, D5.6; D11 (b)), `0074-*` (D8) and `0057-*` (D2, D6.0); the Gates table and a section of `R0542_Denise_Core1_Board.md`; the ledger row and the register rows of `COMPONENTS_ON_CORES_MILESTONE_STATE.md`; `CLAUDE.md` item 1 (it stated R0542 "at Gate 0"). **Not done, by design:** `src/`, `include/`, `tests/` (row (7c) included), `tools/`, `reference/`, the root `CMakeLists.txt`, the Manifest, the Roadmap.

# ADR-0081 Amendment A1 - history and the ratification

The release-local draft is `docs/adr_0081_A1.md` (revision 2, commit `050e3c67`; revision 1 at the branch's first A1 commit). `docs/adr/0081-denise-replay-on-core-1-board-instruments.md` carries the ratified text as its last section ("Amendment A1"), with the inline amendments and annotations of "A1 Amends / Annotates"; the draft is history (banner added, 2026-10-12). Precedents for the form: ADR-0023 A1 (R0530), ADR-0066 A1, ADR-0072 A1; Francesco's rule for clean ratified text (the history is here, not in the ADR).

**Rule-14 note (model).** The draft (revisions 1 and 2) ran on **Sonnet 5.5** (`claude-sonnet-5-5`, the amendment author's role); the blind Gate 2 ran on **Opus** (`gate-architecture-review`); the recording of the ratification ran on Sonnet 5.5. No fallback was observed. **A1's Gate 3 is next, on Opus** (`gate-new-mechanism-implementation`).

| attempt | revision reviewed | verdict | what changed in response |
|---|---|---|---|
| 1 (blind, Opus, 2026-10-12) | 1 | **PASS WITH CONDITIONS** (C1-C8, 13 notes, R-Q3-RETURN does not fire; `docs/gate2_review_A1_attempt1.md`) | revision 2 (`050e3c67`, Sonnet): **C1** the false claim that the hold removes the dependence on the core-0/core-1 ratio withdrawn, the fill condition stated, **the trigger lowered from 8 to 4**; **C2** the hold's HAL reads listed as Amends A1-15 and A1-16; **C3** no progress source without a timer exists without a machine change: put as A1-Q4, with A1-17 and A1-18; **C4** the Italian page says what the W pair does not prove and what R-FQ-BOARD is; **C5** one rule for "amends"/"annotates", 25 rows; **C6** A1-Q1 completed; **C7** the `_Static_assert` on `AM_DEN_DEPTH`; **C8** boot 3bis and D1-D3 recorded; A1-Q3 withdrawn |

## Francesco's decisions

- **Sitting (b), 2026-10-12:** *"R0542 seduta b: D1 a, D2 ripeti, D3 b."* (D3 (b) is the origin of A1.)
- **"R0542: seduta c prima della b: sì."** (sitting (c) before the new W pair.)
- **The ratification, 2026-10-12:** *"R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."*

## Ratification

Ratified by Francesco on **2026-10-12** with the words **"R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."** (as received), on revision 2 and the Italian page `docs/a1_domande.md`. They ratify:

- **A1-Q1: every group, (i)-(xxvii), none struck**, including (ii), (v), (viii), (ix), (xiii) (which fall only if A1-Q2 is (b)).
- **A1-Q2 = (a):** a working depth of 32 for the W image (`AM_DEN_DEPTH`, `_Static_assert` 2..256) and the hold before the existing delay (trigger: lag >= 4 with `pub` moved; ends at a full queue, 200 us with `pub` still, or 5 ms); banner token `cores-depth=32`. Options (b) (depth 32, no hold), (c) (256 and A-Q3 (c) changed) and (d) are not taken.
- **A1-Q3:** withdrawn.
- **A1-Q4 = (a):** a timer-bounded hold in the W test image only, a stated exception to "never by a timer"; Amends A1-17 and A1-18 apply; R-FW-HOLD opens. Options (b)-(e) are not taken.

**It is a ratification of the text, not of any code or measurement.** `AM_DEN_DEPTH`, the hold, the new W image, the tests and mutants, the two exporter builds and the run sheet are A1's Gate 3; the new W pair is Francesco's sitting alone.

**Where it was applied** (committed on branch `r0542-a1`, not pushed, not tagged): `docs/adr/0081-*` (the "Ratification of Amendment A1" section, revision-log row, Status line, inline notes at A1-1 to A1-5, A1-11, A1-16, A1-22, A1-23, the CS10 mark at D16, and the last section with the full text); **amendments** in `docs/adr/0080-*` (D4.1 A1-6, D4.2 A1-15, D6.2 A1-7, D9 A1-8 and A1-18, D11 Part 1 A1-18, checklist (5) A1-20, D14 A1-9) and `0079-*` (D2.4 and A-Q1 (xxii) A1-6, D2.6 (f) Part 1 A1-17 with (5) A1-20); **annotations** in `0080-*` (D4.6 A1-19, D10.3 A1-10), `0079-*` (BL-1 A1-21, D11 (b) A1-24) and `0081-*` (D13.3 A1-3, D13.4 A1-4, D14.6 A1-23, D17.4 A1-11); the specification's section 10 (ratified; pointer notes at 3.5, 4.1, 4.3, 4.6, 7, 9: A1-12); the register rows (A1-13, A1-14, and the opened R-FQ-BOARD, R-FW-HOLD, R-W-STEPS); `CLAUDE.md` item 1. **A1-25 (CS10)** is marked at ADR-0081 D16 and applied at Gate 3. **Not done, by design:** `src/`, `include/`, `tests/`, `tools/`, `reference/`, the root `CMakeLists.txt`, the Manifest, the Roadmap.

**Sitting (c)** (a fact recorded here for the record, not part of the ratification): Francesco ran it 2026-10-12 after "seduta c prima della b: sì"; PASS with the second reader agreeing; eight *Capricorn One* windows valid, `T_P` 77,609-80,625 <= 96,450; R-GNG-TRIPWIRE met.

## Gate 4, Gate 5 and the freeze (2026-10-13)

No ADR text changes. Sitting (b) read **PASS** (the H pair of 2026-10-12 and the new W pair of 2026-10-13, A1 image `869a9fe7`: `fqw` 69,114 and 69,061, 12,610 `[BF]` lines equal to the host) and sitting (c) read **PASS** (eight *Capricorn One* windows valid, `T_P` 77,609-80,625 <= 96,450, `throttled` 0, worst replay 0.052-0.077 ms), both readers each, re-read on copies and on a fresh clone (`docs/gate4_board_sittings.md`). R-GNG-TRIPWIRE is met and closed; R-Q3-RETURN did not fire; ADR-0080 Amends row 16 (the board's item (7)) is met: Delta needs no change. Firmware, his words as received: "Firmware R0542 b: lo stesso"; "Il fiemware è sempre lo stesso"; "Completata la seconda seduta con il kernel W. Ho usato picom e sempre lo stersso firmware."

Francesco, 2026-10-13, verbatim: **"R0542: unisci a main al congelamento e accendi i core di default"**. The first half is executed by the orchestrating session after the freeze commit: R0542 merges to `main` at its freeze (ADR-0081 D15). The second half is recorded and not executed in R0542: the default flip is its own release, **R0543** (precedent R0539), confirmed by him as a separate release ("R0543: sì, accensione come release separata."; modelled on R0539, with a short sitting of the shipped cores image C on the three titles including *Workbench 1.3* and a before/after measure); it re-reads R-FQ-BOARD and promotes the cores-view list under R-CORES-ONVIEW (the register rows say so), and the shipped cores image (C) has never been booted on the board. R0542 ships with `AMINDS_SMP_CORES` OFF by default.
