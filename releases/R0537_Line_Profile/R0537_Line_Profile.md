# R0537 — Line Profile: the per-line cost of the bus process and of Denise on the board, in the barrier instrument's image

## Revision 2 — what changed, per condition (Gate 2 attempt 1, 2026-10-10)

The blind Gate 2, attempt 1 (the `gate-architecture-review` subagent on Sonnet 5.5, Francesco's Q2) returned **PASS WITH CONDITIONS**, no BLOCKING defect (`docs/gate2_blind_review_1.md`, recorded verbatim at `17868778`). **Revision 2** of `docs/adr_0076.md` and `specs/line_profile.md` applies C1–C8 and the minor notes; each has its own table. This document records the result at release level. Nothing is ratified and nothing in `src/`, `include/`, `tests/`, `tools/`, CMake or `docs/adr/` was edited.

| condition | applied as | ADR / SPEC |
|---|---|---|
| **C1** grammar check | R0537's checker **re-implements R0536's rules** with ` lp:` allowed after ` bar:`; "includes" and "must satisfy all three" dropped; LT9's goldens are the proof | Amends 3, 4, D7 / §3.1, LT9 |
| **C2** LP13 | the caller set re-derived from the real K-LP ELF (outside `smp_lprof.c`: `bus_den_process*`, `bus_pa_through*`, `kernel_main`); tail `b` accepted; the `mov w0` kind check survives tail calls; SPEC §4.2 item 3 fixed; run by `docs/prototype/lp13_probe.py` on a fresh scratch build (holds; two negative controls fail) | Context 13, R-LPROF-INLINE / LP13, §4.2 |
| **C3** cadence | the measured figures: 46.0 steps a line, 4.52 Paula spans a line, drain ≈ 1.44 a line, ≈ 15–16 serialising reads, **κ ≈ 0.85–1.0 % of the line, ≈ 0.011 on the bar [inferred]**; the sitting prints the true counts; the harness `host_lprof.c` now scripts the measured cadence | D3.3, D6.2, Alternative 3, limit (b) / §0.6, §0.8, §3.2, LT1 |
| **C4** ratified text | ADR-0075 **D9** and **D1.3** annotated (Amends 5a, 5b); the ADR's list and SPEC §8 agree | Amends / §8 |
| **C5** citations, boundaries | the header listing cites E-PROF's header, ADR-0066 A1.D8, Manifest §14.4, §15.7 (not ADR-0008); a "Boundaries touched" section (§6.3, §14.2/§14.4, §15.7, §16.3, E-PROF's class tag as the precedent of the by-value reads); the patch regenerated for that one comment line | Context 4, new section / §0.10, §2.2 |
| **C6** register | rows R-LPROF-RESIDUAL, -COLD, -ATTRIB, -BESIDE, -POOL (owner R0538, trigger the go/no-go computation) and R-LPROF-OPAQUE for the new limit (i) (the opaque calls constrain the compiler: ON code is not OFF code plus four calls, with its bearing on Q1 (a)); the attribution convention is SPEC §0.16 | Register, limits / §0.16 |
| **C7** relations | LT11: `n` equals the barriers, `ro` = 1; D5.1: the per-class equality is exact only when `ro` = 0 | D5.1 / §4.2 item 6, LT11 |
| **C8** `pr` edge | unpaired lines counted explicitly: `u = Σn − pr`, `ro − 1 ≤ u ≤ ro + 1` | D9 / L4, §4.1, LT3 |

