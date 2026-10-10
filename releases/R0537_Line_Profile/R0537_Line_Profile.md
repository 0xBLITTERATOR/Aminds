# R0537 — Line Profile: the per-line cost of the bus process and of Denise on the board, in the barrier instrument's image

**Model in force for Gate 0: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy rules 11 and 13, `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`; R0533 §4.3 recommended Sonnet for R0537). Confirmed for Gates 1–5 in `docs/gate0_research.md` §7 on condition of Francesco's answers to Q1 and Q2 (escalation to Opus only if he chooses Q1 (b)). No fallback was observed.

**OPENED 2026-10-10 at Gate 0**, fifth release of *SMP Substrate* (`SMP_SUBSTRATE_MILESTONE_STATE.md`; R0533's sequence, `releases/R0533_SMP_Substrate_Gate0/docs/gate0_research.md:442`), on `main` at `75ef00ab` (R0536 frozen). Research only: no `src/`, `include/`, `tests/`, `tools/` change; no ADR text; `reference/` untouched; nothing committed; nothing run on the board. Evidence: `docs/gate0_research.md` (cited "G0 §n"). The only things executed were two scratch compiles outside the repository (G0 §4.3).

## Release definition (Manifest §28.3)

- **Objective.** Measure, on the Cortex-A72 board, **per line**, what the critical-path decision of R0538 needs and no earlier release has: the cost of the **bus process's line** `B_N` and of **Denise's replay** `D_N` (with Paula's output `P`, presentation `R` and the HAL's host-facing work `H` beside them), as the statistic the critical path is a function of — the distribution of `e_N = Y_{N−1} − B_N` for nested groupings of the movable processes (G0 §3) — in the **same image** as R0536's barrier instrument, so that R0538 decides from one sitting.
- **Expected outcome.** A research image "K-LP" (K-BAR + `AMINDS_LINE_PROFILE`, OFF by default, OFF byte-identical to R0536's K-BAR `509263cd…`), a sitting with a pre-declared validity-only pass rule (G0 §5.3), the recorded per-window statistics for State of the Art (two cold boots) and, if Francesco agrees (Q3), Capricorn One and Workbench 1.3, and the exact inputs of R0538's `G` (G0 §6). **No go/no-go is made here.**
- **Affected subsystems.** HAL (`src/hal/rpi4/`: a new unit beside `smp_bar.*`, the hook in `guest.c`, sink shims, `main.c`'s status field, CMake); **if Q1 (a): two stamp sites in `src/machine/am_bus.c` and one new header `include/aminds/am_line_profile.h`** (a named, expiring exception E-LPROF, E-PROF's shape); structural checks (`check_component_observation.sh` neighbours of row (7), `check_pmu_confinement.sh`, the grammar checker, a new `check_line_profile.sh`).
- **Excluded.** The go/no-go computation and decision (R0538); any machine work on a secondary, the write-side shadow (R-BAR-WRITESIDE, Q4), the GIC (R0539), flipping `AMINDS_SMP`/`AMINDS_SMP_BARRIER`/`AMINDS_LINE_PROFILE` on by default (R-SMP-FLIP), per-colour-clock profiling (E-PROF's), lifting `-mgeneral-regs-only`, core 0's FP/SIMD (R-SMP-FP0).
- **Validation expectations.** Host `verify` (Release) unchanged; OFF identity by hash for the five images R0536 listed plus K-BAR itself; structural rules with mutants; a host test that the machine's complete-hash stream is identical with the macros ON (host provider) and OFF; the board sitting (Francesco alone, CLAUDE.md's named exception).
- **Creation criteria (§28.3):** new technical specification and new acceptance tests; an architectural decision modifies an existing boundary (a stamp site inside a model file) — Q1/Q2.

## Result of Gate 0

1. **The replay is the bus's.** `am_denise_replay` has one caller, `bus_den_process` (`src/machine/am_bus.c:1218-1224`), run at every line's close inside `am_machine_step`; Paula's process (`bus_pa_through`, `:1598`) and the presentation drain (`am_bus_present`, last statement of the step, `am_machine.c:368`) run in the same step. The deferred schedule that would let a HAL call the replay is refused when a presentation log is attached (`am_bus.c:1304`), and the board attaches one. The driver's hook sees step boundaries only. (G0 §2) [read]
2. **What to measure.** `D_N` and `P_N` stamped at their call sites; `B_N` as the interval between consecutive replays less what is stamped inside it; `R` at the HAL sinks; `H` from the HAL; recorded as **fine `e`-histograms for four nested groupings** plus sums and marginals — the critical path has no memory from line to line, so `e_N` is the sufficient statistic and a coarse joint histogram would not be. Used record sizes (R-BAR-RECSIZE) come free at the bus. (G0 §3) [inferred]
3. **Where it lives.** HAL-only works by link-time interposition only if Denise's and Paula's units leave LTO (toy test, host gcc 14.2 and Arm 15.2.1: under full `-flto` `--wrap` is **silently not applied**), which changes the code measured; the alternative is two E-PROF-style macro sites in `am_bus.c`, a model-file edit needing an ADR and Francesco's word. **Q1, Q2.** (G0 §4) [tested: toy + inferred]
4. **R0538's formula** (G0 §6): `T^g_N = B_N + X_N + C + max(0, Y^g_{N−1} + x_d − (B_N + C))`, `G^g = S / mean T^g`; with Francesco's Q4 rule the bar `G ≥ 100/r` is `mean T ≤ the real-time line`. [inferred]
5. **Two corrections** to the milestone's premises: the 16.6–19.9 % in `profile_host.txt` is the whole machine's host time over real time, **not Denise's share**; the Denise-specific shares (26.37–32.50 %) are Frozen-Reference gprof figures on the host. No board share of the scanline machine's Denise exists; this release measures it. (G0 §0)
6. **Both Gate-0 protocol families applied** and recorded (G0 §1): the search table with dispositions, the "not read" list with reasons, and the source-weighting table.

## Gates

| Gate | state | model | evidence |
|---|---|---|---|
| **0** — research | **DONE 2026-10-10** (this document; Q1–Q5 to Francesco) | Sonnet | `docs/gate0_research.md` |
| 1 — specification + ADR-0076 draft | not started; waits for Q1–Q3 | Sonnet (Opus for Gates 2–3 only if Q1 (b)) | `specs/line_profile.md`, `docs/adr_0076.md` |
| 2 — architecture review (blind) | not started | Sonnet (R0534's precedent) | `docs/gate2_blind_review_*.md` |
| 3 — implementation | not started; after Francesco ratifies the ADR (§6.3) | Sonnet | `tests/`, `src/`, `docs/gate3_implementation_notes.md` |
| 4 — validation (Francesco's sitting, then the reading) | not started; a sitting is owed, run sheet in Italian before it | Sonnet | `docs/gate4_board_sitting.md`, `tests/target/` |
| 5 — freeze | not started; register rows per G0 §8 | Sonnet | this document; `SMP_SUBSTRATE_MILESTONE_STATE.md` |

## Questions for Francesco

**Q1 — Where do the two per-line stamp sites live?** The replay and Paula's process are called by the bus inside the step, so per-line `D` and `B` cannot be taken from the HAL without interposition. (a) **E-PROF-style macros at two call sites in `src/machine/am_bus.c`, under a named, expiring exception E-LPROF** (OFF: the model's objects are unchanged); (b) HAL-only link-time interposition (`--wrap`), with `am_denise.c` and `am_paula.c` built outside LTO in the profile image (no model-file edit; changes the code measured; silent no-op under the project's `-flto` without a check). **Recommendation: (a)** — it measures the code as shipped, follows a precedent you kept (E-PROF, "Q4 sì") and the wording of your R0536 Q5, and has a smaller failure surface; (b) is available if you want zero model-file change, at the price in G0 §4.3.

**Q2 — Does R0537 get its own ADR (proposed ADR-0076), and is Sonnet the model for Gates 1–5?** **Recommendation: yes to both** — a model-file exception is architecture (Manifest §6.3), so the ADR is yours to ratify before code; Sonnet, with a blind Gate 2 on Sonnet (R0534's precedent), because the release adds no CPU state and no cross-core mechanism. If you answer (b) to Q1, I recommend Opus for Gates 2–3 instead.

**Q3 — How much of the acceptance set does the sitting cover, and the capture length?** **Recommendation: State of the Art (two cold boots, decisive) + Capricorn One (one boot) + Workbench 1.3 (one boot)**, three kernels from one source (the diskette is a configure-time name), no pass threshold on the second and third — because Q4 of R0533 asks for "the heaviest phase of the acceptance set as measured". **A point you own:** Capricorn One's `$2000` phase is at fields 8,750–10,000 on the shipped code (R0500), t ≈ 175–200 s, beyond the ≤ 180 s capture rule (R-UART-RX-DAMAGE; onset observed at 215–235 s on the `t=` clock; R0536's two captures to `t=180s` showed none). **Recommendation: a capture to `t=205s` for that one boot, the run sheet keyed to the `t=` clock.**

**Q4 — The write side (R-BAR-WRITESIDE): in R0537, or only if it matters?** Measuring it extends R0536's worker (stores to a scratch buffer; amends ADR-0075 D8 and rule B3). **Recommendation: not in R0537; R0538 measures it only if the profile's `G` lies within the uncertainty band `δ` of the bar** — away from the bar it cannot change the decision (the read side's `C` is ≈ 0.43 % of the line; the bar asks ≈ 17.5 % of the line to leave core 0).

**Q5 — How is the profile's own cost kept out of `r`?** (a) calibrate it at boot on the board (R0536's `cal` pattern) and let R0538 subtract it (≤ 0.35 % of `cpl`, ≤ 0.004 on the bar); (b) a profile-off class in the shadow's schedule (a design change that would remove the A/A control, and whose noise, ±1,700 cycles a window, could not resolve a 100–400 cycle effect). **Recommendation: (a).**

## Register (proposed at Gate 0; applied at the freeze)

R-BAR-JOINT closes by design; R-BAR-RECSIZE and R-BAR-PAULA close with the bus-side sizes; R-BAR-WRITESIDE stays open (owner R0538, trigger per Q4); R-BAR-SCHED, R-BAR-HEAVIEST, R-BAR-SERIAL updated (the profile's own cost is a second ON-everywhere bias); R-DN6 gains its first board attribution; E-LPROF created (if Q1 (a)). Detail: `docs/gate0_research.md` §8.

## Francesco's answers (2026-10-10)

His words: *"R0537: Q1 a, Q2 sì, Q3 sì (t=205s per Capricorn), Q4 no, Q5 a"*.

- **Q1 (a).** The two per-line stamp sites go in `src/machine/am_bus.c`, as E-PROF-style macros under a named, expiring exception **E-LPROF**. They are OFF by default, and with them OFF the model's objects are unchanged.
- **Q2, yes.** R0537 gets its own ADR, proposed **ADR-0076**, which Francesco ratifies before any code. Gates 1–5 run on Sonnet, with a blind Gate 2 on Sonnet (R0534's precedent).
- **Q3, yes.** The sitting covers *State of the Art* (two cold boots, decisive), *Capricorn One* (one boot) and *Workbench 1.3* (one boot): three kernels from one source. **The *Capricorn One* capture runs to `t=205s`** on the `t=` clock, to reach its `$2000` phase. The run sheet is keyed to the `t=` clock.
- **Q4, no.** The write side (R-BAR-WRITESIDE) is not in R0537. R0538 measures it only if the profile's G lies within δ of the bar.
- **Q5 (a).** The profile's own cost is calibrated at boot on the board, in R0536's `cal` pattern, and R0538 subtracts it.

**Next: Gate 1**, ADR-0076 and the specification.
