# R0589 - Unpaced Capacity (clause K of State of the Art: the unpaced image)

**Status (2026-12-14): FROZEN (Gate 5), his "a: congela e unisci (Recommended)" and NO-FLIP kept by his D2 "a: tienilo (Recommended)"; the freeze record is `docs/gate5_freeze.txt`.** ADR-0095 revision 2 RATIFIED 2026-12-14 and FROZEN;
Gates 3 and 4 passed (`docs/gate3_record.txt`, `docs/gate4_record.txt`). Branch `r0589-gate0` from main `2c89f06c`. The unpaced image is an instrument, never shipped; the shipped image is unchanged. The text below is the Gate 0-1 record as written.

**Milestone.** *State of the Art* (`STATE_OF_THE_ART_MILESTONE_STATE.md`), ledger row R0589 "the unpaced tool (clause K)". Opened on his R0588 answers of 2026-12-14, verbatim
(`docs/gate0/risposte.txt`): Q3 *"a: sì, R0589 dopo la seduta (Recommended)"* - *"Solo la macchina consegnata, misurata a 1,8 GHz, con la frequenza scritta accanto ai numeri. È ciò che chiede la Roadmap."*;
Q4 *"a: Opus per il meccanismo nuovo (Recommended)"* - *"R0588 tutto Sonnet. R0589 (lo strumento senza freno): revisione indipendente del progetto e implementazione su Opus; Gate 0, 1, 4 e 5 su Sonnet."*

## Model

- **In force at Gates 0-1: Sonnet 5.5** (`claude-sonnet-5-5`, stated by the session; `.claude/settings.json` carries no model key). Commits carry the trailer the brief gave ("Claude Opus 5.5"), which
  names the brief's family, not the model that ran.
- **Escalation decided once (rule 13): Gate 2 blind and Gate 3 on Opus** (his Q4 a; a new HAL mechanism at the governor, Manifest 6.3). Gates 4 and 5 on Sonnet.

## Scope (the proposal, `docs/gate1/adr_draft.txt`, `specs/unpaced_capacity.md`)

