# R0519 — Scanline Skeleton, step 3: Paula's output stage detached

**FROZEN 2026-10-03.** Opened the same day at Gate 0, after R0518's freeze. Manifest v2.1 §17.3
(Paula's output is a line-granular process); ADR-0063 D1 (4) and D2 (c);
Roadmap v2.1 §9B *Scanline Skeleton* ("**Paula's output** detached: the
output stage (mix, filter, sink) fed by the channels' output samples and
volumes the bus process publishes at every 64th colour clock", line 290). Decision 5 of R0516's seven: **ADR-0067, Paula's output**,
drafted by this release and taken through a blind Gate 2 before Gate 3.

## What this release does

1. **The channel state machines stay in the bus process** (ADR-0063 D1 (4),
   §15.6): period counters, byte selection, `AUDxIR`, their reading of
   `INTREQ`, `DMACON` and `ADKCON`. DMA requests and interrupts depend on
   them, so they have one owner.
2. **The output stage moves**: `am_chipset_audio_output`'s volume clamp and
   side map, the mix, ADR-0045 Amendment A1's filter with its state, and the
   sink's sample. At every 64th colour clock the bus process appends the
   stage's inputs to a per-line record, and Paula's output computes the
   sample from them with the Reference's arithmetic, delivered by the end of
   the step that executed the tap (the cores schedule is left to *Components
   on Cores*).
3. **Nothing else moves.** The hash gains the record's digest; the filter
   state remains outside the hash, as ADR-0063 D2 (e) already had it.

## Gate 0 findings (2026-10-03)

- **The stage's inputs are eight values per cadence clock**: the four
  channels' `aud_outsample[x]` (int8) and `aud_vol[x]` (raw, clamped at the
  stage as `min(v & 0x7F, 64)`, ADR-0045 D2/D3). The volume is read live at
  the cadence clock, so the record carries the raw register value at that
  clock (`am_chipset.c`, `am_chipset_audio_output`).
- **The stage's only state is the filter's** (`aud_flt_bq[2][2][4]`,
  `aud_flt_op[2][2]`, 80 bytes), zeroed by `am_chipset_reset` (ADR-0045 A1.D4), which runs on a machine
  reset and on the `RESET` instruction (ADR-0063 D2 (c)). The mix and the clamp
  are stateless. Paula's output has no machine-visible output: nothing it
  computes is read by the bus process, so there is no merge (contrast
  Denise's collision delta).
- **Cadence**: `cck % 64 == 0`, tested after the chipset tick, at most four
  times per 227-clock line (`am_bus.c`, `enter_one_cck`). `cck` rewinds at a
  machine reset, so the cadence restarts with it, exactly as in the
  Reference.
- **The golden field partition is by step boundary** (corrected after
  blind Gate 2 attempt 1, whose finding 1 showed the first reading wrong
  and its citation not carrying the claim). The exporter's `on_frame` only
  sets a flag (`tools/refexport/refexport.c:145`); the F line is written and
  the audio hash and count reset after `am_machine_step` or
  `am_machine_line` returns (`refexport.c:313–336`). Every sample delivered
  during the step containing the wrap belongs to the closing field, taps
  after the wrap clock included. For the exporter, Paula's samples must therefore
  be produced and delivered by the end of the step in which
  `am_machine_line` returns: ADR-0067 processes the open record's prefix at
  the end of every step on the host.
- **The board's audio controller samples between steps** (found by blind
  Gate 2 attempt 5): its elastic controller reads the queue once per field
  in `gov_present_and_track` (`src/hal/rpi4/main.c`;
  `am_audio_rpi4_elastic_field`, `am_audio_rpi4.c`), reached from the guest
  loop's `on_field` (`ks_field`, `gov_field_paced` or `gov_field_measure`),
  which the loop calls after the step whose frame changed
  (`src/hal/rpi4/guest.c`); the board has no barrier. ADR-0056 A3.5's bound
  rests on the tap having produced up to the beam's `cck` there, so every
  tap's sample must be delivered by the end of its own step: ADR-0067 has
  Paula process the open record at the end of every step on the host, which
  ADR-0067's clause (b) admits (D3), extending ADR-0066's rule for closed
  records.
- **The sink's interface is unchanged** (`am_audio_sink.h`,
  `on_sample(ctx, left, right)`), but its call site and timing move, which
  amends ADR-0046 D2 and ADR-0046 D6 (R0438 condition C7) (ADR-0067 §Amends).
- **Shared code**: Paula's record can share Denise's serial, stamps and
  reset appends (ADR-0066 D1), her close at the line's end (ADR-0066 D2) and
  the record pool (R0518 `specs/denise_process.md` §8), since both are line
  records of the same bus process.

## Gates

