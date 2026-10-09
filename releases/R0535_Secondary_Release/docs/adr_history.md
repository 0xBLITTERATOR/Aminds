# ADR-0074 — Gate 2 history (moved out of the ratified text)

The ratified text is `docs/adr/0074-secondary-core-release.md` (RATIFIED by Francesco 2026-10-09). This file keeps what the clean ADR does not carry: the review attempts and their dispositions, the model in force and the ratification. Written 2026-10-09 at ratification. The release-local draft is `docs/adr_0074.md` (revision 2, commit `c9b18b51`), which keeps the per-revision change table; revision 1 is `48c0933e`. Precedent: `releases/R0532_Window_Copy/docs/adr_history.md`.

**Rule-14 note (model).** Gate 0 ran on **Opus** (a recorded deviation from the Gate Model Policy's Sonnet default for Gate 0, `R0535_Secondary_Release.md`); Gate 1, revision 2 and the recording of the ratification ran on **Sonnet 5.5** (`claude-sonnet-5-5`); the blind Gate 2 attempt 1 ran on **Opus 5.5** (`gate-architecture-review`, rule 13). Gates 3 and 4 are Opus (rule 13). No fallback was observed.

| attempt | revision reviewed | verdict | what changed in response |
|---|---|---|---|
| 1 (blind, Opus 5.5, 2026-10-09) | 1 (`48c0933e`) | **PASS WITH CONDITIONS** - BL-1, BL-2, BL-3; C1-C12; m1-m10 (`docs/gate2_blind_review_1.md`, recorded at `626813e5`) | revision 2 (`c9b18b51`): **BL-1** the ESR EC rows excerpted from PDF p8640-8642 and p8714; **BL-2** R0460's `pmu_instrument.md` §7 named in the Amends list, the guard's header and PASS message with its allow-list; **BL-3** Francesco's Q1 answer recorded as a narrowing, core 0's FP deferral named, A-Q3 asked; **C1-C12, m1-m10** as the draft's "Revision 2" table lists (29 structural rules, 53 mutants) |

No second blind Gate 2 attempt was asked for. As with ADR-0072 A1 (ratified after a PASS WITH CONDITIONS was applied, `releases/R0532_Window_Copy/docs/adr_history.md`), revision 2 was put to Francesco as the text he ratifies directly (A-Q2 said that whether it needed an attempt 2 was the Gate 2 owner's call and the document did not decide it).

## Francesco's decisions

- **Gate 0's questions Q1-Q6, 2026-10-09:** *"R0535: Q1 A (solo kernel speciali, FPU solo sui core rilasciati), Q2 sì, Q3 sì,4 sì, Q5 tieni, Q6 sì"* (the basis of D1, D5, D6, D10, D11 and D3 step 7; Q1 a narrowing of his R0533 Q3, BL-3).
- **A-Q1, 2026-10-09,** given while attempt 1 was running: *"A-Q1: sì, aggiungi smp_entry.S alla whitelist"*. `src/hal/rpi4/smp_entry.S` joins `tests/check_pmu_confinement.sh`'s `ALLOWED` list, with the script's header and PASS message; applied at Gate 3.

## Ratification

Ratified by Francesco on **2026-10-09** with the words **"atifico ADR-0074, A-Q3 a"** (revision 2, commit `c9b18b51`). **The first letter "r" of "ratifico" was lost in transmission; the words are recorded as received**, as "hiudo Independent Components" was. They ratify the ADR as a whole (D1-D12; Amends/Annotates items 1-9) and answer **A-Q3 (a)**: core 0's FP/SIMD enable stays inside *SMP Substrate*, owned by the release that flips `AMINDS_SMP` on by default (R-SMP-FLIP). No Roadmap item moves.

**Where it was applied** (recorded here; the commit is local, not pushed, not tagged):
- `docs/adr/0074-secondary-core-release.md`: the ratified text (Status, Context, Decisions D1-D12, What does not change, Amends/Annotates, Alternatives, Register, and the questions as *Decisions* with his answers; the per-revision change table stays in the draft).
- `docs/adr/0008-bare-metal-bootstrap-hal-boundary.md`: two annotations at the end (the EL2 path for cores 1-3, Amends 1; the missing ADR-0057 D2.5 note, Amends 2, **closing R-0008-D25**).
- `docs/adr/0057-image-layout-policy.md`: annotated in place at D2.5 (the clear on each released core; the guard's third file) and D6.0 (`[SMP]` lines and ` smp=` field in ON images only).
- `docs/adr/0073-smp-substrate-sources.md`: the register row "Park-and-release protocol confirmed on silicon" annotated (R0535's sitting is that sitting; closes at Gate 4 if P1 holds; **not closed here**).
- `releases/R0460_Image_Layout_Policy/specs/pmu_instrument.md` §7: the confinement-check sentence annotated in place (the third file); the frozen release's text is annotated, not rewritten.
- `SMP_SUBSTRATE_MILESTONE_STATE.md`: the standing constraint annotated in place (core 0's FP owned by R-SMP-FLIP); the R0535 ledger row; R-PROBE-FRAGMENT, R-PROBE-ABORT and R-0008-D25 updated; a new section carries R-SMP-FP0, R-SMP-FLIP, R-SMP-EL2TABLE, R-SMP-COMMENTS, R-SMP-MAPCOUPLE, R-SMP-ASYNC, R-SMP-STACKSIZE, R-SMP-TIMEOUT.
- **Named, not edited:** `Aminds_Strategic_Roadmap_v2.1.md:302` (the Roadmap is non-normative and is edited only by Francesco's revision; under A-Q3 (a) nothing in it moves).
- **Not touched** (Gate 3's): `tests/check_pmu_confinement.sh` (allow-list, header `:2-4`, PASS message `:30`), `tools/`, `src/`, the CMake files, `boot.S`, `mmu.*`, `link.ld`, `reference/`. The code is not written; Gate 3 is next, on Opus.

**Guard finding resolved, 2026-10-09: Francesco's decision "guardia: a".** At Gate 3 `tests/check_pmu_confinement.sh` failed on `smp_layout.h`, `smp_rpi4.h` and `smp_rpi4.c`. Its case-insensitive pattern matches `mdcr_el2` where these files use it only as a record field (`SMP_E_MDCR_EL2`, `e_mdcr_el2`) and as the `[SMP]` line's output token `" mdcr_el2="`. None of them accesses the register. Option (a) was applied:
- the three files are added to the guard's `ALLOWED`;
- new rule **R29** in `tests/check_smp_release.sh` forbids any `mrs`/`msr` naming a PMU register in those three files, using the guard's own `PAT`. The confinement therefore still holds, checked another way;
- new mutant **M50** (an `msr mdcr_el2` in `smp_rpi4.c`) is killed by R29.

Results:
- structural check: 30 rules, 0 failed, on the K-SMP objects;
- mutants: **54 of 54 killed**;
- host `verify` on `build-r0535-host-rel`: rc 0, **31,272 `[PASS]`, 0 `[FAIL]`** (`logs/r0535_guard_a_verify.log`).

No source under `src/` changed, so the three kernels stand as built.
