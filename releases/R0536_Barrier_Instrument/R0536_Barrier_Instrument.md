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
| **0** — research | **DONE 2026-10-10** (awaiting Francesco's answers to Q1–Q6) | Opus (deviation, recorded above) | `docs/gate0_research.md`; `docs/sources/` (`verify_quotes.sh`: 130 checks, ALL QUOTATIONS PRESENT) |
| 1 — specification + ADR-0075 draft | not started | Sonnet (rule 13) | — |
| 2 — architecture review (blind) | not started | **Opus** (rule 13; `gate-architecture-review`) | — |
| 3 — implementation | not started | **Opus** (rule 13; `gate-new-mechanism-implementation`) | — |
| 4 — validation (Francesco's sitting) | not started | **Opus** (rule 13); Fable for one memory-model finding only | — |
| 5 — freeze | not started | Sonnet (rule 13) | — |

## Result of Gate 0

1. **The barrier in this machine** [read: Manifest §13.5, §17.3; `am_machine.c:312-368`; `guest.c:979-1009`]:
   the step boundary that closes one or more lines (a step can close ≈ 199 lines); one back-edge — the bus
   process waits at barrier N for Denise's collision delta of line N−1 (`machine_merge`, "wait to S+k-2");
   everything else is forward-only (records to Denise and Paula's output, rows to presentation, events from
   the HAL halves). Per line: a record of up to 6,680 B, a 130-B collision delta back, a 3,680-B row onward
   (§2.3). A real-time line is 64.0 µs ≈ 96,450 cycles; *State of the Art*'s heavy phase costs ≈ 115,500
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
- **Q5, yes.** R0537, the line profile, keeps its own release but is built on R0536's option in the same image. R0538 decides from one sitting of that image.
- **Q6, yes.** The `SEV` wake-up is a comparison variant in Part A only. Part B uses the monitor wake-up.

**Next: Gate 1**, ADR-0075 and the specification.
