# R0546 *Flip Core*, Gate 4 finding B1-HANG: the F image stops at t = 75 s on two titles

**Model in force:** Opus 5.5 (`claude-opus-5-5`), the model the orchestrating session assigned to this investigation. `.claude/settings.json` carries no model pin (I read it; I did not assume it). ADR-0084's Q10 names Fable for a named Gate 3 or Gate 4 finding, so running this one on Opus is a **recorded deviation** (Concurrent Release Protocol rule 14). It is not a stalled step.

**Scope:** diagnosis only.
- No `src/` edit.
- The board was not touched, and no sitting was simulated.
- No ROM, ADF or firmware bytes appear here.
- The scratch work ran in `/home/francesco/projects/r0546-inv-scratch/` and was deleted afterwards. Its programs are described in section 6.

**Images:**
- F: built from `14cceab0`. `src/` is identical at `f45964bd`.
- M: built from `66d4240f`.

## 1. What happened (Francesco's words, as received)

- Sitting (b), boot 1, F on *State of the Art*: **"kenrl f sota si blocca a t=75, il log è nella cartella indicata"**. The capture is `logs/r0546_b1_f_sota.log`.
- What he saw at that moment: **"l'immagine si è congelata, la musica si è fermata, era una scheramtaa come un'altra"**.
- F on *Capricorn One* (`build-r0546-f-capricorn`, from `14cceab0`): **"Ho provato ad avviare il test capricorn anche in quel caso si è bloccato a T=75"**. No capture of this boot was saved.

**The capture.**
- The last line is the `t=75s` status line, `frame=3756`. It is complete, ending `temp_mC=47675\r\n`.
- Nothing follows it: no t=80 line, no `FATAL`, no `WARNING`, no `flip: torn`. Then picocom's trailer.
- No `WARNING` appears anywhere in the capture.
- `fsync` is 4, `fancbad` 0, `fmis` 0, `hfail` 0, `fstall` 0, `late` 0, `early` 0, `throttled=0x00000000` and `ratio=100` on every line.

## 2. What the capture and his words establish

**(a) The machine stopped, not only the UART.** His words say the picture froze and the music stopped, and the status lines stopped too. All three are core 0's work:
- the audio producer runs from core 0's governor wait and its drain;
- the publications come from core 0's governor;
- the status lines come from core 0's `ks_on_status`.

When core 0 stops producing, the PWM DMA chain runs into its self-linked 16-pair hold (`am_pwm_dma_rpi4.h`). That is the silence he heard.

A stalled core 2 alone gives a different picture. ADR-0084 D3.8 and D15.1 describe it: the picture freezes, the music plays on, and core 0 keeps printing, with `WARNING flip-stall` after 50 fields (`main.c:1311-1331`). That is not what happened.

**(b) Core 0 took no exception, and it did not sit in a Denise wait.**
- Core 0's vectors print `[SMP] FATAL core 0 ... halted` and flush the UART (`smp_rpi4.c:578-597`), on their own fatal stack.
- Every core-0 wait on core 1 is `cores_spin` (`src/machine/am_bus.c:1703-1758`). Its deadline is per progress: `BOARD_CORES_DELTA` = 5,400,000 ticks, 100 ms. On expiry it prints `FATAL cores-stall` (`board_cores.c:62-92`).
- Neither line appears.

So core 0 either spun in a loop with no deadline, or stalled on a hardware access that never completed, or the whole ARM complex stopped.

**One alternative the capture cannot exclude:** the PL011 stopped transmitting while core 0 ran on. If so, core 0 would have blocked only when the 4,096-byte TX ring filled (`uart0.c:186-201`), in the second status line after the stop, at about t = 85 s. Picture and music would have run 5-10 s past the last line. His description has no timing, so this stays open. A UART that stops by itself has no mechanism in the code.

**(c) The trigger depends on time or count, not on the picture.** Two titles with different content stopped after the same status line.
- The machine is identical in F and M (scanline determinism; the machine diff is empty, part B 3.2). On *State of the Art* the two captures carry the same `pc`, `dmacon` and `max_step_cck` at every t.
- Everything that fed the guest is therefore the same in F and M. The difference lies in the HAL and in core 2.

