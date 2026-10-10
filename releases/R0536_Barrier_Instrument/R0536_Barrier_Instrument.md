# R0536 — Barrier Instrument: the cross-core barrier primitive, measured inside one image

**Model in force for Gate 0: Opus (Opus 5.5, `claude-opus-5-5`)** — a recorded rule-14 deviation from
the Gate Model Policy's Sonnet default (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rules 11, 13, 14;
rule 13 keeps Gate 0 on Sonnet): R0533's Gate 0 classified R0536 as new architecture needing an ADR with
Opus for Gates 2–3 (the first cross-core synchronisation primitive and its measurement), and this Gate 0
ran on Opus by the orchestrator's instruction. Settings read, not assumed: `.claude/settings.json` holds a
`permissions` block only; `~/.claude/settings.json` holds no `model`/`fallbackModel` key and a
`modelSettings` entry `claude-opus-5-5: {effortLevel: high}`. No fallback was observed.

**OPENED 2026-10-10 at Gate 0**, fourth release of *SMP Substrate* (`SMP_SUBSTRATE_MILESTONE_STATE.md`;
R0533's sequence, `releases/R0533_SMP_Substrate_Gate0/docs/gate0_research.md` §4.1), on `main` at
`515c0365`. Research only: no `src/`, `include/`, `tests/`, `tools/` change; no ADR text; `reference/`
untouched; nothing committed; nothing run on the board. Evidence: `docs/gate0_research.md` (cited §n),
`docs/sources/` (excerpts and `verify_quotes.sh`).

**FROZEN 2026-10-10 (Gates 0-5 complete; see the Gates table and "Result (Gate 4)" at the end).** Francesco's sitting and Gate 4's reading were both on 2026-10-10; Gate 4 ran on Opus (Opus 5.5), as ADR-0075 assigns. **Gate 5 also ran on Opus**, the model of the session that read Gate 4, not on rule 13's Sonnet: a recorded rule-14 deviation (no model change is arranged mid-session; the freeze is bookkeeping), as at R0535. *(This header above is Gate 0's; the Gates table was not updated at Gate 3 — its Gate 3 row still read "NEXT" until this freeze, fixed here.)*

## Revision 3 — what changed, per condition

Gate 1 was revised again on 2026-10-10 after the blind Gate 2, attempt 2 recommended **PASS WITH CONDITIONS** (`docs/gate2_blind_review_2.md`; no blocking finding; C-A graded a binding pre-ratification condition, not a block); the narrative, the evidence and the questions are in "Gate 1 revision 3" at the end of this document; the detail is in the tables at the top of `docs/adr_0075.md` and `specs/barrier_instrument.md`. **No design changed; the code of the specification did not change.**