| gate | state |
|---|---|
| 0 | **DONE 2026-10-03** — the findings above |
| 1 | **DONE 2026-10-03** — ADR-0067 drafted (`docs/adr/0067-paula-output.md`), now at revision 12; `specs/paula_output.md` follows the current revision |
| 2 | blind Gate 2 of ADR-0067: attempt 1 **FAIL** (1 blocking — the field partition is by step boundary, and Gate 0's citation did not carry its claim; 8 conditions, findings 2–9 (the review's verdict line says nine) — `docs/gate2_blind_review_1.md`), applied as **revision 2**; attempt 2 **FAIL** (2 blocking — two citations to ADR-0066, one carrying part of its claim and one none; 5 conditions — `docs/gate2_blind_review_2.md`), applied as **revision 3**; attempt 3 **FAIL** (1 blocking — R-PA2 misstated Manifest §36.2; 6 conditions, among them a latent R0518 defect: a trailing reset-only digest discarded, now R-DN7 — `docs/gate2_blind_review_3.md`), applied as **revision 4**; attempt 4 **FAIL** (3 blocking — three citations; 5 conditions, among them the §28.3 approval for R-DN7's correction — `docs/gate2_blind_review_4.md`), applied as **revision 5**, every citation checked against its source; attempt 5 **FAIL** (1 blocking — ADR-0056 cited as a channel-state-machine ADR, inherited from ADR-0063 D1 (2); 5 conditions, among them the board's per-field audio controller, which needs delivery at every step boundary, and R0518's frozen test, which needs its signatures kept — `docs/gate2_blind_review_5.md`), applied as **revision 6** (per-step production; Paula's entries inside the line record), whose per-step production was withdrawn before review on a strict reading of §17.3; **revision 7** returned production to the barrier and amended ADR-0056 A3.5; attempt 6 **FAIL** (1 blocking — the strict rule was applied inconsistently, and ratified ADR-0066's equivalence rule admits per-step production on the host — `docs/gate2_blind_review_6.md`), applied as **revision 8**: one rule (ADR-0066's), per-step production on the host, the open record only at barriers on cores, ADR-0056 untouched; attempt 7 **FAIL** (1 blocking — the rule attributed to ADR-0066, which states it only for closed records — `docs/gate2_blind_review_7.md`), applied as **revision 9**: the rule in three clauses, each with its source; attempt 8 **FAIL** (1 blocking — the release document still credited the open-record read to ADR-0066; 6 conditions, most on the cores provisions — `docs/gate2_blind_review_8.md`), applied as **revision 10**: the single-threaded schedules only (the Skeleton is single-core by Roadmap), cores passed to *Components on Cores* as C-0067-CORES, Decision (3) withdrawn from this ADR; attempt 9 **FAIL** (1 blocking — ADR-0066's method described as comparing against "a schedule that reads only published state", which ADR-0066 does not say; 5 conditions — `docs/gate2_blind_review_9.md`), applied as **revision 11**: Decision (1) now names clause (b) as the Skeleton's reading of §17.3 on one thread; attempt 10 **PASS WITH CONDITIONS** (2 conditions — Decision (1)'s framing, `am_bus_den_wait`'s delivery — 11 notes, `docs/gate2_blind_review_10.md`), applied as **revision 12**; **RATIFIED by Francesco 2026-10-03** ("ratifico l'ADR-0067"), amendments annotated inline in ADR-0046/0045/0064/0063/0066 and R0518's spec, history in `docs/adr_history.md`; Decision (2), the §28.3 inclusion of R-DN7's two corrections, **approved by Francesco 2026-10-03** |
| 3 | **DONE 2026-10-03** — escalated under the Gate Model Policy (`gate-new-mechanism-implementation`, Opus); `docs/gate3_implementation_notes.md`: `am_paula.c`/`am_paula.h`, Paula's entries in the line record, production at the record's close, at the end of every step, at attach/detach and at the end of a reset, the persistent reset-only list (R-DN7's two corrections), the sweep of 22 shared determinism suites (ADR-0067 named ten; the other twelve would have lost the filter's coverage silently), the structure checks rewritten and mutation-tested (7/7 caught); `am_machine_t` 1,484,184 → 1,485,952 bytes (+1,768, predicted then measured; disk-block offsets unchanged); board image `r0519-bench`, boot check 40/0, 880,548 B. Observed: the entry bound is 8 in practice, not ADR-0067's 9 (a fourth RESET instruction always carries its step past the line's end); the cap of 16 is unaffected |
| 4 | **DONE 2026-10-03** — `logs/r0519_acceptance.log`: **ε = 0 on all three titles** — F lines identical to golden (12,800 / 12,000 / 6,000), audio hash and sample counts included; Oracle `frames` and `progress --epsilon 0` PASS; barriers identical across two runs (3,993,600 / 3,744,735 / 1,872,000); `test_paula_output` 55/0 (its comparison scenarios byte-identical against the Reference); R0518's frozen suite 35/0 unchanged; ctest 189/189; `verify` PASS. **Cost, solo** (Capricorn One, two pairs): 48.69 s → 57.44 s (+18.0 %) and 48.81 s → 57.40 s (+17.6 %) against the Reference, about a point above R0518's +17.0 % from an earlier session (cross-session, approximate) — R-DN6 |
| 5 | **FROZEN 2026-10-03** |