**(d) The numbers flagged at t = 75 are not symptoms.** M printed the same values at the same t and ran on to t = 260:
- `max_step_cck=41984`;
- `aw: lead_min_us=-1856 late=3` (M: `-1837`, `late=3`);
- `fill_min` 1830 (M: 1838);
- `max_drain_gap_us` 13,630 (M: 13,615).

They are the guest's own work (one long step), not the hang. M showed `late=5` again at t = 85.

The `frt` maximum rose in the last three F windows (2,289, 3,357, 3,736 us). M shows the same ramp several times and survived each one:
- 2,514 → 3,570 → 3,739 us at t = 95-105;
- 2,561 → 3,538 → 3,887 us at t = 125-135;
- 2,549 → 3,482 → 3,835 us at t = 235-245.

The ramp is no precursor that only F has.

## 3. F and M differ in five ways, not four

`git diff 66d4240f 14cceab0 -- src` shows the differences.

1. **cut**: 0 → 1. The cut moves to the field marker: `ks_cut` runs in `fb_on_frame`, and the governor only cleans, publishes and watches.
2. **phi**: 0 → -4,907 us. Core 2 posts the offset 4.9 ms before the firmware's vsync tag returns.
3. **mode token**: `unk` → `O2`. Text only.
4. **The cap constants**: `AM_FB_RPI4_FC_NMAX` 5 and `NREQ` 6. N = 5 at run time in both images.
5. **`H_guard`: 12,000 us → 1,000 us** (`smp_flip_ctx.h:41`). The brief did not list this one. Core 2 makes its once-a-second health query only when the next flip target is more than `H_guard` away (`smp_flip_worker_main.c:363`). In M no health query ever ran within 12 ms of a flip. In F one can run as close as 1 ms.

## 4. The candidates, one by one

The line numbers refer to the tree at `14cceab0` (identical at `f45964bd`).

| candidate | code | verdict |
|---|---|---|
| the stat-cell seqlock read in `ks_on_status`, if core 2 died mid-write | `fc_read_stat`, `main.c:1279-1300`, called from `fc_status` (`:2154`) and from `fc_field` every field (`:1332`) | **Ruled out.** At most 8 attempts, then 0 and `flip: torn`. The real function, extracted from `main.c`, returns 0 in 0.1 us with `seq` odd for ever (section 6, T1). |
| any core-0 wait on a cell core 2 owns | the whole started-mode path: `ks_cut` (`:2039-2050`), `gov_present_gated` (`:1393-1401`), `am_fb_rpi4_fc_publish_closing` (`am_fb_rpi4.c:1181-1201`), `fc_field` (`:1311-1356`), `fc_status`/`fc_health_print` (`:2144-2201`) | **Ruled out.** No loop on core 0 waits for a value core 2 stores. The one wait is `fc_stop` (`:2102-2122`): it is bounded at 100 ms, and it runs only at the Kickstart stage's end of run (`:3986`), which a running Kickstart never reaches. |
| `ks_cut` when no buffer is free | `fc0_cut`, `smp_flip_cells.h:58-87` | **Ruled out.** It returns 0 and counts `cdrop`; nothing waits. `cdrop` stayed at 58 from t = 65 to t = 75. The loop over the reserved range runs `head - tail` times, at most N - 1 = 4. With core 2 dead from every start state, 200,000 cuts each, it never exceeded 3 (T3, T4). See section 7, item E, for the hardening note on this bound. |
| the drain, the clean and the publication | `am_fb_rpi4_fc_publish_closing` | **Ruled out.** It cleans at most N - 1 closing buffers, a bounded loop, then stores. `nclosing` is at most N - 1 = 4, under `closing[6]`. |
| Denise waits | `cores_spin`, 100 ms deadline | **Ruled out by the capture.** A stall prints `FATAL cores-stall`, and none was printed. |
| the hold and reserve protocol under N = 5, phi = -4,907 | `fc2_*`, worker `:379-394` | **Ruled out as a hang.** The explorer proves it safe exhaustively for N = 5 with one- and two-stage latches (part B 3.15). On core 2, `nheld` is at most N - 1, under `held_idx[6]`. A defect here could tear the picture; it cannot stop core 0. |
| the re-anchor near field 3,600 | worker `:397-412`; schedule 100, 400, 1,200, then every 1,200 | **Ruled out as the immediate trigger.** Core 2 counts its field from the anchor's end, about 0.24 s after `fc_start`. `fl` + `frep` = 3,500 exactly at the t = 75 line, which is the window published at about 70.24 s, so the published window lags one behind. Field 3,600 therefore fell at about **72.2 s**, and core 0 still printed its t = 75 line about 2.8 s later. The next re-anchor, field 4,800, falls at about 96 s. M ran the same schedule and survived field 3,600: its `fsync` went from 4 to 5 between t = 75 and t = 80. |
| a counter wrap or threshold near 3,750 fields | all counters | **Ruled out.** Every count is 64 bits. Slot indices are taken modulo 8, `tail` modulo 2^32. The only threshold is `AM_FC_STALL_FIELDS` = 50, counted per stall episode. No constant in the flip path sits near 3,750. |
| a periodic status or health event on core 0 | `ks_on_status`, the D8 block at t = 60, the write-through | **Not distinctive.** Identical in M. The write-back is retired; `wt_commits` = 0. |
| a mailbox interaction on core 0 | `mbox_call` with `g_fb_mbox_closed` (`am_fb_rpi4.c:196-232`) | **Ruled out on core 0.** Core 0's transport is closed after `fc_start`, and a call would print `WARNING flip-mbox`; none was printed. No other core-0 code touches the mailbox registers (grep of `src/hal/rpi4/`). **Not ruled out at the firmware level**: core 2 is the one party that talks to the VideoCore, and section 5 is about that. |

