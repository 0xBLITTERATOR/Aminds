# R0528 — Independent Components: presentation

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy default). **Gate 0 opened 2026-10-06 and done 2026-10-06.** Research only: no `src/`, `include/`, `tools/`, `tests/`, ADR, Manifest or Roadmap edit; `reference/` and `golden/` untouched; nothing committed; the prototypes ran in scratch trees outside the repository; logs in `logs/r0528_*`. Tree: HEAD `f51af04c`; `src/`, `include/`, `tools/` are R0530's `3ebcf283` (the diff is empty). Release number R0528 as R0523's plan gave it (rank 5, the highest risk to the Oracle). Full evidence, with every sweep and its dispositions, in `docs/gate0_research.md` (cited **S0–S9**); the prototype patch, scripts and results in `docs/gate0_scratch/` (**X1–X8**).

## Result

1. **Presentation is two sinks called from three places inside the bus's clock** — `am_bus.c:1383, 1386, 1485` are the only invocations of `on_line`, `on_frame`, `on_sample` in `src/`, `include/` and `tools/` (S1.1). Neither sink file reads any machine state (S1.3); the board's only presentation read of the machine is `timing.lace`/`timing.lof` (`main.c:1252-1253`) plus the governor's clock read. What falls outside §17.3 (a)–(d) is the **mechanism** (F1), the **field parity travelling out of band** (F11) and the **pacing, flip and controller on the bus's thread** (F12) — and, separately, the driver's **instruments** (the LED, the status line) (S1.5, S4).
2. **A queue is unavoidable; Denise's two-slot ring cannot be it.** One step closes up to **229 lines** on *State of the Art*; in **26.7 % of that title's rows** the row waits behind another not yet consumed; *Capricorn One* and *Workbench 1.3* never exceed one (X1, S2). R0526 handed the sink's copy to this release (`0066:368`).
3. **The minimal design changes the *target* of the existing delivery points, not the points** (S3.1): the bus appends rows (colour copied, three flags) and samples to a **caller-owned presentation log**; a **drain** at the step boundary calls the sinks from the log, outside `enter_one_cck`. No Denise or Paula ring, record, hash or barrier moves; `check_bus_discipline.sh`'s pinned order stays 19/19.
4. **Prototype, the three titles at full length: manifests, rows, raw audio and the complete barrier files (groups) are byte-identical to HEAD** under three drain placements and with a 64-row log forced to drain inline 11,856 times (X2, X9 below); the HEAD exporter's F lines equal the golden's.
5. **The board's presented picture is identical flip by flip** with the detached wiring: the real `fb_on_line` over a host framebuffer, `gov_present_gated`'s rule, the field parity taken from the log — *State of the Art* 12,800 flips, *Capricorn One* 11,265 (LACE exercised), *Workbench 1.3* 6,000 (X4).
6. **Three register rows are decided by evidence.** **R-0069-STAMP closes**: a flag on the row of a line where a `RESET` executed reproduces the Reference at ε = 0 on a 14-byte test ROM (X5). **R-PA5 closes by contract** (no sink runs inside a step; a reset, attach or detach from a callback is refused). **C-0069-FLD is restated at presentation's layer**, reachable on the host by the same kind of ROM, where the Reference's and the new machine's F lines are identical across 25–40 case (a) fields (X6) — **his to accept** (Question 6).
7. **A new ADR is owed — ADR-0072**, not amendments (S6): it moves the sink call site (ADR-0044 D2, ADR-0046 D2), withdraws a ratified admission (ADR-0067 D3 (iv)), adds a published structure with a capacity and a failure policy, changes the sink headers' contracts and classifies a new class of reader.
8. **Two findings the plan did not foresee, both measured.** (i) A machine-owned log (+0.96 MB in `am_machine_t`) is **refused by the frozen tests' frame limit** — twelve test functions fail `-Werror=frame-larger-than=4500000`, the headroom being ~14 KB per machine (X8): the log is caller-owned. (ii) A **terminal capacity is wrong**: R0522's frozen synthetic ROM holds a **585-line step** (`board_method`, T3 run B), which overflowed a 512-row log; and HEAD's board has no such bound (the closed-record FIFO is retained only with a line attached). The policy is **inline drain on a full log** — output-identical, proved by a 64-row log on *State of the Art* — with the exception named and expiring at *Components on Cores* (a full log across cores is a wait, which §17.3 forbids).
9. **A board sitting is owed**, small (about 20 minutes, one capture), and batchable with R0530's pending write-then-reboot repeat (S7). Cost on the host 0–0.9 % inside the noise; on the board **[inferred]** 0.7–1.4 % to be measured against R-DN6, with a remedy ready.
10. **Six questions are Francesco's**, below; none blocks Gate 1.

