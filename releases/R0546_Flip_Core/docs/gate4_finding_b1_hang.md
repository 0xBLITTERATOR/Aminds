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

---

## Addendum 1 (2026-10-17): the diagnostic boots, the bisection to the cut, and the hunt

**Model:** Opus 5.5 (`claude-opus-5-5`), assigned by the orchestrating session; the same recorded deviation as above (Q10 names Fable). Diagnosis only: no `src/` edit, the board not touched. The scratch work ran in `/home/francesco/projects/r0546-inv-scratch/`, deleted afterwards (section A6 describes each program).

### A1. The new evidence

**His words, as received:**
- D3's two short boots in `logs/r0546_d3_sota.log`: **"interrotti io"**.
- The real D3 kernel: **"il test D3 è arrivato sino in fondo"**.

| capture | kernel (banner) | differs from F in | firmware (`sd: fw=`) | last status line |
|---|---|---|---|---|
| `r0546_b1_f_sota.log` | `r0546-bench-f` | (F itself: cut on, phi -4,907, `H_guard` 1 ms) | 1779362425 | `t=75s frame=3756`, then nothing |
| (no capture) | `r0546-bench-f`, *Capricorn One* | title | old card | "T=75" (his word) |
| `r0546_d1_sota.log` | `r0546-diag-d1` | `H_guard` 12 ms | 1779362425 | `t=75s frame=3756`, then nothing |
| `r0546_d2_sota.log` | `r0546-diag-d2` | `H_guard` 12 ms, phi 0 (M's core-2 numbers) | 1779362425 | `t=75s frame=3756`, then nothing |
| `r0546_d3_sota.log`, boot 3 | `r0546-diag-d1` (copied by mistake) | as D1 | **1789397370 (the new card)** | `t=75s frame=3756`, then nothing |
| `r0546_d3_sota.log`, boots 1-2 | `r0546-diag-d1` | as D1, no diskette | 1789397370 | t=25, **powered off by him** ("interrotti io") |
| `r0546_d3bis_sota.log` | `r0546-diag-d3` (banner `flip-diag=D2`, no `flip-cut`) | **D2 with the cut off** | new card | **`t=265s frame=13271`**: `ratio=100`, no FATAL or WARNING, `throttled=0`; `cut=0 fl=12439 fp=12970 cdrop=301 fdrop=293 frep=548 mix=1074` |

**The capture line is not unique to F.** In every image (F, M, D1-D3) the status line at t = 75 carries `frame=3756`: the frame number is machine time, identical on any title. So the statement this finding can make is **"every cut-on boot stops between machine t = 75 s and t = 80 s (frames 3,756-4,006)"**, not "after frame 3,756".

**What the boots settle:**
1. **Section 5's candidate is retracted**: the health query's phase and `H_guard` 1 ms. D1 (`H_guard` 12 ms) and D2 (also phi 0) stop at the same point.
2. **The firmware is ruled out.** D3 boot 3 runs on the new firmware and stops at the same point.
3. **The display phase and core 2's timing are ruled out.** `r12` differs from boot to boot, and so do the core-2 counters at t = 75 (`cdrop` 58 / 64 / 99 / 75, `fdrop` 57 / 58 / 41 / 46). Five stops in the same 5-s window after 75 s is impossible for a memoryless race. The trigger is fixed in machine time and does not depend on core 2's phase.
4. **The bisection.** D3 differs from D2 only in the cut (both banners say `flip-diag=D2`). D2 stops; D3 runs to t = 265 s. **The cut path (`AM_CORES_FLIP_CUT`) is necessary for the stop.**
5. **D3 behaves as predicted.** Its `mix` = 1,074 is exactly T-CUT's independent count of wrap-spanning steps on *State of the Art* (part B 3.3).

### A2. D3 boot 1's `WARNING flip-stall pending=3 fields=50` before any `anchored` line

Every counter of that boot says **core 2 never finished its anchor**:
- `fl=0`, `fsync=0`;
- `fL=0`: no tag call completed in any window;
- `hage_ms` equals the uptime (5,187 ... 25,191): `t_read` is 0, so no health query ever ran;
- no `anchored` line: `FS_STATE` stayed 0.

Core 2 was therefore inside its first mailbox transaction, the first of the twelve vsync-tag calls, and **the new firmware never replied for the 25 s the boot ran**. Boot 2 had the same card, the same kernel and the same missing diskette, and it anchored normally (`fL=2652`). So the non-reply is one-off. It fits the row R-FLIP-FIRMWARE of ADR-0084 D3.8.

The rest of the line is the protocol working as designed:
- Core 0 published three buffers before core 2 took anything (`fp=3`).
- With N = 5, the screen's buffer is busy, D is in use and three are reserved, so no buffer is free. Every later cut is a `cdrop`: 247 at t = 5, 1,249 at t = 25.
- 50 fields with a publication pending and no movement of `tail` set `fstall` = 1 and printed the WARNING once (`main.c:1316-1327`).
- **The machine, the audio and the status lines ran on to t = 25 until he powered off.**

**This retracts the "platform class" of section 5.** A core 2 hung in the mailbox did *not* stop core 0 on the board, exactly as ADR-0084 D3.8 and D15.1 claim. The b1 hang is something else, and the bisection puts it on core 0's cut path.

### A3. The hunt: every counter, index, array and ring that only the cut path touches

The window is machine t 75-80 s: fields 3,756-4,006. Within it, cuts = `fp` + `cdrop` = frames exactly (3,756 at t = 75 on every boot). `fp` runs 3,657-3,698 at t = 75, so about 3,900-3,950 at t = 80; core 2's `fl` runs 3,378-3,402 at t = 75, so about 3,620-3,650 at t = 80.

| object | where | size or type | value in the window | verdict |
|---|---|---|---|---|
| `fc0_t.head` (`fp`), `fcut` | `smp_flip_cells.h:49` | 64-bit | about 3,650-3,950 | no wrap; slots taken `% FC_Q` (8) |
| `fc0_t.closing[]`, `nclosing` | `:49`, `fc0_cut :81` | 6 entries | at most N - 1 = 4 by construction (closing ∪ {D} is distinct and excludes the busy screen); host runs measured at most 2 at a governor call | in bounds (no guard; see A5) |
| `fc0_t.cdrop` | `:85` | 64-bit | 58-99 | — |
| the reserved-range loop | `fc0_cut :74-75` | `n = (uint32)head - tail` | at most 3 measured (bound N - 1) | bounded while `tail <= head`; core 2's `tail` is always a value of `pub.head` |
| `back` (`tail << 32 \| busy`) | `:45` | `tail` 32-bit | about 3,600-3,950 | no wrap |
| `pub.slot_idx[8]`, `slot_t[8]` | `:41` | ring of 8 | at most 3 unconsumed | no overrun |
| `fc_rows_after_marker[6]` | `am_fb_rpi4.h`, `fb_on_line :766-767`, `fb_on_frame :853-854` | uint32, indexed by D (0-4) | at most about 512 rows in a field; zeroed at the marker | in bounds |
| `fc_mix` | `publish_closing :1189-1193` | 64-bit | 0 | — |
| `fc_cut_hook`, `fc_cut_ctx` | `am_fb_rpi4.h`; written only by `am_fb_rpi4_set_cut_hook` (`main.c:2088`) and at init | pointers at `g_fb` + 208 / + 216 | — | the **only indirect branch on the cut path** (`fb_on_frame`: `ldr x1,[x0,#208]; ... br x16`) |
| core 2's `held_idx[6]` / `held_until[6]` | `smp_flip_cells.h:51` | 6 entries | at most 3 measured | in bounds |
| `stat.v[FS_NV]` | `:208-212` | 44 words in a 46-word span | fixed indices | in bounds |
| `fw_hist` | worker `:64` | bins clamped (`fw_add_hist`) | — | in bounds |
| `g_fc_stall_fields` | `main.c:1317` | reset each field `tail` moves | 0 | — |

**Nothing on the cut path reaches a size, a wrap or a threshold inside fields 3,756-4,006.**
- No structure on the path is 4,096 entries, 2^12, or a row-times-buffer product that ends there.
- The power-of-two crossings near the window are outside it or not the cut's:
  - `fp` and fields reach 4,096 only at about t = 82;
  - total rows drawn reach 2^20 at field 4,096;
  - the 4,096-sample `AM_PRES_SAMPLES` ring and the audio ring cap count samples, not fields, and run identically in D3.

**The compiled code was read, not only the source.** The cut-only functions in the D2 ELF (`build-r0546-diag-d2`) are `ks_cut`, `fb_on_frame`, `am_fb_rpi4_fc_publish_closing.constprop.0`, `fc_field` and `ks_field`'s cut branch. Each matches its source:
- `ks_cut` at 0x83920: the `g_fc_active` test, the two log bytes, the `set_field` store, the `ldar` of `back`, the reserved loop counting `tail` up to `(uint32)head`, the unrolled closing scan, and the free-buffer loop bounded by `nbuf`;
- `fb_on_frame`: the zeroing at `fb + 176 + 4·D` and the tail call through `fc_cut_hook`;
- `ks_field` at 0x8aa94: `bl publish_closing; bl fc_field`, then the governor's common tail.

No loop in them has a bound other than `nbuf`, `nclosing` or `head - tail`.

**Checked and rejected, recorded so nobody repeats them:**
- **The 2^32-tick wrap of the system counter.** It falls at uptime 79.54 s, which is machine t ≈ 78.6 s on every boot (`r12` ≈ 61.6-61.9 M ticks), inside the window for every title and firmware. But:
  - no 32-bit use of the counter exists on core 0 or in the worker (a scan of every `mrs cntpct_el0` in the D2 ELF and the worker);
  - M and D3 cross it and run on;
  - the host run of A6 (5) crosses it with the real worker and a counter scaled to the board's 54 MHz starting at 0.95 s, and does not stop.
- **LTO code-generation differences in the 68000 handlers.** `handle_adda_w_di`, `handle_suba_w_di`, `handle_jsr_ix`, `handle_pea_ix` and `handle_cmp_b_ix_dn` differ in size between images. The differences do not track the outcome: F and D1 (stop) equal D3 (runs); D2 (stop) equals M (runs). Noise.
- **Core 0's stack running into `fw_hist`.** `fw_hist` is the last `.bss` object and sits just below core 0's 16 KiB stack (`link.ld`), the same in every image. But the largest frames on core 0's paths are a few hundred bytes (`guest_run_kickstart` 496, `ks_storage_load` 432), and the cut adds no frame (`fb_on_frame` tail-calls `ks_cut`, a leaf).
- **A different build configuration.** The `CMakeCache` options of M and D2 differ only in `AMINDS_FLIP_CUT`, `AMINDS_FLIP_DIAG` and the image name; those of F and G only in the cut and the name.

### A4. Host reproduction: five runs of rising fidelity, none stops

All runs used the real `src/hal/rpi4/am_fb_rpi4.c` (the one counter substitution T-CUT makes), the real `ks_cut` extracted from `main.c`, and the real `smp_flip_cells.h`, with N = 5 and the ROM and diskettes read in place.

| run | machine | core 2 | core 0 governor | fields | result |
|---|---|---|---|---|---|
| (1) T-CUT, part B 3.3 | serial library | idealised (takes and releases at once) | publish only | 12,800 / 12,000 / 6,000 | no stop, mismatch 0 |
| (2) timed-core-2 harness | serial library | the header's `fc2_*` on a simulated 20,000-us clock, holds of `reply + 2P + m`, replies up to 3.8 ms, publication jitter 0-12 ms (`cdrop` about 25 %, a stress) | publish | 4,500 on *State of the Art* and *Capricorn One* | no stop; invariants M2/M3 and the closing checks 0 violations; `head - tail` at most 2; at most 3 holds |
| (3) as (2) | **`libaminds_machine_cores.a` (AM_CORES: the board's row-mark marker path)**, serial schedule | as (2) | publish | 4,500 | no stop; same chain as (2) |
| (4) as (3) | **AM_CORES with the cores schedule started and Denise's replay on a second thread**, the board's declared window | as (2) | publish | 4,500 | no stop; same chain |
| (5) the faithful run | AM_CORES, cores schedule, window, **paced to 19,967 us a field** | **the real `smp_flip_worker_main.c`** on a third thread, against a fake mailbox (offset echoed after 85 us, vsync tag blocking to a 19,999.5-us clock, health 15 us); D2's and F's numbers | publish **plus the real `fc_field`/`fc_read_stat`** extracted from `main.c` | 4,300 (past `fp` = 4,096) | **no stop**: `cdrop` 72-94 and `fdrop` 76-91 by field 4,000, the board's own figures; a variant with the counter scaled to 54 MHz from 0.95 s crosses 2^32 at field ≈ 3,935 and does not stop either |

An event trace of run (4) over 4,500 fields found:
- every marker carries `lace=0 lof=0`;
- exactly one marker between two governor calls;
- no first-time event anywhere in fields 3,756-4,006.

The field stream there is regular.

**Why T-CUT did not catch it, and why no host run has:**
- **Not because of the field count.** T-CUT runs the same `ks_cut` and driver over the same deterministic field stream through field 12,800, and run (5) adds the real worker, the cores schedule and real-time pacing.
- **T-CUT's specific blind spots, which (2)-(5) removed one by one without effect:**
  - the idealised core 2 (no holds, no `cdrop`, never two closing buffers);
  - the serial non-cores library (the marker taken from the timing, not from Denise's row mark);
  - no cores schedule;
  - no real time;
  - no `fc_field`.
- **What no host run has:**
  - the board's compilation and link (LTO, the board flags, the real `main.c` around the hook);
  - the board's memory: the real framebuffer at the VideoCore's address, the board `.bss` and its neighbours of `g_fb`;
  - the real caches and cache maintenance against the framebuffer;
  - the real mailbox and firmware;
  - the real PWM DMA.

**The defect lies in an interaction among those, on the cut path.**

### A5. Conclusion: the exact line is not found; what is established, and the next boot that would name it

**Established:**
1. **The stop is caused by the cut path.** D2 → D3 changes only `AM_CORES_FLIP_CUT`, and D2 stops while D3 runs.
2. **It is fixed in machine time**, between t = 75 and 80 s, on every cut-on boot. Neither firmware, nor `H_guard`, nor phi, nor the display phase matters.
3. **Core 0 stops without an exception and without a Denise-wait FATAL**, and with it the audio and the picture.
4. **The cut code, as source and as compiled for the board, has no loop or index that can run away for any value its inputs can take** (A3). Five host runs of increasing fidelity, the last with the real worker in real time, do not reproduce it (A4).

**What remains, ranked by what the evidence supports:**
- **(a) A wild jump through the cut hook.** `fb_on_frame` (`am_fb_rpi4.c:857-858`) is the only indirect branch the cut adds. It is reached once per field, inside the drain, from `g_fb.fc_cut_hook` / `fc_cut_ctx`, two words of core 0's `.bss` (`g_fb` + 208 / + 216). In D3 the words exist but are never read (the call is compiled out), so their corruption would be harmless there and fatal here.
  - A jump into code with no exception, for example the firmware's spin-table parking loop at address 0 or any polling loop, stops core 0 exactly as observed: silent, no FATAL, audio and picture gone.
  - **No writer of those two words other than `am_fb_rpi4_set_cut_hook` and `am_fb_rpi4_init` was found.** This is a hypothesis with a mechanism, not a finding.
- **(b) Work at the marker that the board treats differently from the host.** `set_field` and `fc0_cut` run inside the drain, at the end of a step, under the cores schedule, against the real framebuffer and a `back` line core 2 writes. Run (4) has the same order and does not stop; what the board adds is hardware.
- **(c) An interaction with the governor's cut branch on the board.** It publishes without `set_field` and without its own cut (`main.c:1393-1401`), and runs `fc_field` right after.

**The next boot that names the line** (diagnostic kernels like option A's, so his decision first; nothing is judged on them):
- **D4, the breadcrumb kernel: D2 plus a per-field trace on core 0 from field 3,700.**
  - At each field marker, before and after the hook, one short synchronous line (flushed, about 30 characters, about 1,500 characters a second, under the wire's 11,520) carrying the field number and `fc_cut_hook`'s value.
  - At the governor, a breadcrumb at entry, after `publish_closing`, after `fc_field` and at exit.
  - The last line before the stop names the phase in which core 0 stopped, and shows whether the hook pointer had changed.
  - **One boot of about 80 s answers "where".**
- **D5: D2 with `ks_cut` called directly from `fb_on_frame` instead of through the pointer.** It tests (a) on its own. If D5 runs to t = 260 s and D2 does not, the pointer, or memory it reads, is implicated.
- **D6: D2 with `ks_cut` doing only `set_field`, the cut back at the governor.** It splits (b) between `set_field` and `fc0_cut` at the marker.

**Fix options: none implemented, and the cut's fix waits for the line.**
- **Keep the cut off** in the product (`AMINDS_FLIP_CUT` off: D3's configuration, the shipped G image). That is ADR-0084 D6.3's own fallback and a decision for Francesco: D6 / Q2 (a) would not ship and C-PRES-MIX would not close. It needs an ADR amendment (or a recorded decision under D8) if it became the default.
- **Option E stays as written in section 8:** a bound on `fc0_cut`'s reserved loop. It is implementation hardening and **not** this defect's cause.
- **If D5 implicates the pointer:** replace the hook with a direct call under `AM_CORES_FLIP_CUT`. That is an implementation change within ADR-0084 D6.1's text, which says "a hook installed in the driver by `fc_start`"; strictly, the wording would need an annotation. Then find who writes `g_fb`.

**D15 under the new evidence.**
- **D3 boot 1 is board evidence for D15.1 and D3.8's system claim**, retracting section 7's doubt: a core 2 hung in its first mailbox call left core 0, the audio and the status lines running.
- **The b1 hang is a stop of core 0 on its own cut path**, and no evidence says core 0 was waiting for core 2. Whether it breaks D15.1's letter ("core 0 never waits for core 2") depends on the mechanism, which is not yet known. It does break the release's liveness in fact: the machine stops.

### A6. The scratch programs (deleted)

All were built against the worktree at `49d59d44` (`src/` equal to `eb88800e` for every file used) and the host libraries in `build-b2-host/` and `build_verify/`.

| program | what it was |
|---|---|
| `pict_timed` | T-CUT's `flip_cut_pict.c` with the idealised consumer replaced by a timed core 2 built from the header's `fc2_*`, plus invariant checks |
| `pict_timed_cores` | the same, linked to `libaminds_machine_cores.a` and built with `-DAM_CORES` |
| `pict_cores` | the same, plus `am_machine_present_window` with the board's window, `am_machine_cores_start` and a Denise worker thread running `am_cores_worker_run` |
| `pict_events` | `pict_cores` with a first-occurrence event trace (marker parity, markers per governor call, `nclosing`) |
| `pict_real2_*` / `pict_real3_D2` | `pict_cores` with the real `smp_flip_worker_main.c` on a thread (its counter read as `cntvct_el0`, its `FW_MMIO32` routed to a fake mailbox that processes each message synchronously), the shared block's `ctl` filled as `fc_start` fills it, the machine paced to 19,967 us a field, and, in `real3`, the real `fc_field` and `fc_read_stat` extracted from `main.c` |
| `pict_c0_F` | `real3` with every counter read the worker and the driver make replaced by a 54-MHz counter starting at 0.95 s, so that it crosses 2^32 at field ≈ 3,935 as on the board |