## 5. The most probable cause

**No path in the F image's code can stop core 0 forever.** That holds with core 2 alive, dead or wedged, and in particular with core 2 hung inside `fw_mbox_call` (section 4; T1-T4). Core 0's own code therefore cannot explain a silent stop of core 0 at a time that repeats across titles.

What is left:
- **The most probable class:** a stop below the code, at the platform level, set off by core 2's firmware traffic. Either core 0's bus access or the whole ARM complex stops when the VideoCore firmware faults. **Confidence: moderate, about one in two.** Two reasons support it:
  - core 2 is the one party in F, absent from earlier sittings in this form, that drives shared SoC hardware the code does not control;
  - every software path has been excluded.
- **Within that class, the leading specific candidate:** the health query, freed by `H_guard` = 1 ms. **Confidence: low, about one in three.**

**Why the health query.**
- Its phase is the one quantity on core 2 that drifts against both the flips and the display. The drift is monotonic, and it comes from the clock, not from content. Core 2 queries every 1 s + `hrt` of the counter (`health_next = h1 + health_t`, worker `:371`). The flips repeat every P ≈ 19,999.x us (re-anchored, with `fanc` near 0). So the query moves later against the flips by 1 s + 15 us - 50 P each second, between 15 and 65 us a second. On two titles it does so identically.
- The flips do not drift: re-anchoring holds their phase.
- The publication beat is periodic (606 fields, 12.1 s). A periodic beat would have fired well before 75 s.
- A cause at a fixed phase, such as the flip posted at phi = -4,907, would strike at random times. Two boots stopping after the same 5 s line argue against randomness.

**The drift model.** `sched.py` is a direct transcription of the worker's product loop (`:355-412`).
- It reproduces M's `hage_ms` record. Each M re-anchor (a tag call blocking about 19.9 ms right after the flip) delays the next query by about 19 ms. The capture shows drops of 14-26 ms (noise ±4 ms) exactly at the re-anchors near 48, 72, 96, 120, 144, 168, 192, 216 and 240 s (`hage_ms` 694 → 680, 676 → 660, 657 → 638, 634 → 624, 624 → 598, 600 → 577, 578 → 559, 564 → 539, 538 → 514).
- It also reproduces F's flat `hage_ms` (754-761): F's re-anchor blocks only about 4.8 ms and does not catch the query.
- In M, the 12 ms guard and the re-anchors keep every query within about 0.5-1.5 ms after the tag's return.
- In F nothing holds the query back. Its phase walks from the tag's return towards the next flip, which falls at +15.09 ms.

