# R0527 — Independent Components: Paula's output, the audit and its back-edges

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy default). **Gate 0 opened and done 2026-10-06.** Research only: no `src/`, `include/`, `tools/`, `tests/`, ADR, Manifest or Roadmap edit; `reference/` and `golden/` untouched; nothing committed; logs in `logs/r0527_*`. Tree: HEAD `95ea40c8`; `src/`, `include/`, `tools/`, `tests/`, `golden/`, `reference/` are R0530's `3ebcf283`. Release number R0527 as the milestone plan gave it (R0523 rank 4). Full evidence, with every sweep and its disposition: `docs/gate0_research.md` (cited **S1–S12**); scratch experiments in `docs/gate0_scratch/` (**X1** instrumentation of the three titles, **X2** open prefix against closed records, **X3** the idle shortcut removed, **X4** Paula-blind, **X5** the reset storm, **X6** the list's tail poisoned).

## Result

1. **R0527 is the small outcome R0523 called (b), and it is confirmed.** Francesco decided R0523's Q2 on 2026-10-06 ("Sì spostiamo in Components in Core"): ADR-0067 D3 (b)'s open-record read passes on one core, closed records go to *Components on Cores*. No schedule changes; **no `src/`, `include/` or `tools/` line is proposed**; no sample, row or barrier moves.
2. **Paula's component passes L1 (S1).** `am_paula_process` reads only her own state, the six members `serial, pa_n, pa, closed, frame, vpos` of a `const` record, and two values by value; she reads nothing of the bus and nothing of Denise's part of the record. `check_component_observation.sh` row (8) PASSes at HEAD (R1, R2, R3, R6, R7, R12; 17/17 rows, `logs/r0527_check_observation_head.log`). Paula conforms to R12 (three named writers, the pass `const`).
3. **The audit's second half, the schedule, is how almost every sample is made (S4):** 69 % (*State of the Art*), 96 % (*Capricorn One*) and 99.6 % (*Workbench 1.3*) of the acceptance set's samples are produced from an **open** record. The ratified equivalence was therefore made falsifiable, on all three titles at full length, before anything is written (S5): **X2** the stamped sample stream of the open-prefix schedule equals the closed-records-only schedule's at every 2^20-sample checkpoint over 94.7–96.2 % of each title's stream; **X3** removing the idle shortcut (43×, 6×, 6× more calls) changes nothing; **X4** with Paula's arithmetic removed the chain of all barrier hashes (3.99 M, 3.74 M, 1.87 M) and every F line but the audio hash are identical to HEAD's — **no value Paula computes is read by the bus process**.
4. **The back-edges are not what the ADR says, and the form is Denise's (S2, S3).** ADR-0067 Context fact 2 and D3 (b)'s third premise say Paula "publishes nothing back" (`0067:22-23`, `:144-146`). The bus and the machine in fact read four of her words: the **overflow flag at six sites**, **`cursor.serial` at six**, `cursor.entry` and **`samples_produced`** (the idle shortcut, the free-slot count, the delivery loop). R0523's F5 listed part of them (S2 corrects it). All are guards that **fail a step, never change a value** (a latched capacity flag whose depth theorem holds with half the ring unused — most ever pending 4 of 8, X1 —, monotonic counters, the slot-return predicate ADR-0066 A1.D3 already states and R14 (b) pins); Paula reads nothing of the bus. They fit the form Francesco ratified for Denise ("b sì"), with one difference in count (six flag reads against Denise's one) that is **recorded and pinned, not reduced** (a reduction changes where the error path returns inside the closing clock and retargets R0519's frozen ring tests, for a path no title reaches).
5. **An amendment, not a new ADR (S3):** **Amendment A1 to ADR-0067**, annotated inline in its Context, D3 (b), D4 and Residuals: restates fact 2 exactly (what is true: no value she computes is read by the bus process's state transitions; what the bus reads is the sample, a latched flag and monotonic counters), lists the complete read set in four classes, records A-0067-AUDIT as decided, restates R-PA3, re-homes R-PA1. Plus **R15** in `check_component_observation.sh` row (8) pinning the call sites of `am_paula_process`, the reads of her words by function, and the record members her unit reads. It goes to a blind Gate 2 and to Francesco's ratification of **the form** (not an audit pass, as R0526's Decision (b)). **R0523's prediction for (b) — Sonnet — is kept: no escalation of Gate 2 or 3** (below).
6. **R-PA3 re-derived (S6):** no Amiga bound exists for the number of machine resets between two barriers (a reset rewinds the clock, so no line ever accumulates; the one AHRM figure, 500 ms of KCLK low, node0179, is stated for keyboards *"except the Amiga 500"*). Every driver in the tree takes at most one per field boundary. **Run (X5): 64 resets between two lines run; the 65th returns `AM_ERROR_CAPACITY` from `am_machine_line`, then every later call does too — terminal for the line until `am_line_attach`, not for the machine.** The 128 stays a chosen bound with its formula (2 × 64), failure mode stated, OPEN with a restated trigger.
7. **O-AUDIO-DMA: register, do not expose (S7).** The Reference half of its trigger is available (its callback fires at the tap clock and the accessor is public), the new machine's is not: the sink is mix-only by ADR-0046 D1, so exposing the channels needs a new HAL interface or an instrument accessor, a golden change (a column on 30,800 lines, or three side files) and its own release (§28.3). The mix is already exact at ε = 0 per field; channels would add detection of errors that cancel in the mix or hide in a muted channel. **Recommended: register. Question B.**
8. **R-PA1 confirmed moved to *Components on Cores* with the closed-records schedule (S8):** no consumer of samples by stamp exists in `src/` or `tools/` (only a test reads two stamps); its trigger fires on neither A-0067-AUDIT's closed-records outcome (not the outcome) nor, until that milestone, C-0067-CORES's second option.
9. **R-IC-ORACLE, Paula's part, decided here (his to reverse):** her samples are **not** folded into the barrier hash — they are already compared at ε = 0 per field; a digest moves every barrier hash (a baseline move, §36.2) (S8).
10. **No board image is rebuilt, no sitting is owed (S10).** The board code is byte-identical to R0530's; the Oracle on the host is Gate 4.

## What this release will do

1. **Amendment A1 to ADR-0067** (Gate 1), annotated in ADR-0067's Context (fact 2), D3 (b), D4 (R-PA3) and Residuals, with the read set, its four classes (S2.1), the form, A-0067-AUDIT's disposition and the cores' carry (C-0067-CORES, R-PA6). Every citation of it checked against the tree by script.
2. **R15** in `tests/check_component_observation.sh` row (8), with a mutation runner in this release's `tests/host/` (a sixth caller of `am_paula_process`, a reader of `cursor.entry` outside the list, a `rec->` member beyond the six, a new `ring_overflow` site: each must fail).
3. **This release's own `tests/host/`:** T-OPEN-EQ (X2), T-IDLE (X3), T-BLIND (X4) with its control, T-TAIL (X6) as scripts building scratch trees with `releases/R0526_Denise_Record/tests/host/build_tree.sh` (included, not copied), each against the baseline. Nothing is appended to another release's file.
4. **The register** (below) and the milestone state file, at the freeze.

**Not in this release (Smallest Correct Change):** any change in `src/`; the reduction of the six flag reads; the cores' schedule, depth and barrier-defined reads (C-0067-CORES, R-PA6, *Components on Cores*); the channels' exposure to the Oracle (O-AUDIO-DMA); an output digest in the hash; a recovery path for a terminal capacity failure (R-DN-FLAG, the milestone's).

## The evidence plan

| | what | where |
|---|---|---|
| **Oracle** | R0517's `acceptance.sh`: frames and progress at ε = 0, audio hash and sample count per F line equal to golden, two runs identical at every barrier, on the three titles | Gate 4 |
| **Build-to-build identity** | `git diff --stat 3ebcf283 HEAD -- src include tools` empty, and the committed tree's exporter `--rows`/`--barriers` `cmp`-equal to `build-r0530/refexport_new` | Gate 4 |
| **T-OPEN-EQ / T-IDLE / T-BLIND / T-TAIL** | S5: stamped stream, host against deferred, common prefixes; the idle shortcut off; the stage removed (control: the audio hash differs on *State of the Art* and *Capricorn One*; *Workbench 1.3*'s golden audio is silent, so it carries no control); the list's unwritten tail poisoned (control: poisoning the list's head ends the run) | Gate 3 |
| **Structure** | row (8)'s R15 and its mutants; R0524's Q1–Q17 and R0526's J01–J40 runners rerun; `verify` 0 `[FAIL]` | Gate 3–4 |
| **Cost** | host: none (no `src/` change); the check runs in 0.39 s today | Gate 4 |
| **Board** | no image rebuilt (the board code is byte-identical to `build-r0530-rpi4`, `build-r0530-bench-rpi4`); no sitting | — |

## The Gate Model Policy decision (rule 10: once, here)

**Sonnet for Gates 0–5; no escalation of Gate 2 or Gate 3.** No new machine or CPU state, no changed observation, no mechanism in code; the amendment restates and pins what is ratified or measured (S10). Gate 2 is still an independent **blind** review — the `gate-architecture-review` subagent on Sonnet 5.5 by the orchestrator's override of its Opus default (rule-14 note, as R0526 recorded) — and Francesco's ratification, since §6.3 makes a restated architectural statement his. **Recorded re-decision triggers** (rule 13; returned to Francesco, escalating that finding only): (i) the blind Gate 2 or Francesco finds the six flag reads to be a decision (the reduction to one site) — a code change on the error path and a retarget of frozen tests: Opus for Gate 3; (ii) any X2–X4/X6 divergence when they are re-run as tests — back to Gate 1, `gate-deep-investigation`; (iii) O-AUDIO-DMA answered *yes* — its own release.

## Gate 0's questions: one decided here, one carried to the ratification (2026-10-06, the orchestrator)

- **(B) the four channels exposed to the Oracle: decided — no, registered.**
  The mixed output is already compared exactly at ε = 0 on every title; the
  per-channel streams would move the golden format and every recorded
  audio hash for a comparison that catches nothing the mix misses on the
  acceptance set; O-AUDIO-DMA stays open with its trigger (the release that
  moves Paula to another core, where per-channel streams cross a core).
- **(A) the form of Paula's back-edges** goes to Francesco with the
  amendment to ADR-0067, the same reading he ratified for Denise (ADR-0066 A1,
  reading (b)).

## Gates

| gate | state |
|---|---|
| 0 | **DONE 2026-10-06** — the findings above; `docs/gate0_research.md` (S1–S12), `docs/gate0_scratch/` (X1–X6), logs `logs/r0527_*` |
| 1 | Amendment A1 to ADR-0067 and R15's specification, PROPOSED, with the citation check |
| 2 | independent **blind** Gate 2 (Sonnet by override), then Francesco's ratification of the form (Question A) |
| 3 | R15 and its runner, the four differentials as tests |
| 4 | the Oracle at ε = 0 on the three titles, `verify`, the identity of `src/` |
| 5 | freeze; register rows below; milestone state file |

## Register rows

| row | action here |
|---|---|
| **A-0067-AUDIT** | DECIDED (Francesco, 2026-10-06); recorded with its evidence (L1 row (8), L2 the ratified reading + X2–X4/X6, R15); **closes at the freeze**; residual: C-0067-CORES |
| **A-0067-BACKEDGE** (Paula) | closes at the freeze **by ratification of the form** (Question A), not by an audit pass; the cores' proof is *Components on Cores*' (as Denise's) |
| **R-IC-OBS-X** (c), Paula | restated, closed within R15's pins; (a), (d)–(i) untouched; (b) closed for Paula's unit (R12, S1.2) |
| **R-PA3** | restated (S6): chosen bound, formula 2 × 64, no Amiga bound (node0179 excludes the A500), failure terminal for the line until re-attach (run); stays **OPEN**, trigger: a driver taking more than one machine reset between two completed lines |
| **R-PA1** | owner **→ *Components on Cores*** at the freeze (S8); trigger: C-0067-CORES's second option; consumer check done: none in `src/`/`tools/` |
| **O-AUDIO-DMA** | restated (S7): two-part trigger (Reference half available, new machine's not); stays **OPEN** (Question B) |
| **R-IC-ORACLE**, Paula | decided: not folded; trigger: a board/host audio divergence from a sitting |
| **R-PA6** (new) | the bus's synchronous protocol reads (loop control, idle shortcut): owner *Components on Cores*, trigger C-0067-CORES's Gate 0 |
| **E-IC-CITE** | adds: `0067:533-535` → `0067:537-539` (state file R-PA1, ADR-0069 `:564`); R0523 F5's lines and `am_paula.h`'s path (S9); the ADRs stay as ratified |
| the rest | untouched |

## Questions (genuinely Francesco's; neither blocks Gate 1's drafting)

**Question A — Ratify the form of Paula's back-edges?** The audit you decided (R0523's Q2) was about Paula's reads of the line record. A second thing turned up: the **bus reads a few of Paula's words back** — an overflow flag (six places), two counters, her progress marker — and ADR-0067 says she "publishes nothing back", which is not what the code does. For Denise you ratified a form for the same thing ("b sì"): flags and counters that only fail a step and never change a row or a sample. R0527 proposes the same for Paula in a short Amendment A1 to ADR-0067, held by a structure check (R15); no code changes, no sample moves, and X4 shows that nothing she computes reaches the bus process. Ratifying accepts those reads as guards on one core; their safety across cores is *Components on Cores*' proof, not claimed. **Recommended: yes.** If you would rather reduce the six flag reads to one, as Denise's, it is a small code change on a path no title reaches and a retarget of R0519's frozen ring tests — say so and Gate 3's model is re-decided.

**Question B — O-AUDIO-DMA: expose the four channels to the Oracle?** Today the Oracle compares the **mixed** sound exactly, field by field. Comparing each channel separately would also catch an error that cancels in the mix or hides in a muted channel (*Workbench 1.3* is silent, so it would test nothing there). It needs an interface that does not exist (the sink is mix-only by ADR-0046), a change of the golden files (a column on 30,800 lines, or three side files) and its own release; R0527 does not touch the channel state machines. **Recommended: no — register it.** Only yours if you want the Oracle stronger for its own sake.

*Decided here, his to reverse, not asked:* Paula's samples are not folded into the barrier hash; R-PA3 stays a chosen bound; R-PA1 moves to *Components on Cores*.

## Limits and inferences

See `docs/gate0_research.md` S12. In short: the differentials are on three titles at full length and reach no capacity path, mid-line sink change or reset between steps; the idle shortcut's neutrality was read from code and then measured (X3); the A500's reset interval has no bound in the corpus (claimed as "none claimed", not "unbounded in hardware"); the cost of a Paula digest and of the channel exposure are estimates; R0523's Q2, decided by Francesco on 2026-10-06, is not re-opened.