| condition | revision 3 |
|---|---|
| **C-A** | T11 (ii) is the **period-4 oracle** (ring slot 0 serial 1000 `n = n_words = 320`, slot 1 serial 1001 `n = n_words = 10`; `A0` by `p mod 4`: 0 → 1000, 1 → miss, 2 → 1001, 3 → miss; miss bit = `s & 1`; for even `s`, lines read = the value learned in a non-pipelined warm-up); the positive control **U19** (the harness's wait lagged to `p − 2`), which T11 must flag; the same oracle through the real `bar_shadow` (m7); the overstated claims reworded and `live_pipelined.c` re-run: on revision 2's code **0 inconsistent of 3,411,604** pipelined rounds and **0 of 3,743,273** through `bar_shadow` over 20 runs, **U19 flagged in 20 of 20 runs** (337 of 2,601,403) |
| **C-B** | B19 pins `x9`: exactly eight instructions of the worker object name `x9`/`w9` (the prologue's three, the four sequence loads, `add x8, x9, #0x40`); mutant **M59** (`mov x3, x9` then a control-cell load), which the revision-2 rule passes and the new rule fails [prototype, assembled objects] |
| **C-C** | T12 names the scripted worker `ack-after-3-polls` and T7's 128-field run under it; U18 is killed by that run only |
| counts | **19 rules; 59 structural mutants; T1-T12; 19 unit and live mutants (U1-U19); 78 in all** |
| m1-m7 | Contents ("B1-B19", "seven existing files"); the ON-only cost of `C` stated as a lower bound; A-Q3 (acknowledge the rule-14 deviation); revision-1 section marked superseded; `g_bar_ctl` → `g_bar_ack` in R-BAR-SPACING; M55's kill stated as B18 (a), (c), (e); T11 (iii) through `smp_bar_boundary` |

## Revision 2 — what changed, per finding

Gate 1 was revised on 2026-10-10 after the blind Gate 2, attempt 1 recommended FAIL (`docs/gate2_blind_review_1.md`); the narrative, the evidence and the questions are in "Gate 1 revision 2" at the end of this document; the detail is in the tables at the top of `docs/adr_0075.md` and `specs/barrier_instrument.md`.

| finding | revision 2 |
|---|---|
| **BL-1** | **O8, payload reuse**: two payload buffers in line 1, chosen by the sequence's parity (publish s writes buffer s mod 2 only while core 0 holds an acknowledgement ≥ s − 2, which the pipelined wait guarantees), and the worker loads `CMD`, `TPUB`, `A0` immediately after the acquire; parity chosen over a seqlock (a seqlock's odd marker would be a second store to the monitored line, the cost D2.3 removes; a torn round would need a flag bit the acknowledgement word lacks); rule B19, live test T11, seam test T12; R-SMP-DDI0487's ordering part stays open until O8 is ratified |
| **BL-2** | D12.3 restated as a new, defined member of ADR-0072 D9's class (I), the *concurrent record observer*; Manifest §14.2 named; Amends item 8 an amendment of D9's definition, named as one; R-PRES-INSTR-CORES named; header corrected; Context 11 conditioned on LACE (ADR-0040 `:71-72`), G0's 312.5-line figure corrected where used |
| **BL-3** | rule B18 (the K-BAR variant of `smp_entry.S`: `smp_idle` exactly `b smp_bar_worker`; R4/R9/R14's assertions over it with the allowance; the object's branch set), mutants M54 (`bl`) and M55 (`str`); SPEC 0.11, §4.2 item 3, Amends item 9 corrected |
| C1-C9 | B7 outline atomics and an undefined-symbol allow-list; B3 pins `x10`/`x26` definitions (M50); a period-32 schedule balanced modulo 8 and in ordered pairs (no period-16 table can be both, by exhaustive search), the ON-only bias and the residual periods disclosed, the noise-floor sentence corrected; `ms`/`rd` over counted fields and P4 `ms ≤ rd/100`, the missing cause added, the mid-stream rewrite stated undetected; R-IC-OBS-X (i)(v)/(viii), R-PRES-INSTR-CORES, R0535 spec I6 named with dispositions; width and slot `_Static_assert`s (M52, M53) and R-BAR-RING2; `MODE`-switch timeouts counted in `to`; O6's preconditions (B2.12.2, B2.12.5, K11.3.4, D1.7.1.5); C9's scope adopted |
| m1-m8 | `noinline, noclone` (M51); gated declarations in `am_pmu_rpi4.h` and `smp_rpi4.h`; `CLREX`/`SEV` notes; next-line prefetch; S1 scope; `r` from the OFF classes; `check_substrate_probe.sh` listed; ADR-0068 D5's order |

## Release definition (Manifest §28.3)

- **Objective:** design and build the cross-core barrier primitive the scanline machine's per-line
  synchronisation needs on the Cortex-A72 (ARMv8.0, no LSE), and **measure its cost inside one image**:
  a boot micro-benchmark of the primitive and its waiting disciplines (round trip, one-way latency, k
  workers, coherence observed), and a *shadow* barrier at every line boundary of the running machine
  (core 0 signals and waits as the bus process will for Denise; the secondaries do barrier work only),
  so that R0537 and R0538 can compute the per-line critical path against the single-core line
  (Roadmap `:306`).
- **Expected outcome:** ADR-0075 ratified (§7.1 outline); an implementation behind an OFF-default option
  `AMINDS_SMP_BARRIER` (requires `AMINDS_SMP`); a board sitting that records `X_pipe`, `X_rt`, `x_d`, the
  k-dependence, `C` with its A/A noise floor, and the first observation of data coherence between cores.
  **No go/no-go decision** (R0538's).
- **Affected subsystems (proposed, Gate 1 fixes them):** the board layer only — `smp_entry.S` (a
  worker branch in the idle loop), `smp_rpi4.c`/`.h`/`smp_layout.h` (the barrier lines, the
  micro-benchmark, the statistics, the console field), `guest.c` (one hook at the line boundary, beside
  `am_pmu_rpi4_poll()`), `main.c` (the boot call and the status field), `am_pmu_rpi4.c` (one
  `ISB`-bracketed cycle read under the option), the board `CMakeLists.txt` (option and refusals), a new
  structural check and its mutants. **No file under `src/machine/`, `include/aminds/` or `reference/`.**
- **Excluded:** any machine work on a secondary; C on a secondary (Q1); the GIC and any interrupt
  unmasking (R0539, after a go); the per-process line profile (R0537); the go/no-go computation and
  decision (R0538); the prefetch fields (R-SMP-PREFETCH); `L2ECTLR`/`L2ACTLR` (R-PROBE-L2CTL); lifting
  `-mgeneral-regs-only`; core 0's FP/SIMD (R-SMP-FP0); flipping `AMINDS_SMP` (R-SMP-FLIP).
- **Machine configuration baseline:** unchanged (Amiga 500 OCS PAL).
- **Validation expectations (Gate 0's proposal, §6):** OFF builds byte-identical by hash (plain and
  Kickstart bench); a structural check with object-level rules on the real ON objects (the workers'
  stores confined to their lines; no `STXR`, no `sev`, no call on a secondary; PMU confined; the hook's
  single site; natural alignment and spacing of the barrier words; no model-file diff), each rule with a
  mutant; unit tests through seams; the boot-image check on OFF and ON images; host `verify`;
  `check_reference_frozen.sh`; `check_pmu_confinement.sh`; the Oracle not rerun (no model file changes,
  R0535's precedent); **Francesco's sitting**: two cold boots of one image (K-BAR) on *State of the Art*,
  hands off, ≤ 180 s each, with the validity-only pass rule P1–P6 of §6.2 and every number recorded,
  not judged.

## Gates

| Gate | state | model | evidence |
|---|---|---|---|
| **0** — research | **DONE 2026-10-10** (Q1–Q6 answered 2026-10-10) | Opus (deviation, recorded above) | `docs/gate0_research.md`; `docs/sources/` (`verify_quotes.sh`: 130 checks, ALL QUOTATIONS PRESENT) |
| **1** — specification + ADR-0075 draft | **revision 1 DONE 2026-10-10; revision 2 DONE 2026-10-10** after Gate 2 attempt 1; **revision 3 DONE 2026-10-10** after Gate 2 attempt 2; ADR-0075 (revision 3) was a release-local draft, now **RATIFIED**, see Gate 2 | revision 1 Sonnet (rule 13; Sonnet 5.5); **revision 2 Opus (Opus 5.5) — a recorded rule-14 deviation**, below, **acknowledged by Francesco (A-Q3, 2026-10-10)**; revision 3 Sonnet (Sonnet 5.5; no deviation) | `docs/adr_0075.md` (RATIFIED marker; revision 3); `specs/barrier_instrument.md` (revision 3); `docs/prototype/` (non-normative); `docs/sources/` (`verify_quotes.sh`: 228 checks, ALL QUOTATIONS PRESENT) |
| 2 — architecture review (blind) | **ACCEPTED 2026-10-10; ADR-0075 RATIFIED by Francesco** ("R0536: A-Q1 sì, A-Q2 a, A-Q3 sì"; revision 3, `2ec3602f`). Attempt 1: FAIL (BL-1, BL-2, BL-3, C1-C9, m1-m8), applied as revision 2; attempt 2: PASS WITH CONDITIONS (C-A, C-B, C-C, m1-m7), applied as revision 3; no attempt 3 was asked for | **Opus** (rule 13; `gate-architecture-review`) | `docs/gate2_blind_review_1.md`, `docs/gate2_blind_review_2.md`; `docs/adr_history.md`; `docs/adr/0075-cross-core-barrier-instrument.md` |
| 3 — implementation | **DONE 2026-10-10** (`4e046f84`, notes `e8811c65`, recorded `11dd3999`): OFF builds byte-identical by hash (plain, Kickstart bench, K-SMP, K-SMP-FAULT); B1-B19 19/0 on the real K-BAR build, no SKIP; R0535's 30/0 on K-SMP and K-BAR; T1-T12 pass (U19 flagged every run); 79/79 mutants (the spec's 78 plus M60, R-BAR-X8COPY pinned); `verify` 31,307/0 (Release); K-BAR 941,220 B `509263cd…`; finding 1: the `guest.c` syntax pass needs the ROM-generated header (R-BAR-GUESTSYNTAX, not applied) | **Opus** (rule 13; `gate-new-mechanism-implementation`) | `docs/gate3_implementation_notes.md`; `tests/check_smp_barrier.sh`; `tests/host/` |
| 4 — validation (Francesco's sitting) | **DONE 2026-10-10** (sitting 0000000000000 the same day; `eda72560`): grammar PASS on both originals; **P1-P6 hold** on both boots; `chk=0` on 2,097,152 checked rounds; shadow `to=0`, `dead=0x0`, `ms=0` everywhere; 12/12 windows valid per boot; host checks re-run (B1-B19 19/0 no SKIP, R0535 30/0, unit tests, boot check 40/0); Y2, Y4, Y5, Y6 confirmed, Y1 and Y3 falsified (findings for Francesco); A1-A8 met. No Fable investigation was needed (no `chk`, `to` or `dead`) | **Opus** (rule 13) | `docs/gate4_board_sitting.md`; `tests/target/01-k-bar-b1.log`, `02-k-bar-b2.log` |
| 5 — freeze | **FROZEN 2026-10-10**: register rows and the ledger updated in `SMP_SUBSTRATE_MILESTONE_STATE.md` (R-BAR-ISAR and R-BAR-LOSTWAKE CLOSED; R-BAR-HEAVIEST, -SERIAL, -SCHED, -JOINT, -RECSIZE, -TICK, -RING2 and R-IC-OBS-X (i)(v) updated with the reading); `NEXT_BENCH_SITTING.md` marks the sitting done; next release **R0537 Line Profile** | Opus (recorded deviation from Sonnet, above) | this document; `SMP_SUBSTRATE_MILESTONE_STATE.md`; `NEXT_BENCH_SITTING.md` |

## Gate 2 and the ratification (2026-10-10)

ADR-0075 revision 3 (`2ec3602f`) was **RATIFIED by Francesco 2026-10-10**: "R0536: A-Q1 sì, A-Q2 a, A-Q3 sì". **A-Q1 (yes):** the ADR as a whole, including D12.3 (the concurrent record observer, an amendment of ADR-0072 D9's definition, touching Manifest §14.2), D8.1's annotation, D10 and O8; R-SMP-DDI0487's ordering part closes with it. **A-Q2 (a):** Paula's list is read at its capacity; no check is amended. **A-Q3 (yes):** he acknowledges the recorded rule-14 deviation (Gate 0 and Gate 1 revision 2 on Opus). The ratified ADR is `docs/adr/0075-cross-core-barrier-instrument.md`; the history is `docs/adr_history.md`. Applied in the ratification commit: annotations to ADR-0074 (D7.4, D8.1, D8.3, D10), ADR-0057 (D2, D6.0), R0460's `pmu_instrument.md` (after the interface block), R0535's specification invariant I6, an **amendment of ADR-0072 D9's definition** and the R-PRES-INSTR-CORES row; named, not edited: `tests/check_smp_release.sh`, `tests/check_component_observation.sh`, `tests/check_pmu_confinement.sh`, Roadmap `:306`. **Gate 3 is next, on Opus; no code is written yet.**

## Result of Gate 0

1. **The barrier in this machine** [read: Manifest §13.5, §17.3; `am_machine.c:312-368`; `guest.c:979-1009`]:
   the step boundary that closes one or more lines (a step can close ≈ 199 lines); one back-edge — the bus
   process waits at barrier N for Denise's collision delta of line N−1 (`machine_merge`, "wait to S+k-2");
   everything else is forward-only (records to Denise and Paula's output, rows to presentation, events from
   the HAL halves). Per line: a record of up to 6,680 B, a 130-B collision delta back, a 3,680-B row onward
   (§2.3). A real-time line is 64.0 µs ≈ 96,450 cycles; *State of the Art*'s heavy phase costs ≈ 115,500 *[≈ 115,700 at 312 lines a field — Gate 1 revision 2, ADR-0075 Context 11: fields alternate only under LACE]*
   cycles a line today (§2.4).
2. **The critical path** is per line, not per mean: `T_N = B_N + X_N + max(0, D_{N−1} + x_d − B_N)`;
   R0537 must record per-line pairs (§2.5, R-BAR-JOINT) [inferred].
3. **The threshold has moved:** under Francesco's Q4 rule, *State of the Art* at `ratio` 83.17 makes the
   go bar `G ≥ 1.20`, not 1.05 (§2.6, Q4) [inferred].
4. **The A72 offers** single-copy atomic aligned 64-bit accesses, an Other-multi-copy-atomic model,
   `LDAR`/`STLR` (RCsc) and `DMB`, exclusives with an internal global monitor and a 64-B reservation
   granule, and **no LSE** (S1's RES0 `ID_AA64ISAR0_EL1` bits; FEAT_LSE is merely optional in ARMv8.0)
   [read]; Load-Acquire/Store-Release and exclusives fault when misaligned [read]; `SEV` wake-up is "more
   variable" than the global monitor's, which S5 recommends [read]; **no source gives a core-to-core
   latency**: it must be measured (§3).
5. **The primitive:** a star with epochs — single-writer control and acknowledgement lines, `STLR` to
   publish, `LDAR`/`LDAXR`+`WFE` to wait, no read-modify-write, monotonic 64-bit sequences — a coherent
   class of lines needing no cache maintenance (§3.4–3.5).
6. **The instrument:** Part A (boot micro-benchmark, four disciplines, k = 1–3, per-sample cycles,
   one-way stamps, data check) and Part B (the shadow at every line boundary, streaming the real record
   read-only, a field schedule OFF/ON-1/OFF/ON-3, `C` with an A/A control), core 0 alone timing and
   printing, secondaries assembly-only (§4).
7. **Determinism:** values unchanged by construction, proven structurally (§5); a board hash part is Q3.
8. **The sequence:** R0537 keeps its release but runs in R0536's image; R0538 decides from one image;
   R0539 only after a go (§7.3).

## Questions for Francesco (verbatim in `docs/gate0_research.md` §9)

Q1 secondaries assembly-only in R0536 (rec.: yes) · Q2 the shadow streams the real closed record,
read-only (rec.: yes) · Q3 *only timing changes* shown structurally, or also by a hash part with ADR-0074
D1.3/D10 amended (rec.: structurally) · Q4 confirm `r` is re-read on today's heaviest phase, which makes
the go bar ≈ 1.20 (rec.: confirm) · Q5 R0537's profile in R0536's image, R0538 from one image (rec.: yes)
· Q6 keep the `SEV` variant in Part A only (rec.: yes).

## Register — rows this Gate 0 opens or touches (detail: `docs/gate0_research.md` §8)

| row | text | owner / trigger |
|---|---|---|
| **R-BAR-HEAVIEST** (new) | the go/no-go's heaviest phase is now *State of the Art* (`ratio` 83.17, R0532 A2) → `G ≥ 1.20` under Q4's rule | Francesco (Q4); R0538 |
| **R-BAR-JOINT** (new) | the critical path needs per-line pairs `(B_N, D_{N−1})`, not per-process means | R0537's Gate 0 |
| **R-BAR-ISAR** (new) | `ID_AA64ISAR0_EL1` (no LSE) and `CTR_EL0` (ERG, CWG) are read from S1, not yet on silicon | R0536's sitting (Part A prints them) |
| **R-BAR-SPACING** (new) | whether neighbouring 64-B lines interfere through a prefetcher is unstated in the text read | R0536's Gate 1 (64 or 128 B) |
| R-SMP-DDI0487 | ordering part answered by this Gate 0's excerpts; closes for R0536 at ADR-0075's ratification; the A/B masking tables stay R0539's | R0536 Gate 1, R0539 |
| R-PROBE-L2CTL | not fired (the transfer is measured directly); EL1 read of `L2ECTLR_EL1` unsettled | R0538's Gate 0 |
| R-SMP-PREFETCH | not R0536's (needs EL2 writes on core 0) | R0538's Gate 0 |
| R-LAYOUT-LOTTERY | no cross-image comparison in R0536 | unchanged |
| R-UART-RX-DAMAGE | captures ≤ 180 s | unchanged |

## Francesco's answers (2026-10-10)

His words: *"R0536: Q1 sì, Q2 sì, Q3 a, Q4 sì, Q5 sì, Q6 sì"*.

- **Q1, yes.** Secondaries stay assembly-only in R0536. ADR-0074 D8.1 is unchanged; *Components on Cores* relaxes it.
- **Q2, yes.** The shadow barrier streams the real closed record, read-only, from the worker core.
- **Q3 (a).** "Only timing changes" is shown structurally, as at R0535: no model file changes; the workers' stores are confined by an object rule; the hook calls no machine entry. No hash part.
- **Q4, yes.** `r` is re-read in the go/no-go image, on the heaviest phase of the acceptance set as measured then. Today that is *State of the Art*'s steady state, so the bar reads about G ≥ 1.20.
  > **[Annotated by ADR-0077 (R0538), DECIDED by Francesco 2026-10-10 ("Go per SMP Substrate"; method ratified with "A-Q1: sì").]** The premise is corrected by the data: the heaviest phase in the go/no-go image is *Capricorn One*'s `$2000` phase (`t` = 195 s), `S` 125,938.1, bar 1.3057, not *State of the Art*'s steady state (bar about 1.20). R0536 Q4's **rule** (`r` re-read in the go/no-go image) stands and is what ADR-0077 D1.4 applied.
- **Q5, yes.** R0537, the line profile, keeps its own release but is built on R0536's option in the same image. R0538 decides from one sitting of that image.
- **Q6, yes.** The `SEV` wake-up is a comparison variant in Part A only. Part B uses the monitor wake-up.

**Next: Gate 1**, ADR-0075 and the specification.

## Gate 1 (2026-10-10) — specification and ADR-0075 draft

> **SUPERSEDED (revision 3, blind review m4).** This is revision 1's record, kept as history: its counts (17 rules, 49 mutants, T1-T10, 12 unit/live mutants), its seven ordering rules (O1-O7), its period-8 schedule `AB13BA31` and its "8-field void" are revision 1's. The current text is revision 3: **19 rules, 59 structural mutants, T1-T12, 19 unit/live mutants, 78 in all; O1-O8; the period-32 schedule; a 32-field void** (see "Gate 1 revision 3" below and the tables at the top of this document).

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; rule 13: "Gates 0, 1, and 5 stay on Sonnet even in an escalated release"). Settings read: `.claude/settings.json` holds a `permissions` block only; `~/.claude/settings.json` holds no `model`/`fallbackModel`/`effortLevel` key. No fallback was observed. Tree: `main` at `51f6b665`, clean; **no `src/`, `tests/`, `tools/`, CMake or ADR file edited, nothing committed, nothing run on the board.**

**Written:**

- `docs/adr_0075.md` — **ADR-0075 "The cross-core barrier primitive and its in-image instrument", PROPOSED (release-local draft, revision 1), not ratified.** Francesco's six answers are recorded as decisions on Gate 0's questions, not as a ratification. D1-D12 (below), Amends/Annotates, 15 alternatives, Consequences, a Register, and two questions that remain his.
- `specs/barrier_instrument.md` — the implementable specification: the three new files as normative listings (`smp_bar.h`, `smp_bar_worker.S`, `smp_bar.c`), the edits to six existing files as unified diffs (all under `#ifdef AMINDS_SMP_BARRIER`), the CMake option and four refusals, the output grammar, the failure table, the validation plan (17 structural rules and 49 mutants, tests T1-T10, 12 unit/live mutants), the board sitting (one image K-BAR, two cold boots, the pre-declared validity-only pass rule P1-P6, predictions, what each outcome means), R0537's reuse of the option, acceptance A1-A8, and R0535's blind-review findings mapped to where they are closed.
- `docs/prototype/gate1_scratch.patch`, `host_bar.c` — **non-normative** evidence: what Gate 1 built in a scratch tree (two `git archive` copies outside the repository) to measure sizes and find interactions.
- `docs/sources/ddi0487_md_hcr_el2_tid2_tid3.txt` and 57 new checks in `verify_quotes.sh` (187 in all, all present).

**ADR-0075's decisions.** D1 option `AMINDS_SMP_BARRIER`, OFF, three new refusals (the board hash's is inherited), four OFF images byte-identical (plain, Kickstart bench, K-SMP, K-SMP-FAULT); D2 a star with epochs, per-worker cells of two lines (line 0 the sequence alone, line 1 the payload), one packed acknowledgement word; D3 seven ordering rules from DDI 0487 (O1-O7); D4 monitor wake-up (`LDAXR`+`WFE`) in the shadow, `LDAR` spin on core 0, `DMB` and `SEV` variants in Part A only; D5 the cells are a coherent class (no maintenance; ADR-0074 D7.4 annotated), spacing decided: 128 bytes; D6 Part A (18 variants, 65,536 rounds each, data check, `ID_AA64ISAR0_EL1`/`CTR_EL0`); D7 Part B (hook beside the PMU poll, the shadow of the merge's `S+k-2`, balanced period-8 schedule `AB13BA31` with an A/A control, per-field accounting, 8-field void behind a status print); D8 secondaries assembly-only (a second file for the worker; D8.1, D8.3 annotated); D9 `am_pmu_rpi4_cycles_sync()`; D10 console (`[BAR]` lines, ` bar:` field; D10 of ADR-0074 annotated); D11 verification and the sitting; D12 the hook names no machine word, the ring geometry is registered by `main.c` from compiler-derived values, the worker reads the record read-only (an instrument in ADR-0072 D9's sense), Paula's list read at capacity.

**Amends/Annotates** (each changed sentence quoted in the ADR): ADR-0074 D7.4, D8.1, D8.3, D10; ADR-0057 D2 and D6.0; R0460's `pmu_instrument.md` interface block (§7 read and left); ADR-0072 D9. Named, not edited: `tests/check_smp_release.sh`, `check_component_observation.sh`, `check_pmu_confinement.sh`, the Roadmap `:306`.

**Questions for Francesco (ADR "Decisions for Francesco"):** **A-Q1** ratification of D1-D12 and the Amends list after the blind Gate 2 (with D12.3, D8.1 and D10 named as his under §6.3); **A-Q2** Paula's list: (a) read at capacity, no check amended (recommended), or (b) name `pa_n` and amend R15 (f).

**What the prototype found** (SPEC §4.2): the four OFF images are byte-identical to the base; R0535's 30 rules pass unedited on K-SMP and K-BAR objects; 23 existing structural checks exit 0; the boot-image check is 40/0; the hook can be built without an `m->` read (R18 holds); **one real finding**: naming Paula's `pa_n` in `main.c` fails `check_component_observation.sh` R15 (f) (the origin of D12.4 and A-Q2); the real worker and core-0 code run correctly (`chk=0` on all 18 variants) over pthreads on an aarch64 host. None of it is an A72 figure.

**Not verified** (stated, not hidden): every A72 latency and wake-up behaviour (the sitting's); the inference that the last closed record's serial is `watch.serial - 1` (read from `bus_den_open`, exercised on the host by the live test, to be confirmed on the board by `ms`); the host `verify` and the Debug configuration (not run: no repository code changed); the cost of `am_pmu_rpi4_cycles_sync` and of Part A on the board (the sitting's); that the K11-style monitor wait never loses a wake-up on this core (reasoned from B2.12.6 and D1.7.1.1; R-BAR-LOSTWAKE).

**Next:** the blind Gate 2 (Opus, `gate-architecture-review`) on `docs/adr_0075.md` and `specs/barrier_instrument.md`; then Francesco's ratification; then Gate 3 (Opus, `gate-new-mechanism-implementation`).

## Gate 1 revision 2 (2026-10-10) — after the blind Gate 2, attempt 1

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`) — **a recorded deviation** (Gate Model Policy rule 14) from rule 13's "Gates 0, 1, and 5 stay on Sonnet even in an escalated release" (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md:153`). The orchestrator ran this revision on Opus because it changes the design of the cross-core primitive (BL-1: a memory-ordering fix); rule 13 does not itself assign a Gate 1 revision to Opus, so this is stated as a deviation, not as the rule. Settings read, not assumed: `.claude/settings.json` holds a `permissions` block only; `~/.claude/settings.json` holds no `model`/`fallbackModel`/`effortLevel` key and `modelSettings: {claude-opus-5-5: {effortLevel: high}}`. No fallback was observed. Tree: `main` at `b2b238b1`, clean; **no `src/`, `tests/`, `tools/`, CMake or `docs/adr/` file edited, nothing committed, nothing run on the board.**

**The blind Gate 2, attempt 1** (Opus, `gate-architecture-review`, against `85094a87`; recorded verbatim in `docs/gate2_blind_review_1.md` at `b2b238b1`) recommended **FAIL**: BL-1 core 0 rewrote the control payload under the worker in the pipelined shadow (reproduced); BL-2 D12.3's class (I) citation did not carry a concurrent read, and ADR-0072 D9 was amended unnamed; BL-3 the K-BAR `smp_idle` was checked by no rule; conditions C1-C9; minor notes m1-m8.

**Written** (each document opens with a "Revision 2 — what changed, per finding" table): `docs/adr_0075.md` **revision 2**; `specs/barrier_instrument.md` **revision 2**; `docs/prototype/gate1_scratch.patch` regenerated (11 files, no removed line) and `docs/prototype/live_pipelined.c` (T11's prototype: the reviewer's harness, extended); two new excerpts in `docs/sources/` and 41 new checks in `verify_quotes.sh` (**228 in all, ALL QUOTATIONS PRESENT**).

**Per finding**: the table "Revision 2 — what changed, per finding" at the top of this document (detail: the ADR's and the specification's own tables).

Counts: **19 structural rules (B1-B19), 58 structural mutants; T1-T12; 18 unit and live mutants; 76 mutants in all** (revision 1: 17, 49, T1-T10, 12, 61) — *revision 2's counts; revision 3's are 59, 19 and 78*.

**What revision 2 built and measured** (all [prototype], in scratch trees from `git archive b2b238b1`; SPEC §4.2):

- **OFF identity re-shown on revision 2's code**: plain, Kickstart bench, K-SMP and K-SMP-FAULT `kernel8.img` and `.elf` byte-identical base ↔ edited (`9983fa9c…`, `01ad4fa8…`, `697d1c3b…`, `358953eb…`; K-SMP with the *State of the Art* disk `cf6abf53…`); B11 (b) on the seven edited C/header/assembly files: all equal once the gated blocks are deleted.
- **K-BAR** 941,220 bytes; worker 760 bytes; `smp_bar.c.obj` `.text` 24,856.
- **R0535's 30 rules**: 0 failed on K-SMP and K-BAR (and, as now stated, blind to K-BAR's `smp_idle`); the boot-image check on K-BAR 40/0; the 24 other structural checks exit 0, `check_substrate_probe.sh` 19/0; `check_reference_frozen.sh` holds.
- **B18, B3, B7, B15 (widths) and B19 prototyped** on the real K-BAR objects: all pass; **all ten mutants tried killed** (M21, M22, M50, M52-M58).
- **BL-1 harness** (the reviewer's `race.c`, extended): revision 1 pipelined — 199,940 of 199,970 sampled rounds with `x_d` = 0, 80,476 of 199,963 payload-inconsistent; **revision 2 — 0 and 0** *(revision 2's oracle, which attempt 2 showed blind to a same-parity reuse: superseded by revision 3's period-4 oracle, below; the live-mutant numbers that followed here are replaced there too)*; the "parity kept, `TPUB` late" mutant is equivalent for the live tests and is killed structurally (M56, B19).
- **T10's prototype** on revision 2's code: 18 variant lines, `chk=0` on all 16 ECHO variants, `to=0`; Part B `dead=0x0`; T8's goldens regenerated with `rd`.

**Questions for Francesco, as they stand** (ADR-0075, "Decisions for Francesco"):

1. **A-Q1 — ratification.** D1-D12 and the Amends/Annotates list (items 1-8 and 11; items 9-10 are named, not edited) are put to you as a whole, as ADR-0074 was. The items that are yours under Manifest §6.3: **D12.3 — the concurrent record observer, a new member of ADR-0072 D9's class (I), which amends D9's definition (Amends item 8)**: a second core reads the machine's closed records read-only, concurrently with the bus process, its values possibly torn and used for timing statistics only, beside the components' interfaces (§14.2); **D8.1's annotation** (a second assembly file continues the idle loop, checked by B18); and **D10** (the console output of K-BAR images). New since revision 1 and part of the same ratification: **O8** (payload reuse by parity buffers), on which R-SMP-DDI0487's ordering part now depends. **Recommendation: ratify after the blind Gate 2, attempt 2.**
2. **A-Q2 — Paula's list.** (a) *Keep:* the worker reads the record's tail, Paula's list at its capacity (232 bytes, five lines at most), and no check is amended; (b) *name `pa_n`:* `main.c` passes the offset of `pa_n`, `pa` and the element size, the worker reads Paula's list at its used length, and **ADR-0067's R-IC-OBS-X / `check_component_observation.sh` R15 (f)** is amended to allow one more naming site. **Recommendation: (a).** Five lines in 105 is under 5 % of the transfer; a ratified check is not worth amending to save it. The draft is written for (a) (D12.4).

No new question: the parity buffers fix a correctness defect, the period-32 table and the new rules are design within the release; all of it is inside A-Q1's ratification.

**Not verified** (stated, not hidden): every A72 latency and wake-up behaviour, and O8 on the A72 (the harness ran on a 4-vCPU aarch64 VM, not this core); the cost of the parity buffers on the board (three worker instructions; the two buffers share line 1, so the line's traffic per round is as in revision 1 — [inferred]); that *State of the Art* does or does not set LACE (ADR Context 11 no longer depends on it); B6's `noclone` part and its mutant M51, and B1/B11/B12/B15's text parts as revised (specified, not prototyped — Gate 3 writes them); the host `verify` and the Debug configuration (not run: no repository code changed); R0535's own check on a mutated K-BAR tree (the reviewer showed its blindness; revision 2 shows B18 kills the same mutants).

**Next:** the blind Gate 2, attempt 2 (Opus, `gate-architecture-review`) on `docs/adr_0075.md` and `specs/barrier_instrument.md` revision 2, with C9's scope; then Francesco's ratification; then Gate 3 (Opus, `gate-new-mechanism-implementation`).

## Gate 1 revision 3 (2026-10-10) — after the blind Gate 2, attempt 2

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`) — rule 13's default for Gate 1; **no deviation** (revision 3 changes no design: a test oracle, a rule pin, a test script and text). Tree: `main` at `ab0d2b75`, clean at the start; **no `src/`, `tests/`, `tools/`, CMake or `docs/adr/` file edited, nothing committed, tagged or pushed, nothing run on the board.**

**The blind Gate 2, attempt 2** (Opus 5.5, `gate-architecture-review`, against `a9a2a9c7`; recorded verbatim in `docs/gate2_blind_review_2.md`) recommended **PASS WITH CONDITIONS**: BL-1 (O8) closed — proven clause by clause on the PDF and every interleaving traced, the before/after reproduced; BL-3 closed — B18 real, M54 and M55 killed; BL-2 closed as text; C1-C9 and m1-m8 applied and true. One new defect on the blocking line, graded a binding pre-ratification condition and not a block: **C-A**, T11's payload-consistency oracle could not see a same-parity reuse (round `s` reading the payload of `s + 2`), and the claims built on it overstated. Two more conditions, **C-B** (B19 evaded by a copy of `x9`) and **C-C** (T12's kill of U18 depends on an unnamed worker script); minor notes m1-m7. The reviewer's offer: if Francesco prefers the stricter reading (a claim its evidence does not carry is BLOCKING), the three become a narrow attempt 3.

**Written** (each document opens with a "Revision 3 — what changed, per condition" table; earlier tables kept): `docs/adr_0075.md` **revision 3**; `specs/barrier_instrument.md` **revision 3**; this document; `docs/prototype/live_pipelined.c` **rewritten** (the period-4 oracle, U19, the real-`bar_shadow` regime); `docs/adr_0075_questions_it.md` (the questions for Francesco, in Italian). `docs/prototype/gate1_scratch.patch` is **not** regenerated: the code did not change (the reviewer's `tree` is the patch applied to `a9a2a9c7`).

**Per condition**: the table "Revision 3 — what changed, per condition" at the top of this document.

Counts: **19 structural rules (B1-B19), 59 structural mutants (M1-M59); T1-T12; 19 unit and live mutants (U1-U19); 78 mutants in all** (revision 2: 19, 58, T1-T12, 18, 76; revision 1: 17, 49, T1-T10, 12, 61).

**What revision 3 built and measured** (all [prototype], in scratch from the reviewer's `tree` — revision 2's code; SPEC §4.2 items 7 and 9):

- **The harness, rewritten** (`docs/prototype/live_pipelined.c`): a non-pipelined warm-up learns the lines read per residue (107 and 9); then lag 0, lag 1 (as `bar_shadow`), lag 2 (the control U19) and the real `bar_shadow`. A first version of the real-`bar_shadow` regime learned its expected values from the pipelined shadow itself and reported a harness artefact as inconsistency (found because an innocuous extra load in the worker changed the sampling pattern); it learns from the warm-up now.
- **Revision 2's code, 20 runs of 200,000 rounds:** lag 0 0 of 4,000,000; lag 1 **0 of 3,411,604**; real `bar_shadow` **0 of 3,743,273**; `x_d` = 0 in 1 of 3,998,055; **U19 flagged in 20 of 20 runs (337 of 2,601,403; 10 to 27 a run)**.
- **Mutants** (3 runs each): revision 1's code, U13 and U14 flagged at lag 1 (tens of thousands) and through `bar_shadow` (tens); U15 fails the warm-up check in 3 of 3; the equivalent mutant (parity kept, `TPUB` late) 0 everywhere, as before (killed structurally, M56).
- **B19 with the `x9` pin, on assembled objects:** the real K-BAR worker object passes; M56, M57, M58 and **M59** each fail it; the revision-2 rule **passes M59** (the reviewer's probe), so the pin is what kills it.
- Not re-run, because the code is unchanged: OFF identity by hash, B18, B3, B7, B15, R0535's 30 rules, `verify_quotes.sh` (no excerpt changed).

**Questions for Francesco, as they stand** (ADR-0075, "Decisions for Francesco"; the Italian summary is `docs/adr_0075_questions_it.md`):

1. **A-Q1 — ratification** of D1-D12 and the Amends/Annotates list (items 1-8 and 11; items 9-10 are named, not edited). Yours under Manifest §6.3: **D12.3 — the concurrent record observer, an amendment of ADR-0072 D9's class (I), touching Manifest §14.2**; **D8.1's annotation**; **D10**; and **O8**, on which R-SMP-DDI0487's ordering part depends. **Recommendation: ratify.**
2. **A-Q2 — Paula's list:** (a) keep reading it at capacity (recommended) or (b) name `pa_n` and amend R15 (f).
3. **A-Q3 — the rule-14 deviation:** acknowledge that Gate 1 revision 2 (and Gate 0) ran on Opus although rule 13 keeps them on Sonnet. **Recommendation: acknowledge.**

**Not verified** (stated, not hidden): every A72 latency and wake-up behaviour, and O8 on the A72 (the harness runs on a 4-vCPU aarch64 VM, not this core); U19 is a statistical kill (10 to 27 a run, never 0 in 20 runs), not a deterministic one; that the real `bar_shadow` regime would catch a same-parity reuse in the shadow's own code (its kill of revision 1, U13 and U14 is shown; U18's live kill by that regime is unreliable, the reviewer's 1, 0 and 5, so U18 stays T12's); B19's `x9` pin was run as a scratch script on assembled objects, not as the Gate 3 rule; **a copy of `x8` is not pinned** (`x8` is also a scratch register of the stream routine, so the pin used for `x9` does not carry over; a copy of it made after `bw_got`'s loads and used for a later load would load the payload again — B19's "exactly three loads … before its first branch" and the absence of any other `[x8]` load do not see it; probed: `mov x20, x8` after the loads and `ldr x7, [x20, #…TPUB]` in `bw_ack` passes the new B19; the reviewer did not raise it and the mutant counts are the reviewer's; disclosed in the ADR (D8.2) and SPEC (B19), not claimed closed); everything revision 2 listed as unverified and not listed here as run.

**Next:** Francesco's ratification of ADR-0075 (A-Q1, A-Q2, A-Q3), with or without a narrow blind attempt 3; then Gate 3 (Opus, `gate-new-mechanism-implementation`).

## Result (Gate 4, 2026-10-10; `docs/gate4_board_sitting.md`)

**Model in force: Opus** (Opus 5.5) for Gate 4 and Gate 5 (the latter a recorded rule-14 deviation, header). Francesco's report: *"I file r0536_B1.log e r0536_B2.log sono stati salvati correttamente nella cartella logs/. Tutto liscio, nessun warning, immagine come al solito fino a 175s"*. The session ran nothing on the board.

1. **The instrument is sound on this image: P1-P6 hold on both boots** of K-BAR (941,220 B, `509263cd…`, from `4e046f84`). Grammar PASS on both originals before commit; the copies carry the provenance header.
2. **Coherence observed:** `chk=0` in all sixteen data-checked Part A variants of both boots (2,097,152 rounds): the `STLR` publish / acquire / data-load chain of ADR-0075 O2 holds on this A72.
3. **Part A** (cycles after the 80-cycle bracket): core-to-core round trip **464-517 cycles p50 (≈ 0.31-0.34 µs)**, ping 448-456, one-way `x_d` 8-9 ticks (≈ 150-170 ns); `mon` and `spin` within 4 %, `dmb` 3-5 % and `sev` 7-10 % slower; star k = 2 553-568, k = 3 633-672; p99 = p50 in 15 of 18 lines, nothing above 716 cycles. **`isar0` Atomic = 0 (no LSE on silicon); `ctr` CWG = ERG = DminLine = 4 (64 B)**.
4. **Part B** (t = 65-120 s, 12 valid windows a boot): `X` per boundary mean **337-341 cycles (k = 1), 565 (k = 3)**, p50 192-256 / 432-480, p99 ≤ 1,776, max ≤ 4,297; **`lag` = 0 in every window** (the pipelined wait never waited); **`C` ≈ 497 cycles a line at k = 1 (both boots), 470 / 526 at k = 3**, biased high by ≥ 55; the shadow's whole cost to core 0 **731-733 cycles a line (k = 1), 856-913 (k = 3)**, i.e. 0.76-0.95 % of the 96,450-cycle real-time line; A/A difference pooled +129 / +107, per window up to ±4,000 and reproduced window by window across the boots (correlation 0.996): positional, not run-to-run noise (R-BAR-SCHED); `x_d` in the shadow p50 ≈ 0.26 µs, p99 ≈ 1 µs; **≈ 880 B (13.75 lines) of record read per round**; `ms=0` everywhere (Context 6's `watch.serial − 1` holds).
5. **Reproducibility:** 16 of 18 Part A p50s equal to the cycle; per-class `nf`, lines and `wk` identical; pooled OFF `cpl` within 0.03 %.
6. **Predictions:** Y2, Y4, Y5, Y6 confirmed; **Y1 falsified** (round trip ≈ 300-325 ns, not R0499's 40-200 ns); **Y3 falsified** (`SEV` 27-48 cycles slower than the monitor but not more variable). Findings for Francesco, not failures.
7. **Inferred analysis, not a go/no-go:** the measured barrier moves the Amdahl ceiling (1.36-1.48) by about 1 % (to ≈ 1.35-1.46); the bar `G ≥ 1.20` asks the bus core's line to fall to ≈ 95,500 cycles, which Denise's host share (26-33 %) would clear by 10,000-17,000 cycles a line, 11-19 times the barrier's cost. Synchronisation does not decide; R0537's board per-line costs (and per-line pairs, the write side) do. K-BAR's OFF classes give a `ratio`-equivalent of 83.14 / 83.16 (R-BAR-HEAVIEST; R0538 re-reads `r` in its own image).
8. **Deviation recorded:** the run sheet keyed the stop to the status clock (`t=175s`), so the captures ran to `t=180s` (≈ 212 s of machine running), past §6.2's literal "≤ 180 s from power-on"; no byte damage; P1-P6 unaffected.

**Next: R0537 Line Profile** (R0533's sequence, `releases/R0533_SMP_Substrate_Gate0/docs/gate0_research.md:442`; Francesco's Q5: its own release, built on `AMINDS_SMP_BARRIER` in the same image, spec §7.1), Gate 0.