The model's crossing time depends on P to a fraction of a microsecond, and the capture prints only `period_us=19999`, truncated:

| P (us) | F: the first query less than 12 ms before a flip | F: the query's phase after the tag return at t = 75 s | M: largest query phase after the tag return over 300 s |
|---|---|---|---|
| 19,999.0 | 48 s | 4.86 ms | 1.52 ms |
| 19,999.4 | 70 s | 3.36 ms | 1.08 ms |
| 19,999.45 | 74 s | 3.17 ms | 1.02 ms |
| **19,999.5** | **78 s** | **2.99 ms** | **0.97 ms** |
| 19,999.55 | 83 s | 2.80 ms | 0.91 ms |
| 19,999.8 | 125 s | 1.86 ms | 0.64 ms |

For any P in the printed range, F's query is in a region M never exercised long before t = 75 s. The mechanism needs no firmware magic number to be named, only a first-time arrival in new territory. The 12 ms line in particular, never crossed in M, is crossed in the hang window for P ≈ 19,999.45-19,999.53 us. **That is a one-parameter fit to one observation, not evidence.** It shows the candidate is consistent with the record. It does not show that it is the cause.

**What would make it the cause, and what is unknown.** No source says what the VideoCore firmware does with `0x00030006` and `0x00030046` at a given phase of the display, or with a property call a few ms after a `0x00048009`. Every such behaviour is **[unverified]**. Gate 0 rated the vsync tag hypothesis-grade (ADR-0084 Context 3).

There is one measured hint that the firmware is sometimes busy around the tag's return. The health round trip `hrt` has outliers of 1.8 ms on both boards, otherwise 14-19 us:
- F: 1,791 us at the t = 20 line;
- M: 1,832 us at t = 105 and 1,787 us at t = 205.

The model puts all three outliers within about 1 ms of the tag's return.

**Weaker alternatives, recorded.**
- **The flip's phase** (phi = -4,907). Constant since t = 0. Sitting (a)'s calibration posted at -5,000 and -4,000 us for 300 periods each, two posts a period, with no hang. Unlikely to give a repeatable time.
- **The cut**, core 0 only. Every path is bounded (section 4). It touches no hardware that M did not touch.
- **A PL011 stop**, section 2 (b). It has no mechanism.

## 6. Can a host test reproduce it?

**No.** There is no software wait to reproduce, and the host has neither VideoCore firmware nor the BCM2711 fabric.
- The explorer and the threads test model the cell protocol, and core 0 never waits in it by construction.
- T-CUT drives the real driver and the real `ks_cut` with an idealised core 2.
- None of them can show a platform stall.

What was run, in the scratch directory (since deleted), against the real header and the real `fc_read_stat` extracted from `main.c` at `14cceab0`:
- **T1:** `seq` odd for ever, as if core 2 died mid-write. `fc_read_stat` returns 0 in 0.1 us, which prints as `flip: torn`.
- **T2:** with `seq` even it returns 1.
- **T3:** N = 5 with core 2 dead. Every start state (shown index, busy set, 0-3 consumed publications) runs 200,000 cuts and publications: 0.17 s in all. Core 0 never waits, and `head - tail` stays at most 3.
- **T4:** `n = head - tail` over 1,000,000 protocol-reachable `back` words has a maximum of 4 iterations.
- **`sched.py`:** the core-2 schedule model of section 5, transcribed from the worker. It is validated against M's and F's `hage_ms`.

**A first T3 draft left `back` uninitialised before its prefill and spun for over two minutes.** That was a defect in my harness, and it was killed by PID. It does illustrate item E below: `fc0_cut`'s loop bound comes from a word core 2 stores.

## 7. Is D15 violated?