## Positions for ADR-0072 (what Gate 1 drafts; each is a proposal until Gate 2 and his ratification)

- **P1 The hand-off.** A caller-owned `am_present_log_t` — rows (512 slots of the colour row, ≤ 1,824 B, with `serial`, `vpos`, `frame`, `units`, flags) and samples (4,096 by value) — attached by `am_machine_present_start`. Counters single-writer: the bus owns `row_w`, `smp_w`; the drain owns `row_r`, `smp_r`; **no rewind** (monotonic, SPSC-ready for *Components on Cores*; the rewinding policy gained nothing on the host, X3).
- **P2 The producer.** `am_bus_deliver_rows` and `am_bus_deliver_samples` stay at the hpos-0 hook, the step end, reset's end and the attach points, in the pinned order; with a log they append instead of calling a sink. `bus->display`/`bus->audio` remain the attached sinks; an unattached sink appends nothing (as HEAD delivers nothing). Rows carry no `code`/`sprites` (no sink reads them; the header says so).
- **P3 The drain.** `am_bus_present` calls the sinks in log order (samples, then rows, each row's `on_frame` after its `on_line`), at the end of every successful `am_machine_step`, the end of `am_machine_reset`, and the attach and detach of either sink. The exporter's field partition (the step boundary that follows the wrap, ADR-0067 fact 3) and the board's controller sample point (ADR-0056 A3.1) are those of HEAD (X2).
- **P4 The sink contract.** A sink callback runs outside any step; from inside it, `am_machine_reset`, attach, detach and `am_machine_step` return `AM_ERROR_INVALID_ARGUMENT` (extending the refusal `am_machine.c:182` already makes inside `on_sample`). **ADR-0067 D3 (iv)'s admitted reset from `on_frame` is withdrawn for machines with a log** (R-PA5 closes for them); the in-clock schedule keeps it (Question 3).
- **P5 The field hand-off.** The END_OF_FIELD row carries `lace`/`lof` as the flops stand after the wrap tick — the new field's, exactly what `gov_present_gated` reads (`main.c:1252-1253`); the HAL reads them from the log where it read the timing, `on_frame` keeping its one argument (ADR-0058 A2.D2's declined rework stays declined). The row's own parity is **not** read at its push (the last row of a field is pushed after `lof` flipped; S3.4).
- **P6 R-0069-STAMP.** `am_display_line_t` gains `flags`; bit 0 = a `RESET` instruction executed in the line, set by Denise's replay at the `RESET_INSTR` entry; the exporter stamps such a row `vpos` 0 (the Reference's); the board ignores it.
- **P7 Field work follows the sink's `on_frame`** (the END_OF_FIELD row), not the HAL's FIELD: in case (a) neither fires, so the flip, the pacing and the controller skip the same field the F line and the HAL steps skip. Restated, not closed (Question 6). Pacing, flip and the elastic controller stay on core 0 at that point; they are named as presentation's own host-time work (F12), the seam *Components on Cores* and R0510-B inherit.
- **P8 Capacity and the full log.** 512 rows, 4,096 samples (peaks measured 229 / 814 on the acceptance set; the project's own synthetic ROM reaches 585 lines). **A full log is drained inline** by the producer, counted (`inline_drains`), never failed, never dropped; the structural rule pins the one in-clock call as the named exception E-PRES-FULL, with a structural expiry at *Components on Cores* (R-PRES-FULL). Question 4.
- **P9 Instruments.** The LED and the status line (with `gen=` and `refused`) are **driver instruments**: read-only, at a step boundary, of a fixed list of words, output to the UART only, never an input to the machine, a hash or another process; a structural row (R18) pins "read-only and the list". E-STATUS-GEN and E-REFUSED become members of the list. A published pin log for the LED is *Components on Cores'* option. Question 2.
- **P10 The checks.** A row (17) in `check_component_observation.sh` for presentation: **R16** the three sink invocations only in `am_bus_present` and the one inline site; **R17** each log word has one writer; **R18** the instruments; **R14** amended (`am_bus_deliver_rows`: peek, push, release; the drain: `on_line`, `on_frame`); the bus's new words excluded from the hash by name. Mutation-tested as R0524–R0527 were.

## The Gate Model Policy decision (rule 10: once, here)

**Gate 2: Opus, a blind review by the `gate-architecture-review` subagent with `model: opus`. Gate 3: Sonnet, with recorded re-decision triggers. Gates 0, 1, 4, 5: Sonnet.** R0523 predicted Opus for Gates 2–3; Gate 0's own evidence splits them. **Gate 2 needs Opus** because the ADR is new architecture in the sense of the Policy — a moved call site, a withdrawn ratified admission, a new published structure with a failure policy — and because the Oracle, the one instrument that guards presentation, cannot see the board (R-IC-ORACLE) and is maximally sensitive on the host: the reviewer must look for what the prototype's equalities cannot show (the quirk of a step that spans a wrap and continues past line 44; the sink retention hazard; the cores' proof obligations). **Gate 3 stays on Sonnet** because the mechanism is no longer open: it is a transcription of a prototype that has run byte-identical on the three titles at full length, with the tests already written as scripts (X2, X4, X5, X6, X9), the patch kept (`docs/gate0_scratch/p1_prototype.patch`, 354 lines) and no new machine state — the log is outside the hash. **Re-decision triggers (rule 13; the finding alone goes to Opus or `gate-deep-investigation`):** any T-DIFF divergence from HEAD, any difference in T-PICT's chain, any case where the inline drain changes an output, a Gate 2 finding that the instruments' class is a decision about the Manifest, or a board sitting that shows an artefact the host does not. The `.claude/agents/` definitions default Gate 2 to Opus already; no rule-14 deviation is recorded.

## The evidence plan

| | what | where |
|---|---|---|
| **Oracle** | `releases/R0517_Line_Loop/tests/host/acceptance.sh`: frames and progress ε = 0, audio hash and count per F line equal to golden, two runs identical at every barrier | Gate 4 |
| **T-DIFF** | HEAD against the change, `cmp`: manifests, rows, raw audio, barrier files with groups, three titles at full length (X2 as a script); also with a 64-row log (X9) | Gate 3–4 |
| **T-PICT** | the real `fb_on_line` over a host framebuffer, both wirings, chained hash per flip, three titles (X4 as a script) | Gate 3 |
| **T-STAMP / T-CASEA** | the Reference's exporter against the new machine's on the RESET-loop ROMs (`mkrom.py`; no title, no Kickstart): F lines and `END total` equal, including 25 and 40 case (a) fields | Gate 3 |
| **T-FULL / T-SINKRESET / T-NOLOG** | a 585-line step on a 512-row log: inline drains, output unchanged; a reset, attach, detach or step from each of the three callbacks is refused and changes nothing; a machine without a log delivers in the clock, the frozen suites unedited | Gate 3 |
| **Structure** | row (17) R14, R16–R18 and its mutants; R0524's, R0525's, R0526's runners rerun; `verify` 0 `[FAIL]` | Gate 3–4 |
| **Frozen suites** | `ctest` 214 tests of the opt-in prototype: S3.10 (208 pass, six explained) and S3.11 (re-run with the inline policy: 210 pass, two fail by the two named amendments, two 400-seed whole runs not completed) | Gate 3 |
| **Guard assertions that move** | `test_disk_drive.c:1405, 1417` and `main.c:214` (`sizeof(am_machine_t)`: the bus gains the log pointer, Denise a byte and a latch), the hash-coverage list (by name), R14, **and `tests/check_input_integration.sh` clauses (2) and (3) (the governor's call leaves `ks_field` for the sink's `on_frame`; found at Gate 1)** — each amended where it lives; spec §4 | Gate 3 |
| **Cost** | host: X3 (0–0.9 %); board: the sitting's `ratio` against `r0530-bench` at the same moment | Gate 4 |
| **Board** | boot check 40/0 on `r0528-hash` and `r0528-bench`; the sitting below | Gate 4 |

## The board sitting (S7)

**Owed**, because presentation changes what the board shows and how its audio is fed, and no automated comparison sees either (the barrier hash covers machine state this release does not touch; ADR-0070's comparison reads that hash). About 20 minutes, one capture, batchable with `NEXT_BENCH_SITTING.md`:

1. **R0530's write-then-reboot repeat first**, on `r0530-bench`, exactly as that file prepares it (8 minutes) — so R-WB1-BOARD is not confounded by this release's code.
2. **`r0528-bench`**: boot, *State of the Art* 90 s (the title with the 229-line steps), then *Workbench 1.3* to the desktop; one UART capture. His look and listen: tearing or a band unlike R0510-A's stationary band; gaps or crackle; anything that moves when a long step passes. From the capture: `ratio`, `aw:` (`fill_min`, `lead_min_us`, `late`), `fifo_empty_drains`, `max_drain_gap_us`, `max_step_cck`, `vs:` against `r0530-bench`'s capture of the same title.
3. Optional, +6 minutes, `r0528-hash`: `tools/board_compare.sh` expecting `PASS over n fields` — it shows the machine's state did not move on the board; it does not see presentation.

Passing: nothing new to see or hear, and `ratio` within a point of the control. A failure returns to Gate 3 under §28.3. If the cost is ≥ 1 point, the first remedy is the window-only copy on the board (−43 % bytes; R-PRES-COPY).

## Questions for Francesco (each explained where it is handed over)

1. **One in-clock schedule kept beside the log, or one schedule only?** The log is opt-in: a machine given storage delivers through it (the board, both exporters, the research tools); a machine without one delivers in the clock as today, and the ~26 frozen files that attach sinks run unedited (as R0518's deferred schedule left the old tests alone). The alternative is a mandatory log with the in-clock path deleted — one schedule, one structural claim without exceptions, and those files edited (their number not measured; a log inside the machine was refused by the tests, X8, so the storage stays caller-owned either way). **Recommendation: opt-in**, with a check that every shipped driver provides the log.
2. **Admit a class of "driver instruments" outside the audit's literal (a)–(d)?** The LED (a 15-clock pulse that only a per-step sampler sees) and the status line (`denise.colour[0]`, `drive.*`, `gen=`, `refused`) read the machine between steps and feed nothing. The Manifest's rule (a)–(d) is about a component within a line; the driver is the thing that steps the bus process. I propose the class with a structural rule (read-only, a fixed list, UART-only output). You ratified the same *kind* of reading for Denise's and Paula's back-edges ("a ratified reading, not an audit result"). The alternative is to serve the status line from a field-boundary snapshot (more code, ≤ 20 ms stale) and the LED from a published pin log (a machine change). **Recommendation: admit.**
3. **Withdraw, for a machine with a log, the reset from `on_frame` that ADR-0067 D3 (iv) admits?** No driver does it (sweep D: the board and the exporter reset at a boundary); once sinks run outside the step the nested-settle bug (R-PA5: a `uint8_t` debt counter decremented past zero, 255 clocks too long) cannot occur, and a refusal makes it a rule. The in-clock schedule keeps the admission and R-PA5 stays open there. **Recommendation: withdraw** (R-PA5 closes for logged machines).
4. **When the log is full: drain inline (never fail), or fail the machine for good?** Inline keeps HEAD's property that no guest behaviour stops the board, and costs one named in-clock sink call, output-identical (X9); it is a wait across cores, which §17.3 forbids, so *Components on Cores* must replace it. Terminal is the cores' form and the R-DN1 family's, but it overflowed R0522's frozen 585-line test and would stop the machine on a long nasty blit that HEAD runs. **Recommendation: inline, as a named, expiring exception.**
5. **Board evidence for presentation: the hosted picture harness plus the sitting, or also a presentation digest in the hash image?** The harness proves the picture identical on the host; the sitting adds timing, sound and the display. A consumer-side digest of the rows and samples as delivered (ADR-0066 A1's "natural home", `0066:370`) folded into the hash image would let `board_compare.sh` see them — a change to the hash image, the comparison tool and a baseline, its own release (§28.3). **Recommendation: no digest now** (R-IC-ORACLE keeps the question for *Components on Cores*).
6. **Accept C-0069-FLD as restated?** In case (a) — a `RESET` ending at a field's last clock — no `on_frame` is raised (the Reference's own sink contract), so the flip, the pacing and the controller skip that field, as the F line and the HAL steps do; the governor's deadline is absolute, so the next field absorbs it and the flip is one field late. The alternative, raising the frame on every wrap, would change the Reference-defined F-line partition in case (a). **Recommendation: accept**; the row closes at the freeze with ADR-0072 D7–D8.

Not asked: the model for each Gate (decided above), the log's size (derived: peaks and the 585-line step), whether `code`/`sprites` leave the delivered row (no sink reads them).

## Gate 0's questions: one decided here, five carried to ADR-0072's ratification (2026-10-06, the orchestrator)

- **Question 5 (a presentation digest in the hash image): decided — no, not
  now.** The host picture harness (T-PICT) proves the picture identical flip by
  flip; the sitting adds timing, sound and the display; a digest changes the
  hash image, the comparison tool and a baseline and is its own release under
  §28.3. R-IC-ORACLE keeps the question for *Components on Cores*.
- **Questions 1, 2, 3, 4 and 6** shape ADR-0072's decisions and go to Francesco
  with it, each explained.
- Housekeeping: Gate 0's scratch trees (2.2 GB) live outside the repository at
  `/home/francesco/scratch_r0528/`; they are removed at R0528's freeze, once
  Gate 3 has re-derived the prototypes it needs inside this release's
  `tests/`.

## What this release will do

1. **ADR-0072** (Gate 1): the ten positions; every citation checked by a script (`docs/check_citations.py`, R0527's pattern); its spec `specs/presentation.md` with the tests and the mutants.
2. **Code** (Gate 3): the log and its two producers in `am_bus.c`; the drain and `am_machine_present_start` in `am_machine.c`/`am_bus.c`; `am_display_line_t.flags` and Denise's flag at the `RESET_INSTR` entry; the exporter's stamp rule; `gov_present_gated` reading the log's parity and the field work on the sink's `on_frame`; the sink headers' contract text; `check_component_observation.sh` row (17).
3. **This release's own `tests/host/`**: T-DIFF, T-PICT, T-STAMP, T-CASEA, T-FULL, T-SINKRESET, T-NOLOG; nothing is appended to another release's file.
4. **The register** (below) and the state file at the freeze.

**Not in this release (Smallest Correct Change):** any change to Denise's or Paula's rings, records or hash; a published pin log for the LED; the placement of pacing, flip and the controller on a core, the log's memory ordering and R0510-B (*Components on Cores*); a presentation digest; the window-only copy (unless the sitting asks).

## Register rows

| row | action here |
|---|---|
| **C-0069-FLD** | restated at presentation's layer (P7); **closes at the freeze** if Question 6 is accepted; otherwise stays OPEN |
| **R-0069-STAMP** | **closes at the freeze** (P6, T-STAMP) |
| **R-PA5** | **closes for machines with a log** by contract (P4); restated OPEN for the in-clock schedule (trigger: a driver that resets from a callback on a machine without a log) |
| **A-0068-AUDIT** | closes at the freeze: input (R0524), disk (R0525), the drain **passes** (reads no machine state), presentation detached (P3), instruments classified (P9, Question 2) |
| **E-STATUS-GEN, E-REFUSED** | become members of the instrument list (P9); R-IC-PORTCORE's atomic `refused` unchanged |
| **R-IC-OBS-X** (h), (i)(iv) | (h) closed by R18; (iv) restated for the log's slot; (v) memory ordering across cores stays *Components on Cores'* |
| **R-PA1, C-0067-CORES, R-DN6, R-DN4** | unchanged, owned by *Components on Cores* (the log carries no stamps; no consumer by stamp is created); R-DN6's cost is measured at the sitting |
| **R-IC-ORACLE** (presentation's part) | decided: not hashed (Question 5); the board's evidence is T-PICT and the sitting |
| **R0510-B** | stays PARKED until *Components on Cores*; presentation detached here leaves the field work as one seam (P7) |
| **R-WB1-BOARD** | batched into this release's sitting, part 1 |
| **R-PRES-FULL** (new) | the inline drain on a full log; owner *Components on Cores*; trigger: its Gate 0, or any `inline_drains` above 0 on the acceptance set or in a sitting |
| **R-PRES-CORES** (new) | the log's single-writer words, release/acquire ordering and the draining flag across cores; owner *Components on Cores*; trigger: its Gate 0 |
| **R-PRES-COPY** (new) | the copy's cost on the board (the window-only remedy); owner this release's sitting; trigger: `ratio` ≥ 1 point below the control |
| **R-PRES-DEFER, C-PRES-2WRAP, C-PRES-ERR** (new at Gate 1) | a logged machine runs the host schedule only (owner *Components on Cores*; trigger: its Gate 0); a step across two wraps runs the field work once per wrap (owner this milestone, then *Components on Cores*; trigger: `max_step_cck` at or above one field); the rows of a failed step wait for the next drain (owner this milestone; trigger: a driver that continues after a step error) |

## Gates

| gate | state |
|---|---|
| 0 | **DONE 2026-10-06** — the findings above; `docs/gate0_research.md` (S0–S9), `docs/gate0_scratch/` (X1–X9); logs `logs/r0528_*` |
| 1 | **DONE 2026-10-06** (Sonnet) — **ADR-0072 PROPOSED** (`docs/adr_0072_draft.md`, D1–D10, Amends 1–11, the register, Questions 1, 2, 3, 4, 6 with Question 5's Gate 0 decision), `specs/presentation.md` (data and functions, row (17) with R14, R16–R18 and 26 planned mutants, the guard assertions that move, the tests, Gate 4, the sitting), `docs/check_citations.py` (exit 0: quotations and citations, sweeps SW1–SW9, the instruments' table, the compiled sizes, the evidence records). **Gate 1 found, beyond Gate 0's list:** the governor's call in `ks_field` is pinned by `tests/check_input_integration.sh` clauses (2) and (3), amended where they live (D8, spec §4); the board harness of Gate 0 ran the field work after the drain, D8 runs it inside `on_frame` (T-PICT is rewritten on the real form); a step across two wraps runs the field work twice (C-PRES-2WRAP); a logged machine runs the host schedule only (R-PRES-DEFER); the rows of a failed step wait (C-PRES-ERR); there is no public `am_machine_present`; the status line gains `pres_inline` and the peaks (R-PRES-FULL's trigger needs them); the RESET flag adds one byte to Denise's row and a latch to Denise (`sizeof(am_machine_t)` +24, 1,485,984 → 1,486,008, Gate 1 compiler figure); R16 (a) also admits the opt-in in-clock branches (Question 1) |
| 2 | independent **blind** Gate 2, **Opus** (the decision above), then Francesco's ratification — Questions 1–6 |
| 3 | Sonnet; the escalation triggers above |
| 4 | the Oracle at ε = 0 on the three titles, T-DIFF, T-PICT, `verify`, images 40/0; **the board sitting** (Francesco) |
| 5 | freeze; register rows above; the state file |
