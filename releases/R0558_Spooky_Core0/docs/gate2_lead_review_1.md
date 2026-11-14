# R0558 - Gate 2, Architecture Review, attempt 1: ADR-0052 Amendment A3 (the governor's lead)

- **Reviewer:** the `gate-architecture-review` subagent, blind (it did not write the draft). It ran on **Opus 5.5 (`claude-opus-5-5`)**, the frontmatter default. The Machine Timing override does not apply: that phase closed 2026-08-24. Effort was not set by this subagent. The user-level `~/.claude/settings.json` has an `effortLevel` key reading `high`; I did not check whether it governs this invocation.
- **Under review:** `releases/R0558_Spooky_Core0/docs/adr_lead_draft.md` (branch `r0558-gate0`, head `5b795762`).
- **Read:** CLAUDE.md; Manifest v2.2 sections 4.4, 7.2, 7.3, 7.5, 14.2-14.4, 15.6, 16.2-16.3, 17.3 and 17.7. ADR-0052 in full, including A1 and the refused A2. ADR-0056 A3.5 (`q_dl`), ADR-0059 A3 d4, ADR-0068 D3, ADR-0070, ADR-0082 D1-D2 and ADR-0084 D13. R0489's `audio_status_window.md`; `src/hal/rpi4/main.c` (the governor), `am_audio_rpi4.c` and `am_audio_rs_window.{c,h}` (the controller and its instrument), `kbd_input.c`, `guest.c`, `board_cores.c`, `CMakeLists.txt` and `tests/check_cores_default.sh`. The Gate 0 findings (sections 5.2, 6, 11 and 13); the Italian page `domande_ratifica.md`; rule L in `SIMD_PATHS_MILESTONE_STATE.md` (row R-SPEED-SPOOKY); R0557's F capture on *Spooky Town*.
- **Built or run:** no board run and no image build. I ran one integer simulation of the two throttles in the session scratchpad (Appendix A), and I re-read R0557's capture with a short parser (finding N7).
- **Authority:** this is a recommendation to Francesco. It does not pass the release past Gate 2.

## Verdict

**BLOCKED.** The block is about how the decision is disclosed and how it was put to Francesco, not about the mechanism.

The mechanism is safe. The changed compare names no machine object. Published state, frames and samples are unchanged for a given input sequence (Manifest 4.4). A2 is not reintroduced.

What blocks is the draft's central claim. It says the lead keeps `late` "against the real deadline" while Alternative 2 / Q3 (c) / L-Q4 (b) would "move a ratified definition". This review shows the two are the same in every observable: by algebra, by simulation, and on the R0557 capture (B1).

Francesco's Q3 a was answered on the framing that (a) is "the only item here that can make `late` zero" and that it "costs 5 ms of latency" (Gate 0 section 11, `gate0_findings.md:241`). Neither statement holds. The question has to go back to him with the equivalence stated, before Gate 2 can pass.

C2-C6 are corrections the re-attempt needs whichever way he answers.

## Findings

### B1 - BLOCKING. The lead is today's governor with its anchor moved L earlier, so `late` under the lead is today's "more than L late"

**The algebra** (`main.c:1264-1273`, `:1503`, `:1517-1520`, `:1535`).

Today the field `k` throttle exit is `e_k = max(c_k, D_k)`. Here `c_k = e_{k-1} + w_k` is the field's completion and `D_k = t0 + (elapsed machine time) * freq / CCK_HZ`. `t0` is `now` at the first field after each `gov_prime` (`main.c:1266-1269`).

With the lead the exit is `e'_k = max(c'_k, D_k - L)`. Call `d_k = e_k - e'_k`. By cases:
- both wait: `d_k = L`;
- neither waits: `d_k = d_{k-1}`;
- only today waits: `d_k` lies in `(d_{k-1}, L]`;
- only the lead waits: this is impossible, because it would need `d_{k-1} > L`.