**Not by the code as built.**
- **D15.1** says "core 0 never waits for core 2". It holds on every core-0 path of the F image (section 4): publication is a store, a drop is a counter, the seqlock read is bounded, and the one wait (`fc_stop`) is bounded and never reached in a run.
- **D3.4** (the echo check) and **D3.6** (health "only when the next target is more than `H_guard` away") are implemented as written.
- The value 1 ms follows D11's rule from sitting (a)'s `hrt` maximum of 17 us.

**But the system-level promise built on D15.1 is contradicted by the board, if the cause is core 2's traffic.** D3.8's last row and D15.1 say "a hung mailbox on core 2 is therefore a frozen picture, never a stopped machine", and call the failure "strictly milder". That is a claim about the code, extended to the platform without a source.
- The firmware's behaviour under this traffic is **[unverified]**.
- On the board, the machine (core 0, the audio) stopped in the image whose one new hardware-facing party is core 2.
- Until the cause is known, the sentence "a strictly milder failure of the same fault" is not supported.

**A second finding, apart from the hang: A-1's `H_guard` was derived from a sample that missed the tail.** D11's rule takes 2 x `hrt` max. Sitting (a) measured 17 us. Both later boards show `hrt` up to 1.8 ms.
- With `H_guard` = 1 ms, a 1.8 ms query issued 1.0-1.8 ms before a target makes that flip late by up to 0.8 ms.
- That costs latency only under O2, and stays under `L_late`.
- A-1 says a number changed after a capture exists is a finding, not an edit. This is that finding.

## 8. Fix options (none implemented)

| | option | kind |
|---|---|---|
| **A** | **Tell the candidates apart first** (boots are Francesco's). Boot 1: F with `AM_FC_H_GUARD_US` 12,000 (M's value), all else equal, on *State of the Art* to t ≥ 260 s. If it passes, the health query is implicated. If it stops at the same t, the query is cleared, and phi or the cut becomes the next split: F with phi = 0, then F with cut = 0. Optional: F with the health query disabled. Each is a diagnostic image, not a product. | A diagnostic build. It changes an A-1 number after a capture exists, so it needs his decision, recorded as a finding (A-1's own rule). No ADR text changes for a research image. |
| **B** | Restore `H_guard` to 12 ms (or any value at least M's) in the product. | **ADR amendment.** D11's rule gives 1 ms from 17 us, so another value overrides the rule (annotation A-1 and D11). It also addresses the tail finding of section 7. |
| **C** | Pin the health query's phase: run it only right after a flip's reply (what M did in practice, by its guard), or only inside a phase window the boards have exercised. | **ADR amendment** of D3.6. |
| **D** | A liveness witness that does not depend on core 0's UART: a core-0 heartbeat read by an idle core, which prints core 0's last progress marker and core 2's state when core 0 stalls. This tells "core 0 stalled" from "the whole complex halted". | **ADR amendment:** D1.1 keeps core 3 idle, and D7.4 says nothing else prints. It could be a research image under Roadmap section 6. |
| **E** | Hardening: clamp the reserved-range count in `fc0_cut` (`smp_flip_cells.h:74-75`) to at most `FC_Q` (or N). The loop bound is taken from a word another core stores. Valid words keep it at most N - 1, but a corrupted `back` would loop up to 2^32 times on core 0. | **Implementation hardening** inside the ratified ADR: no rule changes, and D15.1 is strengthened. **Not the cause**: nothing suggests a corrupted word. The header is the explorer's measured text, so the explorer suite must be re-run and its state counts re-compared. |
| **F** | If A confirms that core 2's traffic can stop the machine: amend D3.8's last row and D15.1. The "frozen picture, never a stopped machine" sentence becomes a statement of what is known, and the default flip (D8) must not rely on it. | **ADR amendment**, his decision. |

**Implementation defects against the ratified ADR:** none found. Every option except E needs Francesco's decision. B, C, D and F are ADR amendments; A is a diagnostic decision.

## 9. State of the sitting

Boot 1 of sitting (b) did not complete: it stopped at t = 75 s. The F boot on *Capricorn One* stopped at the same point, and its capture was not saved.

This finding judges no outcome. Reading sitting (b) under D12.4 belongs to the orchestrating session and to Francesco. The next step is his choice among section 8's options, A first.
