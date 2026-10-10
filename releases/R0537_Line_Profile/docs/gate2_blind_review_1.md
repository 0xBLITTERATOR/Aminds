# ADR-0076 (R0537) — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent on **Sonnet 5.5** (Francesco's Q2), blind, on 2026-10-10 against Gate 1 at `40e68e50`. Recorded verbatim (the reviewer has no Write tool).

---

# Gate 2 Architecture Review — R0537 Line Profile (ADR-0076, PROPOSED, and its specification)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`). This is Francesco's Q2 arrangement of 2026-10-10: a blind Gate 2 on Sonnet, following R0534's precedent. I observed no fallback and made no model substitution. The review is blind. I read the code, not the documents' conclusions, and rebuilt every claim I could. All my scratch work is in `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2/` (clones `base/` and `patched/`, builds in `out/`). I touched nothing else.

## Verdict: PASS WITH CONDITIONS

I found no BLOCKING defect. This is my recommendation for Francesco's approval, not a gate-pass. The conditions C1–C8 below are text and rule corrections. None can let the sitting pass something it should not, and none breaks a ratified rule. C1, C3 and C4 are the ones Francesco should see before he answers A-Q1. A-Q2 (option a, not recorded) is sound.

## What is genuinely new

- **A second model-file exception.** E-LPROF is the second named exception of E-PROF's shape, in a second model file. E-PROF (ADR-0066 A1.D8, Decision Q4) sits inside Denise. This one sits in `am_bus.c`, on the bus core's path and inside `am_machine_step`.
- **Values pushed out of the model.** The model hands four model-owned scalars (`reset_only`, `n`, `n_words`, `serial`) to the platform at each line, from inside the clock.
- **A HAL wrapper around the display sink.** It is the first invocation of the sink outside `src/machine`, so R16 (a)'s closed list changes.
- **Amended ratified checks.** Five assertions of two ratified structural checks change (R0536's B1, B7, B11, B12 and R16 (a)).

Everything else is a variation the project has already resolved: the OFF-default option on R0536's option, the `-fno-lto` HAL unit, the console convention, the calibration pattern.

## Boundaries touched

The ADR does not run this evaluation itself. It only cites Manifest §6.3. This is mine.

| Boundary | How it is touched | Reading |
|---|---|---|
| §6.3 Architectural Authority | Model-file edit plus a header in `include/aminds/`. | Handled correctly: draft only, nothing applied, A-Q1 puts the items to Francesco. |
| §14.2 / §14.4 HAL | The model declares four functions; the HAL provides them. | Same direction as E-PROF's `am_engine_prof_now`. |
| §14.3 No Leakage | OFF is identical. | Holds. |
| §15.7 State Visibility | "Observation must not modify execution behavior… deterministic with or without diagnostic tools." | This is the on-point principle, and the ADR never cites it. The proof is in LP1, LP7 and LT11 (see Check 2). |
| §15.6 State Ownership | Nothing is written into a model object. | Holds. |
| §16.3 No Hidden Coupling | HAL global state is mutated from inside model execution. | A disclosed, named exception with an expiry, as E-PROF is. |
| §4.4 | Timing changes, state does not. | Holds. |
| ADR-0072 D9 | The driver's reads. | Correctly "named, not changed". |

The nearest ratified class for the by-value reads is E-PROF's call-site class tag. The `am_engine_profile.h` header says each call is tagged "with a small CLASS computed at the call site from the machine state BEFORE the call". The ADR does not cite this precedent and presents the reads as novel. It should cite it and state that this admits a "scalar push" for E-LPROF only. A-Q1 (ii) already puts the reads to Francesco.

**On the Manifest §7.3 priority order.** I evaluated against §7.3 as written in this repository, not the ordering in the task brief. The instrument sits at Architectural Correctness. Performance is not touched in any shipped image. K-LP costs about 1 % of the line (see C3). Reproducibility is protected by OFF identity.

**On a new ADR.** ADR-0076 is warranted. A model-file exception plus five amended assertions is §6.3 territory.

## Verified true (re-run on my own scratch trees)

**OFF identity.**
- I built the plain, Kickstart bench, K-SMP, K-SMP-FAULT and K-BAR images on `base` and `patched`.
- The `kernel8.img` and `.elf` hashes are equal in all five pairs and match the spec's table.
- K-BAR is `509263cdb185540a07b113dbace1533ffe63e094786ab2562e306e47bca20a00`, which is R0536's frozen sitting image.
- `am_bus.c` compiled with the project flags and `-fno-lto` is byte-identical (`84be3d25…`), and its token stream is equal.
- The ON object references exactly the four `am_lprof_*` symbols.

**K-LP image.**
- `kernel8.img` is 949,724 bytes and `789f3c15…`, as the spec says.

**Patch size.**
- Seven added lines in `am_bus.c`, none removed.
- 554 added lines in total (27+15+28+7+51+41+385), none removed.
- The spec §2.2/§2.4/§2.5 listings equal the scratch files byte for byte.

**Refusals.**
- The six refusals fire in scratch configures.

**Hash stream (det_proto.c).**
- OFF: `barriers=46800 fold=a14edff66dd515c2`.
- ON, with the real `smp_lprof.c` as the stamp provider: identical.
- Positive control (`DET_CORRUPT`, a provider that flips a bit of `cpu.pc`): `d5002fc09074f4fe`. The oracle can see a write to hashed state.

**Arithmetic (host_lprof.c).**
- 0 mismatching bins over 4×3,129 pairs.

**Citations and counts.**
- `check_docs.py` returns rc 0.
- I confirmed the file:line citations that carry claims, among them `smp_bar.c:524-535`, the CMake refusal at `:437-439`, the `check_*` line numbers, and ADR-0066 `:325` and `:432`.
- Counts are true: LP1–LP13, MS1–MS48 (I summed the table: 5+5+2+5+4+3+4+4+3+4+5+2+2 = 48), LT1–LT11, LU1–LU13, 61 in all.

**Existing checks.**
- `check_component_observation.sh` has exactly one failure, R16 (a).
- `check_smp_barrier.sh` fails exactly B1, B7, B11 and B12. B14 was not run because I gave it no K-SMP build directory.
- Every other `tests/check_*.sh` returns rc 0.
- R0535's 30 rules pass 0-failed on K-LP.
- `check_pmu_confinement.sh` passes unedited.
- `check_rpi4_boot_image.sh` ran against the K-LP ELF and image. It was an end-of-output check, and the tail showed only the embedded-guest-image passes. I did not confirm the "40 PASS, 0 FAIL" figure.

**Placement in `am_bus.c` (Check 1).**
- The brackets enclose the inlined bodies in the K-LP ELF.
- `bus_den_process` has no return.
- `bus_pa_through` has its returns after `PAULA_END`.

**R0538's formula (Check 4).**
- The algebra is correct. `G ≥ 100/r` reduces to `T̄ ≤ 96,450`, since `100/r = S/96,450` and 64.0 µs × 1.507 GHz ≈ 96,450.
- Stall bins are correct: the underflow bin is exactly 0 for `x ≤ 8,192`, and the overflow bin is exact through its sum.
- Defining `r` from OFF-class `cpl` matches R0536 Gate 4's ratified reading (§9.5, R-BAR-HEAVIEST).
- Closure L3: `ΣI + ΣD'` telescopes to the replay-end to replay-end time, a separate stamp from the field-boundary read. It is a valid bookkeeping check for lines and the counted rule. It is not an oracle for the B/P/R/H partition. The spec itself says so; Y3 is the cross-check for the partition.
- Window counts are right: 31 windows to `t=180s` and 36 to `t=205s`.

## BLOCKING

None.

## Conditions

**C1 — The K-LP grammar check, as specified, cannot pass a K-LP boot.**
- SPEC §3.1 and ADR Amends 3 and 4 say the K-LP checker "includes R0536's" check. They say a K-LP boot "must satisfy all three" checks, and that neither earlier script is edited.
- R0536's `check_log_grammar.sh` (lines ~236-246) requires `re.fullmatch(W1* W2* (BARF|BARV))` of the whole status tail up to ` fifo_empty_drains=`. A K-LP status line carries ` lp: …` after `dead=`, so it fails.
- R0536 documents the same thing about R0535's script, and R0536 re-implemented R0535's rules in its own script instead of including them. Its header says "copied verbatim… that script is not edited".
- Required: restate that R0537's checker re-implements R0536's rules, with ` lp:` allowed after `bar:`. Drop "includes" and "must satisfy all three". Make LT9's goldens the proof. LT9 would catch this at Gate 3 anyway, but ratification should not rest on it.

**C2 — The LP13 expectation and SPEC §4.2 item 3 do not match the actual K-LP ELF.**
- In my ELF the only callers of `am_lprof_span_*` are `bus_pa_through.lto_priv.0` (1 `bl` begin, 3 end calls: 2 `bl` and 1 tail `b`) and `kernel_main` (the drain, around `bl ks_drain`).
- `lp_on_line`, `lp_on_frame` and `smp_lprof_calibrate` do not call them. GCC inlines the span functions within the `-fno-lto` unit. I read `lp_on_line` and the stamps appear inline.
- LP13 lists those three as callers. SPEC §4.2 item 3 says span_begin is called from "the two wrappers", which is not true of the ELF this patch builds.
- Required: re-derive the set (outside `smp_lprof.c`: `bus_den_process*`, `bus_pa_through*`, `kernel_main`). State that the rule must accept tail `b`. The `mov w0` kind check also needs to survive tail calls.
- R-LPROF-INLINE covers this class of failure. This particular expectation is simply wrong.

**C3 — The stamp-cadence assumptions are wrong, so the cost estimate is too low by about 2×.**
- SPEC §0.6, §0.8 and ADR D3.3/D6.2 assume "about two" Paula spans a line and "1/32 of a drain span" a line. They estimate κ at 0.4–0.6 % and ≤ 0.007 on the bar. They also say "≈ 10 sites a line".
- I measured on the host (the det_proto loop, Kickstart 1.3, 150 fields): 2,154,851 steps over 46,800 lines is **46.0 steps a line**. The profile counted **np = 211,365, which is 4.52 Paula spans a line**. This follows from Paula's sync after every step that holds a 64-CCK TAP, as `machine_paula_idle` shows. With `DRAIN_EVERY = 32`, the drain span is about **1.44 a line**, not 1/32.
- That makes about 7 spans plus the D pair, roughly **15 serialising reads a line**. By my arithmetic κ is about 0.85–1.0 % and about 0.011 on the bar. This is an inference from R0536's 80-cycle pair, not a measurement.
- The calibration and the printed `np`, `nr`, `nh` measure the real value at the sitting, so the measurement is not harmed. The ratified numbers in D6.2 and R-BAR-SERIAL's "≈ 10 sites" should not be wrong.
- Required: restate with the measured cadence. Say the true count is printed by the sitting. Fix the harness script's cadence if it is meant to be representative.

**C4 — Ratified text changed or claimed named without being named.**
- **ADR-0075 D9.** It says "The caller is `smp_bar.c`, compiled `-fno-lto`… the empty-bracket calibration measures it." K-LP adds `smp_lprof.c` as a second caller. The ADR says "ADR-0057 D2 is named, not changed" but does not annotate D9. Add the annotation.
- **ADR-0075 D1.3.** It says B11 deletes every `#ifdef AMINDS_SMP_BARRIER` block and finds each base file. That is no longer true of the tree, because the `AMINDS_LINE_PROFILE` blocks in `guest.c` sit outside those blocks. Item 6 amends B11 but D1.3's text is untouched. Either annotate it or say item 6 covers it.
- **SPEC §8 versus the ADR's list.** SPEC §8 claims the ADR's Amends list names "ADR-0075 D1/D7.1". The ADR's list has D10 and D11.2 only. Make them agree.

**C5 — Citation and boundary hygiene.**
- The normative header comment in SPEC §2.2 cites ADR-0008 for "The model never reads a hardware counter itself". ADR-0076's own Context 4 says ADR-0008 does not mention an instrument. The E-PROF header carries the same wording. Cite what carries: E-PROF's header, ADR-0066 A1.D8, Manifest §14.4 and §15.7.
- Add the short "boundaries touched" paragraph. Name §15.7 and §16.3, and E-PROF's class-tag precedent for the by-value reads (see the table above).

**C6 — Disclosed limits without a register row (owner and trigger).**
- ADR "Disclosed limits" (c) B as residual, (d) a cold Denise core, (e) the R/H attribution convention, (g) a busy beside core versus a sleeping worker, and (h) pooled windows have no row.
- The convention of attributing spans to "the interval they fall in" departs from G0's "equal share" convention. It appears only in the ADR's limit (e), not in SPEC §0's departures table.
- Add one more disclosed limit. The opaque `am_lprof_*` calls constrain the compiler around the inlined replay, so ON code is not the OFF code plus four calls. This bears on the "measures the code as shipped" reason for Q1 (a).
- Required: rows with R0538 as owner and trigger "the go/no-go computation", or a sentence saying the existing rows cover them.

**C7 — LT11 and D5.1 state relations the prototype does not satisfy.**
- LT11 says `n + ro` equals the barriers seen. The prototype printed n = 46,800, ro = 1 against 46,800 barriers. The boot's reset-only record is stamped but is not a barrier.
- State the true relation: n equals barriers and ro equals 1.
- D5.1's "its `n` per class equals R0536's `lines` per class" is inexact, because `ro` is pooled. It is exact only when ro = 0, and L4 sums the classes.

**C8 — The L4 `pr` edge.**
- `Σn − ro ≤ pr` fails by 1 if a reset-only record and the unpaired line after it fall in different windows.
- Define the rule at window boundaries, for example by counting unpaired lines explicitly.
- `pr` is currently pooled across the whole window.

## Minor notes

- Y3 compares K-LP's B̄ difference with R0536's K-BAR `731.4/733.0`. That is a cross-image comparison, against the ADR's own "nothing is compared across images". It would be cleaner to use K-LP's own `xsv/lines + C`.
- LP8 requires the undefined symbols to be exactly `{am_pmu_rpi4_cycles_sync, memset, uart0_puts, uart0_tx_flush}`. That is codegen-dependent. LP13's `mov w0` kind check is also fragile under `-O3`. Both are correctly marked "fails loudly".
- The merge cost is in κ but not subtracted from B̄. It is about 10 cycles a line, which is negligible.
- The four argument loads are evaluated before the end read, so they sit inside `D'`. This is a few cycles.
- R0538's ratified model adds `X` after any stall. That is conservative by at most about `X` on critical lines. It is not R0537's to change.
- LP5 and LP6 pin a fixed base, as B12 does. Later releases that touch `src/machine` will need amendments, as is normal.
- **A-Q2.** R0533 said the R0537 sequence involved "an ADR-0057 amendment". ADR-0076 annotates D6.0 only. That is fine, and the ADR could say why.
- **Capricorn One to `t=205s`.** The capture sits about 10 s under R-UART-RX-DAMAGE's earliest onset. A larger print volume could move the onset. L7 and R-LPROF-PRINT cover that.
- **No board run.** Nothing was run on the board and none was simulated.

## Key paths

- `releases/R0537_Line_Profile/docs/adr_0076.md`
- `releases/R0537_Line_Profile/specs/line_profile.md`
- `releases/R0537_Line_Profile/docs/prototype/gate1_scratch.patch`
- `releases/R0537_Line_Profile/docs/prototype/det_proto.c`
- `releases/R0537_Line_Profile/docs/prototype/host_lprof.c`
- `src/machine/am_bus.c`
- `src/hal/rpi4/smp_bar.c`
- `src/hal/rpi4/guest.c`
- `tests/check_smp_barrier.sh`
- `tests/check_component_observation.sh`
- `releases/R0536_Barrier_Instrument/tests/host/check_log_grammar.sh`
- `docs/adr/0075-cross-core-barrier-instrument.md`

Absolute path of my scratch evidence: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2/`.
