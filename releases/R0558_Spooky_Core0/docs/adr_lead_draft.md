> **NOT PURSUED (2026-11-14).** His words, verbatim: *"R0558: L1 c0, L2 5, A3 a"*. **L1 (c0)** is the reading-only option the Opus Gate 2 attempt 2 named (`docs/gate2_lead_review_2.md`, B1): rule L is read as `lead_min_us >= -5000` in every 5 s window, `ratio=100`, `throttled=0` and his ear, on captures old and new, with the strict `late` still printed; **L2 = 5** (ms). So **neither (a) the governor lead, nor (c') the instrument-only second count, nor (b) is adopted: there is NO governor change and NO firmware for this.** ADR-0052 A3 is not written. The algebra and the simulation below stand as the record of why (c0) is the Smallest Correct Change. Reader: `tests/target/rule_l_reader.py`.

# The governor's lead - revision 2: the equivalence, and three options (DRAFT for Gate 2 attempt 2, 2026-11-14)

- **Status:** **DRAFT, revision 2** (Sonnet 5.5; R0558). Revision 1 was **BLOCKED** by the blind Gate 2 attempt 1 on Opus (`docs/gate2_lead_review_1.md`). Its core finding, B1, is accepted: **the lead of revision 1 is, in steady state, the same as counting only the fields more than 5 ms late.** His Q3 a was therefore answered on a false premise (Gate 0 said the lead was "the only item here that can make `late` zero" and "costs 5 ms of latency"); this page corrects it, and the question goes back to him (`docs/domande_ratifica.md`, Parte 2). **Nothing here is ratified, nothing is coded.** A blind re-read is the coordinator's.
- **What each option amends:** (a) ADR-0052 D1 (the pacing target) by a new Amendment A3; (c') ADR-0056 A3.5 / R0489's audio status window (a second count) and **his rule L** (its reading); (b) nothing. In every option: **ADR-0052 A2, "the governor bounds its lag", REFUSED by him 2026-09-29 (*"non ratifico, respingo tutte le ADR e le ultime due release"*), is not reintroduced** (no lag bound, no re-anchor on lateness, no abandoned time).
- **His words, verbatim.** *"R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"* (2026-11-14); **Q3 a** was "a governor lead of about 5 ms, rule L unchanged in words", asked on the premise corrected here. **Q4 a:** the audio ring stays as is. His standing goal: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*; rule L (2026-11-10, *"R0555: L sì"*): in every 5 s window `aw: late=0`, `ratio=100`, `throttled=0` and his ear hears no slow-down and no crackles.
- **Evidence:** `docs/research/r0558_core0/gate0_findings.md` (sections 1, 5.2, 6, 13, **14**); R0555's and R0557's sittings (`.../sitting_2026-11-14/r0555_f_spooky.log`, `r0557_f_spooky.log`); `docs/research/r0558_core0/evidence/lead_equivalence_sim.py` and `.out` (the review's simulation, reproduced: **mismatches 0**).

## Correction (recorded, as section 13 recorded the contention claim)

Gate 0 (section 5.2, section 11 Q3, section 6, the Italian L-Q3/L-Q4) said of the lead: that it is *"the only item here that can make `late` zero without a core 0 under B in every field"*, that it *"costs 5 ms of latency"*, that *"the picture and the sound are on time"* and that rule L stays *"unchanged in words"* while redefining `late` (Q3 (c)) *"moves a ratified definition"*. **All four are withdrawn.** The lead changes nothing he sees or hears in steady state; it changes only the count of `late`, exactly as "count only the fields more than 5 ms late" would; and an instrument that prints that count does it with no change to the pacing path.

## Context: what the governor does today (ADR-0052 D1; `src/hal/rpi4/main.c`)

- `gov_deadline(cck)` is the field's **absolute** deadline `D_k = t0 + (machine time) * freq / CCK_HZ_PAL`; `t0` is `now` at the first field after each `gov_prime` (`main.c:1264-1273`). **`t0` has no physical phase**: it is the instant the first field happened to end.
- `gov_field_at` reads the field's **lead** `D_k - c_k` (`c_k` the completion of the field's emulation) right after the controller's sample (`:1517-1520`), hands it to the audio instrument, and then the throttle waits until `D_k` (`:1522-1538`): `e_k = max(c_k, D_k)`, `c_k = e_{k-1} + w_k`.
- **`late`** (R0489, `audio_status_window.md`) = paced fields with `lead_us < 0`, the lead read before the wait.

## B1 - the equivalence, with the algebra

Option (a) moves the throttle's exit to `D_k - L`: `e'_k = max(c'_k, D_k - L)`. Call `d_k = e_k - e'_k`. By cases:
- both wait: `d_k = L`;
- neither waits: `d_k = d_{k-1}`;
- only today's waits: `d_k` lies in `(d_{k-1}, L]`;
- only the lead waits: impossible (it needs `d_{k-1} > L`).

So **`d_k` never decreases, is bounded by `L`, is reset to 0 by `gov_prime`, and reaches `L` at the first field after a prime in which both wait (a few light fields of the boot).** From then on, for the same per-field work, **every field completes exactly `L` earlier**: `lead'_k = lead_k + L`. Hence

> **`late'` (lead' < 0) = the number of today's fields with `lead < -L`.**

That is "count only the fields more than `L` late", with one addition: the whole trajectory is shifted `L` earlier against `t0`. **The shift is not observable:** `t0` has no phase; the scan-out (50.0 Hz against the machine's 50.08) drifts through every phase, so the flip core's repeats and drops have the same distribution; the audio controller brings the queue back to the same fill; input is human and is stamped by when it arrives.

**Simulation** (`evidence/lead_equivalence_sim.py`): 2,000 seeded runs, mean work 90-105 % of the line, 3 % Gaussian jitter, 1 % spikes of +16 %, a light boot. In every run, once the shift is established, `c' = c - L` field by field and `late' = #(lead < -L)`. **Mismatches: 0.**

**On R0557's capture** (`r0557_f_spooky.log`): 33 late windows (not 34; t = 30-50 is **five** windows: 30, 35, 40, 45, 50; 16 + 5 + 1 + 11 = 33; 3,972 late fields). **The 16 windows with `lead_min_us >= -5,000`** (t = 10, 100, 110, 115, 145, 150, 160, 165, 185-215, 240) **are exactly the windows the lead would clear, and the windows a "more than 5 ms late" count would read 0**: no simulation is needed, it is a threshold on today's instrument. The 17 that stay (t = 30-50, 120, 300-350) are those with a deficit that is real.

**Why this matters for his rule.** Today's `late` counts a static phase offset as lateness of every field. At R0555's t = 300-345 the machine sat at `ratio=100` with no drift **1.4-3.5 ms behind an arbitrary anchor**, and 160-200 fields a window read `late`, with nothing to perceive. Relaxing `late` by `T` may be right; it is a **relaxation of what `late = 0` certifies** ("no deficit beyond `T` against the throttle's own pacing") and it is his to make, in those words.

## The options (none changes the picture or the sound in steady state; only R0558's speed work, his Q2, does)

| | (a) the governor lead | (c') instrument only: a second count | (b) neither |
|---|---|---|---|
| What it is | the throttle exits `L` earlier | `aw:` prints `late` (strict) **and** counts of paced fields with `lead_us < -T` (a ladder: see below); **rule L is read on the `T` count** | rule L stays strict |
| The count it gives | `late' = #(lead < -L)`, identical to (c') | the same number, `late_T = #(lead < -T)` | `late`, strict |
| Code | in the **pacing path** (`gov_field_at`), shipped image only | in the **report path** (R0489's window unit and the status line); no pacing code, no build predicate | none |
| `late` comparable with every capture since R0489 | **no** (it is the shifted count) | **yes**: strict `late` stays beside `late_T` | yes |
| Picture and sound, steady state | unchanged (C2, C3) | unchanged | unchanged |
| Transient | a sprint of `L` and a pitch transient after **every** restart (C2) | none | none |
| Needs | ADR-0052 A3, Gate 2 on Opus, CD7, cached-value refusal, witnesses, byte-identity proof of the pacing function (C4, C5), and his rule L still restated in words (the count moves) | R0489's tests and the grammar's token table; the shipped image's `aw:` line gains tokens (every Kickstart image's bytes change, none of its behaviour); **his restatement of rule L** | nothing |
| Meets his goal | only if `late` is read as "more than `L` late", which he must say (so (a) needs the same sentence as (c')) | the same, said once and openly | only if **every field is under B** (the worst K-image field is 116 % of B, so about -14 % of core 0's worst field, uniformly) |

**Recommendation: (c').** It gives the same reading as (a) with nothing in the pacing path, no restart transient, no build default to guard, and it keeps the strict `late` visible, so what the relaxation hides stays measurable. (a) has no advantage of substance over it: the algebra shows the two read the same number. **I agree with the reviewer's lean; the evidence does not argue otherwise.** (b) is honest and unreachable on this title without the speed work, and with the speed work it may become reachable: **the relaxation can be revisited after R0558's speed release and S1's `O_P` map**, so (c') can be adopted now and dropped later by a one-line restatement of rule L.

### The threshold `T`: its honest basis

- **5 ms has no source.** Revision 1 said "his 'about 5 ms'"; it was my Gate 0 recommendation that he accepted (*"Q3 a"*), not a figure of his. I withdraw "his".
- What the evidence gives is a **floor**, not a value: the largest steady offset seen **with no drift at `ratio=100`** is **3.5 ms** (R0555, t = 340, `lead_min` -3.5 ms; R0557's t = 100-215 are -0.1 to -1.9 ms). **That offset is a phase against an arbitrary anchor, not an overrun**, so `T` must exceed it for `late_T` to read "overrun" and not "phase". Nothing in the capture bounds `T` above.
- A ceiling can come only from perception, and **no source in the repository measures it**. One computed bound: the elastic controller turns a deficit of `d` ms into a queue shift of `55.44 d` pairs and a pitch step of `0.64 x 55.44 d / 65,536`, i.e. **about 0.19 % of pitch for 3.5 ms, 0.27 % for 5 ms** (`am_audio_rpi4.c:777-788`; the controller's reach is +-2 %, ADR-0052 D3); the queue holds 41.6 ms (2,304 pairs). Whether 0.2-0.3 % of pitch, for the seconds a deficit lasts, is audible is **his ear's question, not a number I can source**.
- **So (c') prints a ladder, not one number:** `late` (strict, 0 ms) and the counts below **1 ms, 5 ms and 20 ms** (a whole field), so that `T` is chosen **when the capture is read**, with no firmware change, and can be re-sized after S1. **I propose `T` = 5 ms as the value rule L is read on, only because he has already accepted it and it clears the 3.5 ms floor with margin; the choice stays his**, and 4 ms or 10 ms are as defensible as 5.
- The 1 ms rung is the "no overrun worth a name" reading, the 20 ms rung "less than a field late"; at 20 ms R0557's t = 300 (-13.6 ms) would also read 0, and the credits' drift would not.

## Option (a), if he chooses it: the corrections C2-C6 applied

**L1 - the rule.** The exit test becomes `if ((int64_t)(now - (deadline - g_gov.headroom)) >= 0) break;`; `deadline`, `lead_us` (read before the wait), `late` and the audio instrument are untouched. **Names:** the constant is `g_gov.headroom` and the option `AMINDS_GOV_HEADROOM_US` (not `lead_ticks`, which `gov_field_at` already uses for the measured lead at `main.c:1515`; not `..._LEAD_US`, which would sit beside the existing `AMINDS_VSYNC_LEAD_US`, `main.c:1150`).

**C2 - what he hears and sees.** *Steady state: the same as today.* The elastic controller servos the **raw queue fill**, not the lead (`am_audio_rpi4_elastic_field`: `fill - AM_AUDIO_RPI4_TARGET_FILL`, `dev_step = err * 41 / 64`, `am_audio_rpi4.c:777-788`); the lead enters only the report-only `q_dl` (`am_audio_rs_window_lead`, ADR-0056 A3.5: "recorded", never fed back). So when the lead builds, the producer is `L` ahead, the queue gains `L x 55,441.5 /s` = **277 pairs**, the controller answers with **+177/65,536 = +0.27 % on the step** (about 4.7 cents) which **decays with tau = 65,536 / (41/64 x 55,441.5) = 1.85 s** back to today's fill, and the sound is then `L` earlier too: **the A/V offset is today's**. The picture's "leads the sound by up to 5 ms" of revision 1 is a **transient of a few seconds after each prime**: a storage stop of a field or more, a reset, a swap, /KBRST (ADR-0059 A3 d4, ADR-0068 D3). 177 is far below the controller's reach (1,311) and 2,304 + 277 far below the ring (4,096): **no saturation**. `q_dl_min5/max5` move by up to 277 pairs across a build-up; A3.5's zones read `q_dl_dmax5`, a field-to-field jump, which a smooth drift does not reach. After an overload the catch-up sprint (A2's refused subject) runs `L` further than today's, a quarter of a field.

**C3 - input.** Bytes are drained every 32 steps (`ks_drain`, `main.c:2652-2672`) and applied at the machine's next **line** boundary (ADR-0068 D3; `kbd_input.c:5-9`); the throttle loop does not poll input. With the machine `L` ahead, **every** event lands on average `L` later in machine time and is shown `L` earlier in wall time: **input-to-picture latency in wall time is unchanged on average**; revision 1's "falls by up to `L`" and Gate 0's "+ `L`" are both withdrawn. **Determinism (Manifest 4.4)** holds: its premise is the same input sequence; the lead changes which sequence wall-clock arrivals produce, as any timing change of the board does, not the function from sequence to published state. **The input record** (ADR-0070 `record_sink`) exists only under `AMINDS_BOARD_HASH` (`kbd_input.c:122-163`): the H images, the board Oracle's instrument, get `L = 0` and are **unaffected**. (H already has no flip core; the F-from-H transfer is the accepted argument.)

**C4 - the build side.** `AMINDS_GOV_HEADROOM_US` is a new `AMINDS_*` input: **rule CD7** (ADR-0082 D1.6; `tests/check_cores_default.sh:344-381`) fails unless it is a term or in `EXEMPT` with a reason: it goes in `EXEMPT` ("a numeric parameter whose default is the predicate"). **The cache trap:** a directory first configured as the shipped image keeps 5,000 when reconfigured with `-DAMINDS_BOARD_HASH=ON` or `-DAMINDS_CORES_K=ON`, an H or K image with a lead no identity check names. **A refusal closes it:** a non-zero headroom with any non-shipped term is FATAL (*"R0558: AMINDS_GOV_HEADROOM_US is non-zero only for the shipped configuration"*), which also makes "the lead in K images" refused unless he asks. **Witnesses** (ADR-0082 D2): a configure line and a banner token ` gov-headroom=5000`; the build scripts check them for every F image and their absence for every H, K and W image. Nothing on today's recipes sits on the wrong side (F is the shipped recipe: ROM and disk only; H types `AMINDS_BOARD_HASH`; K and S1-S3 type `AMINDS_CORES_K`; W types `AMINDS_CORES_FORCE_WAIT`); the only path is the trap above.

**C5 - tests.** (1) **The governor simulation's assertion is B1's property**, not a table: after the shift is established `c'_k = c_k - L` exactly and `late' = #(lead < -L)`; `d_k` never decreases and `gov_prime` resets it (`evidence/lead_equivalence_sim.py` is the model). (2) **A controller-law host check:** a step of +277 pairs of fill gives `dev_step` 177 and decays with tau 1.85 s, on the existing pure units. (3) **The C4 tests:** a CD2-style matrix row for the default, a stale-directory row (the refusal), the witness check. (4) **Which code the `L = 0` images run:** `gov_throttle_done` as a header function (host-testable, with mutants: the headroom added instead of subtracted; `>` for `>=`; the headroom applied to `lead_us`) **and** `#if AMINDS_GOV_HEADROOM_US` around the changed compare, so the `L = 0` images compile the old line textually; **the objdump identity of `gov_field_at` in every `L = 0` image binds the two** (the exhaustive sweep at lead 0 proves the function, not the images).

**C6 - the reason for 5,000.** See "The threshold `T`": it is a threshold below which a deficit is not counted, sourced to a floor (3.5 ms of steady offset) and to nothing above it. **The value may be re-sized from S1** (`O_P` and `tmaxf`): the reading that would do it is a stretch whose steady offset or whose cluster sits above 5 ms with a mean below the line.

## Option (c'), if he chooses it

- **What it prints.** In the `aw:` line (R0489's `am_audio_rs_window`, `am_audio_rs_window.{c,h}`; the lead is already read there): ` late1=N late5=N late20=N` after ` late=`, the numbers of paced fields in the window with `lead_us < -1,000`, `-5,000`, `-20,000` µs. Same definition as `late`, the same lead (before the wait). **Shipped-image effect:** every Kickstart image prints the tokens (bytes change, behaviour does not); `tests/check_cores_log_grammar.sh`'s token table and R0489's host test gain the tokens (the unit's tests: a lead of -4,999, -5,000, -5,001 against the rungs; a window with no paced field).
- **Rule L, restated by him** (the words are his): *"in every 5 s window `aw: late5=0` (fields more than 5 ms late), `ratio=100`, `throttled=0` and my ear ..."*, with `late` kept in every capture as the strict comparator. The state file's R-SPEED-SPOOKY reading rule and R0555's reader (frozen) are not edited; R0558's reader prints both.
- **Gate:** the change is in the report path and the grammar; the session model. No ADR-0052 amendment (the pacing target is untouched); **ADR-0056 A3.5** gets a note, and his **rule L** the restatement.

## Option (b)

Rule L stays strict (`late = 0`). It needs every field under B; the worst K field is 116 % of B. Reachable only with core 0 about 14 % cheaper in the worst field and the credits' drift gone: the lazy audio and CIA (his Q2) may get there, **S1's `O_P` map says how far**; the instrument of (c') can be added later at no cost.

## Alternatives rejected

1. **A larger lead (up to one field):** the same equivalence at a larger `L`; no evidence asks for it.
2. **ADR-0052 A2's lag bound:** refused 2026-09-29; it abandons lost time, a different decision.
3. **A deeper audio ring (his Q4 a stands):** changes the ear's margin, not `late`; and a deficit of 109 ms (R0555 t = 120) exceeds the ring's 85 ms capacity.
4. **An adaptive lead (build `min(L, slack)`):** the same behaviour as (a); no extra mechanism.

## Questions for the re-read (the reviewer is asked to read, not to take the author's word)

1. Is B1's algebra complete (including the first fields after a `gov_prime`, and `gov_field_measure`'s paths)?
2. Is the ladder (1, 5, 20 ms) the smallest instrument that leaves `T` his decision, or is one extra count enough?
3. Does adding tokens to `aw:` change any image's behaviour (the status loop's timing, the UART's tx fill) beyond bytes?
4. Is the restatement of rule L in (c') correctly confined to his words, with R0555's frozen reader untouched?
