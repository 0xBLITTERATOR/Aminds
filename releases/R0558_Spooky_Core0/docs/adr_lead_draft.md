# ADR-0052 Amendment A3 - the governor's lead (DRAFT for Gate 2, 2026-11-14)

- **Status:** **DRAFT, Gate 1 text** (Sonnet 5.5; R0558). Not ratified. **Gate 2 runs blind on Opus (`gate-architecture-review`), run by the coordinator, not by the author.** No code until Gate 2 passes and he ratifies.
- **Amends:** ADR-0052 D1 (the real-time governor: the throttle's target; A1 ratified 2026-09-11 stands; **A2, "the governor bounds its lag", was REFUSED by him 2026-09-29 (*"non ratifico, respingo tutte le ADR e le ultime due release"*) and is not reintroduced here**: no lag bound, no re-anchor on lateness). **Annotates:** ADR-0056 A3.5 (the lead the audio controller reads), ADR-0084 D4/D5/D13 (the flip's schedule and the picture's latency), ADR-0059 A3 d4 and ADR-0068 D3 (the re-anchors: unchanged).
- **His words, verbatim.** *"R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"* (2026-11-14). **Q3 a:** a governor lead of about 5 ms, rule L **unchanged in words**. **Q4 a:** the audio ring stays as is. His standing goal, verbatim: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*; rule L (2026-11-10): in every 5 s window `aw: late=0`, `ratio=100`, `throttled=0` and his ear hears no slow-down and no crackles.
- **Evidence:** `docs/research/r0558_core0/gate0_findings.md` (sections 1, 5.2, 6); R0555's sitting (`releases/R0555_Spooky_Real_Time/tests/target/sitting_2026-11-14/r0555_f_spooky.log`); **R0557's sitting, new** (`releases/R0557_Spooky_Artefacts/tests/target/sitting_2026-11-14/r0557_f_spooky.log`).

## Context

**What the governor does today** (ADR-0052 D1; `src/hal/rpi4/main.c`):
- `gov_deadline(cck)` is the field's **absolute** deadline: `t0 + (cck - cck0) * freq / CCK_HZ_PAL`, `t0` taken at the first field (and at every `gov_prime`).
- `gov_field_at` (the shared body, called at each field's end by `ks_field`): the controller's sample inside `gov_present_and_track`, then **the lead of the field is read**, `deadline - now`, signed microseconds, and handed to the audio controller (`am_audio_rpi4_field_lead`, ADR-0056 A3.5); then **the throttle** `for (;;) { am_audio_rpi4_drain(); vs_poll(); if (now - deadline >= 0) break; }`.
- So a field that ends early **waits for its deadline** (the lead is thrown away) and a field that ends late **does not wait** (the deficit is repaid by later fields that end early). `late` in the audio status window is *"paced fields with `lead_us < 0`"* (R0489, `audio_status_window.md`); `lead_us` is the lead read **before** the wait.
- **A consequence that matters here:** in steady state the machine ends each field at its deadline and the lead before the wait is about 0 plus the field's slack. **Any field whose emulation ends after its deadline is `late`, however slightly, and the deficit it leaves is recovered only by fields that end early.** A core 0 whose mean work is within a few percent of the line has no slack to give the time back, so one slow field makes the following ones late too.

**The evidence** (the F image on *Spooky Town*; late windows, `lead_min_us`):

| sitting | late windows | late fields | `lead_min` of the late windows |
|---|---:|---:|---|
| R0555 (2026-11-14) | 33 | 3,213 | t = 30-50: -54 ... -398 ms; t = 120: -109 ms; **t = 300-350: -1.4 ... -3.5 ms (160-200 late fields a window)**; t = 145-215: -0.1 ... -1.9 ms |
| **R0557 (2026-11-14, new)** | **34** | **3,972** | t = 30-50: -63 ... -463 ms; t = 120: -113 ms; **t = 300-350: -13.6, -28.5, -34.5, -46.5, -53.1, -61.8, -69.2, -77.7, -87.4, -94.0, -100.6 ms (the lead falls about 1.7 ms every second, `ratio=100`, `fill_min` about 1,900-2,000)**; t = 145-215: -0.1 ... -1.9 ms |

R0557 draws the credits whole: core 0 now has about 0.2 % more work there than the line allows (the drift above is 8.2 ms a 5 s window, 0.16 %), where R0555 sat at the line (-1.4 ... -3.5 ms, no drift). **A lead is a buffer, not speed: when the mean work exceeds the line, any finite lead is used up** (5 ms at 33 us a field is about 150 fields, 3 s). The credits are therefore **not** covered by a lead of 5 ms; they need core 0 faster (R0558's lazy audio, his Q2). What a lead does cover is the lateness that has no deficit behind it.

## Decision

### L1 - The rule

The throttle's exit test is moved earlier by `L`, **and nothing else changes**:

```
before:  if ((int64_t)(now - deadline) >= 0) break;
after:   if ((int64_t)(now - (deadline - lead_ticks)) >= 0) break;
```

- `lead_ticks` = `AMINDS_GOV_LEAD_US * freq / 1,000,000`, computed once at `gov_prime` (where `freq` is read).
- **`deadline` itself is unchanged**, so are `gov_deadline`'s formula, `lead_us` (read before the wait, against the real deadline, as today), the `late` count and rule L's three words (`late = 0`, `ratio = 100`, `throttled = 0`). **No definition moves.** A field is late exactly when its emulation ends after the real-time deadline; the buffer is spent before that happens.
- **The size.** `L` = **5,000 us** (his "about 5 ms"), one named constant `AMINDS_GOV_LEAD_US` with this paragraph as its documented reason (No Magic, section 7.2): the largest per-field overshoot measured on the K all-P capture is `tmax` 112.3 k cycles a line (116 % of B), i.e. +3.3 ms over a 20 ms field, and the F image's persistent lateness at t = 300-345 of R0555 was 1.4-3.5 ms. **5 ms covers both with margin; a larger `L` is a latency cost with no evidence behind it** (L3). If he wants another value it is one constant and this paragraph.
- **Where it applies.** `AMINDS_GOV_LEAD_US` defaults to 5,000 **only for the shipped configuration** (the predicate of ADR-0082 D1, computed once at the option's first configure, as `AMINDS_SMP_CORES` and `AMINDS_FLIP_CORE`) and to **0 for every other image** (H, W, K, the bench variants): the board-hash and instrument images keep the timing their sittings were designed around; with 0 the throttle's text is the old one (`#if AMINDS_GOV_LEAD_US` guards the changed compare, so those images stay byte-identical). **The shipped image changes, as intended.**

### L2 - What it does, stated as a property of the governor and not of any title

In a stretch where the machine's mean work is **below** the line the lead builds (the throttle waits `L` less per field until `now` is `L` before the deadline, then holds): the machine runs up to `L` ahead of real time. A deficit smaller than `L` is then absorbed with **no late field**. When the mean work is **above** the line the lead drains and the governor behaves as today. **The lead is bounded above by `L`; it has no bound below** (the sprint after a long overload is ADR-0052 A2's refused subject and is not changed).

### L3 - The cost, and its latency

- **Pictures** (ADR-0084 D4, D5, D13): fields are published up to `L` earlier in wall time; the flip core shows **the newest publication at each target** (D4.4), so each field is shown on average `L` earlier than today (never later). The flip's schedule, holds and counters are unchanged; `fage`, `fph`, `fdrop`, `frep` shift with the publication phase and are read at the sitting. **A/V:** the audio is produced `L` earlier too, but the controller's queue reference is the deadline (below), so sound reaches the DAC at today's wall time; **the picture leads the sound by up to `L` = 5 ms**. D13 (ADR-0084: "the picture's extra latency ... recorded, not judged") gets a line: this amendment makes the picture's latency up to `L` **smaller**, and the picture-to-sound offset up to `L`; it is a quantity he judges by eye.
- **Input.** An input is applied at the next field boundary, which now falls up to `L` earlier in wall time: **input-to-effect latency does not rise** (it falls by up to `L` on average). The guest's clock is `L` ahead of the wall clock; nothing outside the machine reads it.
- **Power/thermal:** the machine waits less: a utilisation rise of at most `L` per field (25 % of a field at the start of a build-up only, then zero): `throttled` is read at the sitting as always.

### L4 - Why the published state is unchanged (epsilon = 0 by construction)

- The governor is HAL code (`main.c`); **it names no machine object and calls no machine function** in the changed line. The machine's steps, the order of its members, every barrier's published state are functions of the machine and of **the input record's field-stamped events** (R0472, `am_input_record`; the Oracle replays the record), not of the wall clock. Manifest section 4.4 / 17.3's determinism is about published state at barriers; **the lead changes only when, in wall time, each field completes**.
- The one coupling is the input stamp: an event read from the UART at a field boundary is stamped with that boundary's field index. Moving boundaries `L` earlier in wall time moves an event that arrives within `L` of a boundary to the next field. **That is a different input record, not a different machine for the same record**: the Oracle's comparison (epsilon = 0) is of the same record's run, board against host, and is unchanged (the H images, with `L` = 0, are the board Oracle's instrument as before).
- The audio controller reads the lead **before** the wait (against the real deadline), so its queue reference is unchanged: `q_dl` "refers the sampled queue to the deadline" (ADR-0056 A3.5 / main.c `gov_field_at`); the queue's target (2,304 pairs, `AM_AUDIO_RPI4_TARGET_FILL`) is the DAC-side level, not the producer's. **Gate 3 reads this on the board** (the `aw:` line: `fill_min`, `rs_step`) because it is the one place a lead could interact; **the ring size is his Q4 a (unchanged)**.
- The Frozen Reference and `src/machine` are **not touched**.

### L5 - What stays

ADR-0052 A2 stays refused (no lag bound); `gov_prime` and every re-anchor (ADR-0059 A3 d4's storage stop, R0475's reset, R0479's swap, ADR-0068 D3's /KBRST) are unchanged: after a re-prime the first fields run without their wait until the lead is rebuilt (about `L` of machine time, a quarter of a field). `ratio` is model time over wall time per window: a window in which the lead grows by 5 ms reads 100.1 % and prints 100.

## Tests (Gate 3, before the code)

- The throttle's predicate as a **pure inline function** in a header (`gov_throttle_done(now, deadline, lead_ticks)`), with a host unit test: `now` below, at and above `deadline - lead` (signed compare across the counter's wrap); `lead_ticks` = 0 reproduces the old test **for every input** (an exhaustive sweep over a small modulus); mutants (the lead added instead of subtracted; `>` for `>=`; the lead applied to `lead_us`, i.e. a moved definition of `late`).
- A host **governor simulation** (not a title): a machine whose per-field work is drawn from a recorded distribution (R0558's per-field host profile scaled to the board's `T`), the two compares side by side: the count of fields whose emulation ends after the deadline, `L` = 0 and 5 ms, for mean work 90, 95, 99, 100.2 and 105 % of the line: the table of L2 as a measured property, including that **above 100 % the lead drains and buys about `L / excess` fields**.
- Structure (`tests/`): the shipped image's throttle has the lead compare; no other image does; `lead_us` is read before the wait; no machine include in the changed lines.
- **Identity:** every image with `AMINDS_GOV_LEAD_US` = 0 is byte-identical to the image before; the shipped image differs from it **only** in the throttle's compare and the constant.
- **Board** (his sitting; not run by anyone else): the shipped image on *Spooky Town*: `aw:` windows (`late`, `lead_min_us`, `fill_min`, `rs_step`), `fage`/`fph`/`fdrop`/`frep`, `throttled`; and the other three titles unchanged (`ratio` 100, no flip anomaly).

## What the evidence says it will and will not do (R0557's windows, the F image)

| late windows (R0557, 34) | `lead_min` | with L = 5 ms | needs |
|---|---|---|---|
| t = 10, 100, 110, 115, 145-165 (4), 185-215 (7), 240 | -0.1 ... -1.9 ms | **covered if the mean has slack** (16 windows) | nothing more |
| t = 30-50 (6 windows) | -63 ... -463 ms | not covered (the mean exceeds the line for 20 s) | core 0 faster, about 4 % and spikes absorbed |
| t = 120 | -113 ms | not covered (a cluster of 11+ fields at +12 % with no slack) | core 0 faster, about 10 % |
| t = 300-350 (11 windows) | -13.6 ... -100.6 ms | **not covered: the mean is 0.2 % over the line; 5 ms lasts about 3 s** | core 0 faster by a few percent |

**So the lead alone clears 16 of 34 windows. It is necessary for a clean rule L (without a buffer a core 0 at 97-100 % of the line is late whenever a spike arrives) and not sufficient: the speed (R0558 Q2, audio first) is what the other 18 need.** (L = 20 ms, a whole field, would add one window, t = 300 at -13.6 ms; it does not change the picture.)

## Alternatives considered

1. **No lead; rule L as written.** Reachable only if every field of the title is under the line: the worst field is 116 % of B; not reachable without a core 0 at about 86 % in the worst field. Rejected by his Q3 a.
2. **Restate `late` (e.g. "more than 5 ms late").** Moves a ratified definition and the instrument's meaning (`aw: late` in every capture since R0489). Not proposed; his Q3 (c) in the Gate 0 questions, not chosen.
3. **A larger lead (up to one field).** More latency of the picture-to-sound offset and a bigger buffer to rebuild after every re-prime; the evidence needs 3.3 ms. Parameter in L1.
4. **ADR-0052 A2's bound on the lag.** Refused (2026-09-29); it abandons lost time, a different decision.
5. **A deeper audio ring** (Q4): changes the ear's margin, not `late`; his Q4 a leaves it.
6. **An adaptive lead** (build `min(L, slack)`): the same as L2's behaviour (the lead builds only from slack) with no extra mechanism.

## Consequences

The shipped image's governor waits `L` = 5 ms less; **16 of the 34 late windows of R0557's capture have no deficit behind them and are expected to clear**; the credits and the t = 30-50 and t = 120 stretches are R0558's speed work. Rule L's words do not change. The picture leads the sound by up to 5 ms; D13 records it. One constant, one compare.

## Questions for Gate 2 (the blind review is asked to read, not to take the author's word)

1. Is the lead read **before** the wait in every call path of `gov_field_at` (the Kickstart stage and the bring-up stages), so that `late` and the audio controller's `q_dl` are unmoved?
2. Does any consumer other than the throttle use `deadline` as "when the field ends" (the flip's schedule, the vsync anchor `g_vs`, `gov_present_and_track`)? If so the lead moves it; L3 claims it does not.
3. Is L4's argument about the input stamp complete (the kbd/mouse/joystick paths, `am_input_record`, `kbd_input.c`), and the claim that the H images' board Oracle is unaffected with `L` = 0?
4. Does the lead interact with the elastic controller's saturation (ADR-0052 D3: reach +-2 %) when the lead builds at the start or after a re-prime?
5. The ADR-0082 D1 predicate for the default: does any image the sittings use sit on the wrong side of it?