**Verified again for revision 2**, on a fresh scratch clone of `main` at `17868778` (Arm GNU 15.2.1; nothing in the repository's code trees edited): OFF `kernel8.img` and `.elf` of plain, Kickstart bench, K-SMP and K-SMP-FAULT equal the table of SPEC §4.2 item 1, and **K-BAR is `509263cdb185540a07b113dbace1533ffe63e094786ab2562e306e47bca20a00`** (R0536's frozen sitting image); K-LP is 949,724 bytes (`789f3c15…`); the hash stream ON = OFF over 46,800 barriers (`a14edff66dd515c2`), the control differs (`d5002fc09074f4fe`); the harness: 0 mismatching bins over 4 × 3,129 pairs.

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
| 1 — specification + ADR-0076 draft | **DONE 2026-10-10** (Sonnet; ADR-0076 PROPOSED, release-local; the specification; a scratch prototype); **revision 2 applied 2026-10-10** after the blind Gate 2, attempt 1 | Sonnet | `specs/line_profile.md`, `docs/adr_0076.md`, `docs/prototype/` |
| 2 — architecture review (blind) | **ACCEPTED 2026-10-10; ADR-0076 RATIFIED by Francesco** ("R0537: A-Q1 sì, A-Q2 no"; revision 2, `ea468342`; A-Q2 "no" read as option (a), Paula's used length not recorded). Attempt 1: PASS WITH CONDITIONS (C1–C8, no BLOCKING), applied as revision 2; no attempt 2 was asked for | Sonnet (R0534's precedent) | `docs/gate2_blind_review_1.md`; `docs/adr_history.md`; `docs/adr/0076-line-profile-and-e-lprof.md` |
| 3 — implementation | **NEXT** (the ratification commit applied no code: `src/`, `include/`, `tests/`, `tools/` and the CMake files are Gate 3's, as are the amended assertions of `tests/check_smp_barrier.sh` B1, B7, B11, B12 and `tests/check_component_observation.sh` R16 (a)) | Sonnet (Francesco's Q2) | `tests/`, `src/`, `docs/gate3_implementation_notes.md` |
| 4 — validation (Francesco's sitting, then the reading) | not started; a sitting is owed, run sheet in Italian before it | Sonnet | `docs/gate4_board_sitting.md`, `tests/target/` |
| 5 — freeze | not started; register rows per G0 §8 | Sonnet | this document; `SMP_SUBSTRATE_MILESTONE_STATE.md` |

## Gate 2 and the ratification (2026-10-10)

ADR-0076 revision 2 (`ea468342`) was **RATIFIED by Francesco 2026-10-10**: **"R0537: A-Q1 sì, A-Q2 no"**. **A-Q1 (yes):** the ADR as a whole, E-LPROF (D2) and the other five items put to him under Manifest §6.3 included. **A-Q2 ("no"):** the question was "do we record Paula's used length?" (option (a) = do not record it, the recommendation); his "no" is therefore **option (a)**: not recorded, R-BAR-PAULA stays decided, R15 (f) unamended, R-BAR-RECSIZE closes with Denise's exact `n` and `n_words`. The ratified ADR is `docs/adr/0076-line-profile-and-e-lprof.md`; the history is `docs/adr_history.md`. Applied in the ratification commit: annotations to ADR-0066 A1.D8, ADR-0057 D6.0, ADR-0074 D10, ADR-0075 D1.3, D9, D10 and D11.2 and ADR-0072 D10; the milestone file's R0537 ledger row and register rows. Named, not edited: `tests/check_smp_release.sh`, `tests/check_pmu_confinement.sh`, R15 (f) and R18 of `tests/check_component_observation.sh`, ADR-0072 D9, Roadmap `:306`. **Gate 3 is next, on Sonnet; no code is written yet.**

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

**Next (updated 2026-10-10):** Gate 2 is accepted and ADR-0076 is RATIFIED (see "Gate 2 and the ratification"); Gate 3 is next.

## Gate 1 (2026-10-10, Sonnet)

**Written:** `docs/adr_0076.md` — ADR-0076 *The per-line profile and its model-file exception E-LPROF*, **PROPOSED, release-local, revision 2** (revision 1 at Gate 1; not ratified: Francesco's words above are decisions on Gate 0's questions, not a ratification); `specs/line_profile.md` — the implementable specification (revision 2); `docs/prototype/` — non-normative evidence: `gate1_scratch.patch` (7 files, 554 added lines, none removed, `git apply --check` clean on `main`; regenerated in revision 2 for one comment line), `host_lprof.c` (the accounting through its seam; revision 2: the measured cadence), `det_proto.c` (the machine's barrier-hash stream ON against OFF), `lp13_probe.py` (revision 2: rule LP13 run on a K-LP ELF), `check_docs.py` (the citation and count checker, rc 0). **Nothing in `src/`, `include/`, `tests/`, `tools/`, `docs/adr/` or CMake was edited; nothing was committed; nothing was run on the board.**

**What was found by building it** (all [prototype], SPEC §4.2):
- **OFF identity holds and is provable**: plain, Kickstart bench, K-SMP, K-SMP-FAULT and K-BAR `kernel8.img` and `.elf` are byte-identical to the base's; **K-BAR rebuilt from `main` equals R0536's frozen sitting image `509263cd…20a00`**; `am_bus.c` compiled without LTO is byte-identical and its preprocessed token stream is equal. The LTO object of `am_bus.c` is *not* byte-identical across two trees (it embeds the source path), so the proof is the image and the non-LTO object, not the object hash G0 had suggested.
- **The model's footprint is seven lines** in `src/machine/am_bus.c` and one new header; under `-O3 -flto` the stamp calls bracket the inlined replay and Paula's process.
- **The accounting is exact** on a scripted machine (0 mismatching bins over 4 × 3,129 pairs); **the machine does not notice**: the barrier-hash stream of 150 fields of Kickstart 1.3 is identical ON and OFF (46,800 barriers), and a provider that writes the machine changes it (the oracle can see the failure it claims).
- **Five assertions of two ratified checks are false by design** and must be amended (named in ADR-0076 Amends 6–7): `tests/check_smp_barrier.sh` B1, B7, B11, B12 and `tests/check_component_observation.sh` R16 (a). Everything else passes, R0535's 30 rules included; the boot-image check on K-LP: 40/0.
- **Corrections to Gate 0** (SPEC §0; revision 2 adds §0.16): `H^model` is not stamped; the `e`-histograms are for the OFF classes pooled, 192 bins over `[−8,192, +16,384)` with exact under/overflow sums; the profile's cost was estimated 0.4–0.6 % (not ≤ 0.35 %), ≤ 0.007 on the bar — **revision 2, with the measured cadence: 0.85–1.0 % and ≈ 0.011 on the bar [inferred]**; the three kernels' `.text` is **not** byte-identical (only its disassembly with address operands masked is); Paula's used length is not recorded and **R-BAR-PAULA does not close** (A-Q2); four of Gate 0's citations were off or wrong (the refusal at `am_bus.c:1305`, `src/hal/rpi4/CMakeLists.txt:437` and `:362-371`, "ADR-0008 sanctioned E-PROF").

**Counts:** 13 structural rules (LP1–LP13), 48 structural mutants; 11 unit and live tests (LT1–LT11), 13 unit and live mutants; 61 mutants in all.

**Questions for Francesco** (ADR-0076, "Decisions for Francesco"): **A-Q1** ratification of ADR-0076 and its Amends list (the items that are specifically his under §6.3 are listed there); **A-Q2** whether Paula's used record length is recorded (recommendation: no).

**The sitting outline** (SPEC §6): four boots of three kernels from one source — *State of the Art* twice (to `t=180s`), *Capricorn One* once (to `t=205s`), *Workbench 1.3* once (to `t=180s`); the stop keyed to the `t=` clock; the validity-only pass rule L1–L7; three predictions (Denise's share 20–40 %; fewer than 5 % of lines with Denise critical; the shadow's cost landing in `B`); the Italian run sheet is Gate 4's.