So `d_k` never decreases. It is bounded by `L`, it is reset to 0 by `gov_prime`, and it reaches `L` at the first field after a prime where both systems wait (a few light fields of the boot). From then on, for the same per-field work, **every field completes exactly `L` earlier**: `lead'_k = lead_k + L`. So **`late'` (lead' < 0) is exactly today's count of fields with `lead < -L`.**

This is Q3 (c) / L-Q4 (b), "più di 5 ms in ritardo", with one difference: (a) also shifts the whole trajectory by `L` against `t0`.

**The shift is not observable.**
- `t0` has no physical phase. It is the instant the first field happened to end.
- The scan-out (50.0 Hz against 50.08) drifts through every phase, so the flip core's repeats and drops (`frep`/`fdrop`) have the same distribution.
- The controller brings the queue back to the same fill (C2).
- Input is human, and it is stamped by when it arrives (C3).

The one physical difference is a sprint of `L` (a quarter of a field) after every re-prime, plus its audio transient (C2).

**The simulation** (Appendix A): 2,000 seeded runs with mean work from 90 % to 105 % of the line, plus spikes. In every run, once the shift is established, the lead's completions equal today's minus `L` exactly, and `late'` equals `#(lead < -L)`. Mismatches: 0.

**On the capture:** the draft's "16 windows clear" is exactly the count of R0557's late windows whose `lead_min_us` is at or above -5,000 (N7). No simulation is needed to predict it: it is a threshold on today's instrument.

**What is false or misleading in the text as a result:**
- Draft `:37`: "No definition moves ... A field is late exactly when its emulation ends after the real-time deadline." True in its words. In substance, `late` now certifies "no deficit beyond `L` against the throttle's own pacing", exactly as (c) would.
- Draft `:84` (Alternative 2) and the Italian `domande_ratifica.md:66-67` (L-Q4) say (c) "moves a ratified definition and the meaning of every capture since R0489". Under (a), the meaning of every capture moves in exactly the same way.
- Draft `:47-48`, `:92` and the Italian `:46` describe perceptual effects that, in steady state, do not exist (C2, C3). The lead changes nothing Francesco sees or hears, apart from the transient after a prime. It changes the count only.
- Gate 0 `:183` says "the picture and the sound are on time", and `:241` says (a) "is the only item here that can make `late` zero ... costs 5 ms of latency". (c) makes `late` zero in the same windows, at no latency cost and with no change to the shipped governor.

**Why this matters for rule L and his goal.** His goal is *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*, read through rule L (`late = 0`, `ratio = 100`, `throttled = 0`, his ear). Relaxing `late` by `L` may be entirely right. Today's `late` counts a static phase debt as lateness of every field. At R0555's t = 300-345 the machine sat at `ratio = 100` with no drift, 1.4-3.5 ms behind an arbitrary anchor, and 160-200 fields a window read `late`, with nothing to perceive.

That argument belongs in front of him, honestly labelled as a relaxation of what `late = 0` certifies. It should not be presented as a governor improvement that "leaves rule L unchanged".

**Required before re-attempt:**
1. Rewrite Context, L2, L3, L4 and Alternatives 2 and 6 with the equivalence stated.
2. Put Q3 / L-Q4 again, with the honest consequence of each option. Suggested options:
   - (a) the lead as drafted;
   - (c) `late` restated as "more than `L`";
   - (c') **an instrument-only form**: a second count `late_L` (paced fields with `lead_us < -L`) printed beside `late`, with rule L restated on `late_L`. It leaves the governor and every image's timing as they are, keeps `late` comparable with every capture since R0489, and needs no build predicate. It is the Smallest Correct Change (6.5) if the purpose is the count;
   - (b) nothing.
3. State in each option that none of them changes the picture or the sound in steady state; only R0558's speed work (his Q2) does.

### C2 - CHANGE. The elastic controller servos the raw queue fill, not `q_dl`. The A/V statement is wrong in steady state; the transient is real and undisclosed

**Evidence.**
- `am_audio_rpi4_elastic_field` takes `fill = am_audio_rpi4_queue_fill(dev)` (`am_audio_rpi4.c:777`), then `err = fill - AM_AUDIO_RPI4_TARGET_FILL` and `dev_step = err * 41 / 64` (`:787-788`).
- The lead enters only `am_audio_rs_window_lead` (`am_audio_rpi4.c:804-810`), the report-only instrument (`am_audio_rs_window.h:20-42`; ADR-0056 A3.5, `0056-audio-dma-delivery.md:1780-1784`: `q_dl` is "recorded", never fed back).

**So the draft's "sound reaches the DAC at today's wall time" holds for a few seconds only.** "The controller's queue reference is the deadline" (draft `:47`, `:55`) is not what the code does.

**What actually happens.**
- When the lead builds, the producer is `L` ahead. The whole queue gains `L x 55,441.5 /s` = **277 pairs**.
- The controller answers with `+177/65,536` = **+0.27 %** on the step (about 4.7 cents). That decays with **tau = 65,536 / (41/64 x 55,441.5) ≈ 1.85 s**, back to today's fill.
- In steady state the sound is therefore `L` earlier too, and **the A/V offset is today's**. The "picture leads the sound by up to 5 ms" is a transient of a few seconds after each prime.
- The transient recurs after every re-prime: a storage stop of a field or more, a reset, a swap, /KBRST (ADR-0059 A3 d4, ADR-0068 D3).

**Draft question 4:** 177 is far below the reach of 1,311 (ADR-0052 D3, ±2 %), and 2,304 + 277 is far below the 4,096 capacity. **No saturation.**

**Instrument effect:** `q_dl_min5`/`max5` move by up to 277 pairs across a build-up. A3.5's zones read `q_dl_dmax5`, a field-to-field jump, so a smooth drift does not reach them. State this.

**Manifest 16.3 (No Hidden Coupling):** this coupling, governor phase to controller error, is the one the draft names and gets backwards. The ADR-0084 D13 annotation should not repeat D13's own loose sentence "the elastic audio controller reads `lead` at the governor" (`0084-flip-core.md`, D13 last paragraph). The controller reads the fill; the instrument reads the lead.

### C3 - CHANGE. The input stamp is line-granular. Latency is unchanged on average, neither lower (the draft) nor higher (Gate 0)

**Evidence.**
- Bytes are drained every 32 steps: `ks_drain` calls `kbd_input_poll`, `main.c:2652-2672`.
- They are applied at the machine's next **line** boundary (ADR-0068 D3; `kbd_input.c:5-9`, `:19-26`).
- The throttle loop does not poll input (`main.c:1522-1538`); a byte arriving during the wait is read at the next field's first drain.

**So:**
- The draft's "an event that arrives within `L` of a boundary moves to the next field" (`:54`) describes a field-granular stamp that does not exist. Correct statement: with the machine `L` ahead of wall time, **every** event lands on average `L` later in machine time (a line or a field later, whichever the arrival maps to).
- Input-to-picture latency in wall time is therefore **unchanged on average**: the effect is computed `L` later in machine time and shown `L` earlier in wall time.
- The draft's "falls by up to `L`" (`:48`) is wrong. So is Gate 0's "input-to-output latency + `L`" (`gate0_findings.md:132`).

**Determinism (Manifest 4.4) holds.** Its premise is "the same input sequence". The lead changes which sequence wall-clock arrivals produce, as any timing change of the board does. It does not change the function from a sequence to published state.

**The record** (ADR-0070, `record_sink`) exists only under `AMINDS_BOARD_HASH` (`kbd_input.c:122-163`). The H images, which are the board Oracle's instrument, get `L = 0`. **The board Oracle is unaffected** (draft question 3: yes, once the mechanism is described correctly).

**Precedent for H not running the shipped HAL timing:** H already has no flip core (ADR-0084; the flip default follows ADR-0082 D1's predicate). The F-from-H transfer argument ("same machine, HAL timing only") is the one already accepted.

### C4 - CHANGE. The build side: CD7, the cache trap, witnesses

**CD7.** The closed-world rule CD7 (ADR-0082 D1.6; `tests/check_cores_default.sh:344-381`) fails on any new `AMINDS_*` configuration input of `src/hal/rpi4/CMakeLists.txt` that is neither a term of the condition nor exempt with a reason. The draft is silent on this. Name `AMINDS_GOV_LEAD_US` in the exemption list with its reason (a numeric parameter whose default is the predicate). Note also that `AMINDS_VSYNC_LEAD_US` already exists with a different meaning (`main.c:1150-1151`); the new name invites confusion, so consider `AMINDS_GOV_HEADROOM_US` or similar.

**The cache trap.** The draft states the D2 trap, "computed once at the option's first configure", but gives it no guard. A directory first configured as the shipped image keeps 5,000 when it is reconfigured with `-DAMINDS_BOARD_HASH=ON` or `-DAMINDS_CORES_K=ON`. That would be an H or K image with the lead that no identity check names. Give one of:
- a refusal: a non-zero lead with any non-shipped term is FATAL, which also settles L-Q2 (b) as refused unless he asks;
- or a derived, non-cached value.

**Witnesses**, as ADR-0082 D2 requires for every computed default: a configure line and a banner token (for example ` gov-lead=5000`). The build scripts check them for every F image and their absence for every H, K and W image.

**Draft question 5:** on today's recipes nothing sits on the wrong side.
- F is the shipped recipe: ROM and disk only (`build_r0557_images.sh:55`).
- H types `AMINDS_BOARD_HASH` (`:62`).
- K, K all-P and S1-S3 type `AMINDS_CORES_K`.
- W types `AMINDS_CORES_FORCE_WAIT`.
- The bench variants have their own terms.

The only path to the wrong side is the trap above.

### C5 - CHANGE. Tests

1. Make B1's property **the** assertion of the governor simulation. After the shift is established, `c'_k = c_k - L` exactly and `late' = #(lead < -L)`. `d_k` never decreases and is reset by `gov_prime`. A table of late counts for 90-105 % mean work is then redundant.
2. Add a C2 host check on the controller law: a step of +277 pairs in fill gives `dev_step` = 177 and decays with the stated tau. Use the existing pure units.
3. Add the C4 tests: a CD2-style matrix row for the lead's default, a stale-directory row, and the witness check.
4. **Name collision.** `gov_field_at` already has a local `int64_t lead_ticks` (`main.c:1515`), the measured lead. The draft's new constant is also `lead_ticks` (`:36`, `:64`), and the mutant "the lead applied to `lead_us`" depends on telling them apart. Rename the constant (for example `g_gov.headroom`).
5. Say which code the L = 0 images run. The draft has both a header function `gov_throttle_done` and `#if AMINDS_GOV_LEAD_US` guarding the compare. Byte identity holds only if the L = 0 images compile the old line textually; then the "exhaustive sweep at lead 0" proves the function, not those images. The objdump identity of `gov_field_at` is the test that binds them.

### C6 - CHANGE. No Magic: 5,000 µs has a reason on the page, but the reason needs correcting

- "His 'about 5 ms'" (draft `:5`, `:38`) is the Gate 0 recommendation he accepted (`gate0_findings.md:241`; Release Document Q3), not an independent figure of his. Say so.
- "The F image's persistent lateness at t = 300-345 of R0555 was 1.4-3.5 ms" is a static phase debt at `ratio = 100` (B1), not a bound on any overrun. It cannot size `L`.
- `tmax` 112.3 k (116 % of B, about +3.3 ms) is the worst single K-image field, with presentation inline on core 0 (ADR-0083, about 4 k cycles a line). It is an upper estimate for one field, not for a cluster (t = 120 is about 26 ms).
- Under B1, `L` is simply the threshold below which a deficit is not counted. The documented reason should be a statement about that threshold, for example why a deficit below 5 ms is imperceptible on this machine (the 41.6 ms queue; the controller's 55.44 pairs a millisecond, so about 0.19 % of pitch for 3.5 ms), because that is what Francesco is judging.
- L-Q3 (a) already defers the code until after S1. Say that the value may be re-sized from S1, and record which reading would do it.

### N7 - NOTE. Counts in the draft

R0557's F capture (`r0557_f_spooky.log`, the ` aw:` field of each `[R0449 KS] t=` line) has **33** late windows, not 34. t = 30-50 is five windows (30, 35, 40, 45, 50), not six: 16 + 5 + 1 + 11 = 33. The 3,972 late fields agree.

The 16 windows with `lead_min_us >= -5,000` are t = 10, 100, 110, 115, 145, 150, 160, 165, 185-215 and 240. That is the draft's set, and it is the (c) threshold's set (B1). Fix draft `:21`, `:72-79` and `:92`, and the Italian page.

### N8 - NOTE. A2 is not reintroduced

Confirmed. There is no lag bound, no re-anchor on lateness, and no abandoned time. The lead is bounded above and unbounded below, as the draft says. After an overload, the catch-up sprint (A2's refused subject) runs `L` further than today's: a quarter of a field, negligible, but worth one sentence in L2.

### N9 - NOTE. The draft's questions 1 and 2

**Q1, yes.** The lead is read before the wait in every path.
- `gov_field_at` is the only body (`main.c:1501-1539`). Its callers are `ks_field` (`:2927`) and `gov_field_paced` (`:1546-1550`, stage images only).
- The lead is read at `:1517-1520`, before the loop at `:1522`.
- `gov_field_measure` reads no lead and has no throttle (`:1462-1469`), and the Kickstart images do not compile it.

**Q2, no.** Nothing else uses `deadline` as "when the field ends".
- `vs_poll` runs on its own `g_vs.next` (`:1204-1233`), and the flip images do not compile it.
- Core 2 anchors on the firmware's vsync (ADR-0084).
- The cores "deadline hook" (`board_cores.c:24-36`) is the stall watchdog's own clock (ADR-0080 D10).
- `ratio` uses the status loop's own marks (`guest.c:1199-1208`).
- L5's 100.1 % is correct, and so is L3's power statement (it applies at a build-up only).

### N10 - NOTE. Architecture classification

**It is not genuinely new architecture.** It is a parameter of ADR-0052 D1's pacing target, inside the HAL.

Boundaries:
- 14.2 (pacing is a Platform Output policy, ADR-0052 D6), 14.3 (the changed line names no machine object; `main.c:1401`), 14.4 (in `src/hal/rpi4/`), 15.6 (`g_gov` is HAL-static, ADR-0016 C10) and 16.2: respected.
- 16.3: touched twice, by C2 (governor phase to controller error) and by C4 (a computed default under the closed-world rule).

**It does need an ADR amendment** (Manifest 7.5). D1 says the governor "waits until the generic timer has advanced `N / 3,546,895` s" (`0052-real-time-governor.md:41-45`), and the change alters what rule L certifies (B1), a ratified reading of his.

**It does not need a Manifest change.** 4.4 holds (C3), 17.7's "input responsiveness" is unchanged (C3), and the Frozen Reference and `src/machine` are not touched.

## What the re-attempt needs

1. B1: the equivalence written into the ADR, and Q3 / L-Q4 put to Francesco again with (a), (c), (c') and (b) and their honest consequences, in Italian, with his answer recorded verbatim.
2. C2-C6 applied, whichever option he picks. Under (c') most of C4 and C5 falls away.
3. A re-read by a blind reviewer of the revised text. If his informed answer is still (a), this reviewer expects a PASS WITH CHANGES at most. Nothing in the mechanism itself blocks.

## Appendix A - the simulation (integer microseconds; the session scratchpad, not in the repository)

```python
import random
P = 19968; L = 5000
def run(work, lead):
    t0 = None; e = 0; leads = []; ends = []
    for k, w in enumerate(work):
        c = e + w                      # completion
        if t0 is None: t0 = c          # gov_deadline primes on the first field (main.c:1266-1269)
        D = t0 + k * P
        leads.append(D - c)            # read before the wait (main.c:1517-1520)
        e = max(c, D - lead)           # throttle exit (main.c:1535; the draft's L1 for lead = L)
        ends.append(c)
    return leads, ends
bad = 0
for seed in range(2000):
    r = random.Random(seed); mean = r.choice([0.90, 0.95, 0.99, 1.0, 1.002, 1.02, 1.05]); n = 3000
    work = [max(1, int(P*mean*(1 + r.gauss(0, 0.03)) + (P*0.16 if r.random() < 0.01 else 0))) for _ in range(n)]
    for i in range(10): work[i] = int(P*0.5)          # a light boot, as on every title
    a, ca = run(work, 0); b, cb = run(work, L)
    k0 = next(i for i in range(n) if ca[i] - cb[i] == L)
    if sum(x < 0 for x in b[k0:]) != sum(x < -L for x in a[k0:]) or any(cb[i] != ca[i] - L for i in range(k0, n)): bad += 1
print("mismatches", bad)                               # printed: mismatches 0
```