A build option `AMINDS_UNPACED` (OFF by default, in no shipped image, refused with every research image) that makes the governor's busy-wait (`src/hal/rpi4/main.c:1714-1732`) run its body
once and leave, so the shipped machine runs as fast as it can; a reader that turns the status line's existing `ratio` and `pmu cyc` into the capacity above real time for *State of the Art*,
*Capricorn One* and *Workbench 1.3*, with the clock written beside the numbers; the guards that prove the shipped image is unchanged. **Out, named:** the Frozen Reference arm
(R-REF-IMG-SIZE), a hash stream or Oracle from the unpaced image, any machine change, any `config.txt` change, a bar on K (unless he sets one), the board sitting (R0590's).

## What Gate 0 found (`docs/gate0_research.txt`, every claim graded)

- The pacing is one test, `main.c:1730-1732`; the body before it (the audio drain) already runs once on a late field, so an unpaced field does exactly the work of a paced field that overran.
- Core 0 never waits for core 2 or for the audio ring; the ring drops and counts; at a machine faster than the display the dropped/repeated-field counters become capacity facts.
- **Determinism:** the wait is the last statement of the first call of the field hook between two steps; it changes when a step is called, not what it computes. **The board Oracle cannot be
  taken on the unpaced image:** the hash image is refused with the flip core and is paced by the 115,200-baud UART (R0588's H run ended DAMAGED at field 14,126); the evidence is the structure,
  the existing board Oracle rows on the same machine code, the build identity, and (his option) a twin witness of the status line's machine fields.
- **Unit:** the status window's `ratio` (integer percent of machine seconds per wall second, per 5 machine seconds); no new token. **Clock witness:** `pmu cyc` normalised by the ratio
  (`CLOCK = cyc * ratio / 500`), not the F reader's absolute `cyc >= 8.25e9`, which holds only at ratio 100 (a trap found: reusing it would refuse every unpaced capture).
- **In an unpaced run the lead is positive and grows** (the machine is ahead of the wall clock), so the F reader's LATE and lead rules do not apply; each reader refuses the other's banner.
- **Guards** (the R0562/R0576/R0587 chain, one more link): not a deny term of any computed default, a refusal list, the banner token `unpaced=on` and a boot line, a pinned declared layer, the CD7
  exemption, a standing structure check with mutants, byte identity of every other image with the option OFF, the objdump proof that the ON image has no deadline compare, a delivery guard on the
  shipped kernel.
- **Limits stated:** the unpaced binary's layout is not the shipped one's (R0460's 6.3 % lottery, not cancelled); near ratio 1.0 the integer percent is coarse; the run's audio is invalid.
- **Number:** ADR-0095 is the next free (no ref carries a higher one); R0589 is the next free release id.

## Gate 2 (blind): what the reviewer is given and asked

**Given:** `docs/gate1/adr_draft.txt`, `specs/unpaced_capacity.md`, the Manifest v2.2 (4.4, 6.3, 7.2, 17.2, 17.3), the source tree at main `2c89f06c`, `CLAUDE.md`, the ADRs named in the
draft (0079 A-Q3, 0083 D1.8, 0085 A4, 0078, 0089 D2.2). **Not given:** `docs/gate0_research.txt` and the questions draft (the conclusions are what is being reviewed). **Asked, at least:** (1) re-derive from
code that the wait is the only wall-clock dependence of the machine's step and that nothing else in the Kickstart image waits for it (every HAL unit, not main.c and guest.c alone);
(2) does the removal leave scanline determinism (4.4) and the hash stream untouched, and is the refusal of a board Oracle on this image sound; (3) is D6's chain sufficient to keep the option out
of the shipped image, and can the byte-identity proof be fooled by LTO layout or the image name; (4) is the unit and the clock witness right (the window length, the normalisation, the lead's
sign) and what would a wrong reading look like; (5) what can wedge when core 0 outruns the pace (flip core watch, audio DMA, USB core, PMU wraps, the status UART); (6) the draft's declared
unknowns. A verdict PASS, PASS WITH CHANGES or FAIL with blocking findings numbered; applied by a Sonnet session or Opus as the protocol says; repeated up to three attempts as ADR-0089.

## What is missing (said once)

Nothing was built or run (no unpaced figure exists, none is estimated). The status tokens' determinism between a paced and an unpaced capture is a premise of the optional twin witness and is not
established. The wording of the layout-lottery sentence is a proposal. The wall-clock readers outside `main.c` and `guest.c` were not exhaustively checked. His answers to
`docs/gate1/domande_draft.txt` (a bar on K, what is removed, the unit, the sitting rows) are not asked yet.

## Files

`docs/gate0/risposte.txt` (his inherited answers, verbatim) - `docs/gate0_research.txt` - `docs/gate1/adr_draft.txt` - `docs/gate1/domande_draft.txt` (Italian) - `specs/unpaced_capacity.md`.

## Corrected after Gate 2 (2026-12-14; the sections above are kept as written, F18)

The blind review (`docs/gate2/review.txt`, Opus 5.5, PASS WITH CHANGES) found these statements above wrong or incomplete; the ADR (revision 2) and the specification (revision 2) carry the corrections:
- "**Determinism:** the wait ... changes when a step is called" holds, but "the wait is the only wall-clock dependence" did not: the cores schedule's deadline hook reads CNTPCT inside `am_machine_step` (board_cores.c:24-46; am_bus.c:2238, :2255, :2269); its only effect is a FATAL halt plus hash-excluded instrument words. And "no input" is a precondition (events reach the machine at the first boundary after core 0 polls them in every board image) (F1, F3).
- "**On the same machine code**" (the existing Oracle rows): they prove the machine SOURCE under the flip-off H configuration; under -flto the ON binary is a different binary (F3).
- "**Clock:** ... CLOCK = cyc * ratio / 500" stands, with an error bound under 0.8 % that is now printed; the "clock-free cost" and the 1.7 GHz floor are replaced (1.65 GHz; the cost dropped) (F9).
- "**Guards:** a refusal list" is now ONE closed-world refusal plus a name rule; the macro is `AM_CORES_UNPACED`; the images are built at R0590's commit; the delivery guard is a standing constraint (F2, F5, F6, F7).
- "What is missing": the wall-clock readers outside `main.c` and `guest.c` WERE checked by Gate 2 (all HAL units; review section 2).
