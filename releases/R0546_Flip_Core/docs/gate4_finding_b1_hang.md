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

---

## Addendum 2 (2026-10-17): D4 and D5, the trace read, the layout confound, the next diagnostic, and the cut-off alternative

**Model:** Opus 5.5 (`claude-opus-5-5`), assigned by the orchestrating session; the same recorded deviation as above. Diagnosis only: no `src/` edit, the board not touched. Everything below was read from the captures and from the ELF files in the worktree's build directories, built from `ff610562` (D4, D5) and `eb88800e` (D1-D3).

### B1. The evidence

**His words, as received:**
- **"D4 è arrivato sino alla fine"**: `logs/r0546_d4_sota.log`, the trace kernel with the cut on. It ran to `t=305s` with no FATAL or WARNING, `ratio=100`, and the last status line reads `cut=1 mix=0 cdrop=545 fdrop=756 frep=1251`.
- **"D5 si è bloccato al medesimo punto del video di D2"**: `logs/r0546_d5_sota.log`, the cut called directly instead of through the hook. Its last line is t = 75, then nothing.

**Settled:**
1. **The hook pointer is not the cause.** D5 never reads `fc_cut_hook`/`fc_cut_ctx` and stops all the same. D4 read them at every marker and printed no `H` line: they never changed. Addendum 1's hypothesis (a) is closed.
2. **The stop is at the same picture.** His "medesimo punto del video" confirms what the captures say: the stop is fixed in machine time.

### B2. D4's trace, fields 3,700 to 15,270

There are 24,571 trace lines: 11,697 marker lines, 11,697 governor lines, one `S` line and 1,170 `F` lines.
- **The order is strictly regular.** Every field is `mkKM`, the marker with `ks_cut` entered and left, followed by `gpPG`, the governor with the publication and `fc_field`. That holds for every field from 3,700 to the end.
  - The four apparent "double" lines are wire damage, not doubles: NUL bytes inside a line, at fields 4,470, 4,480, 7,250 and 12,500, plus two at the start. Without the damaged lines the alternation is perfect.
  - No `mM` without `k`: `ks_cut` never returned early.
- **The state at the governor's entry (every tenth field, 1,170 samples):**
  - `n` (closing buffers) is 1 in 1,107 samples and 0 in 63 (the field was a `cdrop`); never 2 or more.
  - `head - tail` is 0 or 1.
  - D was in core 2's busy set 0 times.
  - The busy set held 3 buffers in 1,062 samples, 2 in 71, 4 in 32, 1 in 5.
  - D ran over all five buffers (0: 285, 1: 156, 2: 260, 3: 247, 4: 222).
- **Across fields 3,756-4,006, where D2 and D5 stop, nothing is irregular.** `n=1` and `head = tail` throughout (3,643 → 3,880). D sits at 4 on every sample from 3,770 to 4,000, with the busy set alternating `0b01011` / `0b01101`: a phase-locked run of the beat. The same kind of run recurs ten more times in the trace (for example 7,580-7,760, 9,640-9,760, 15,040-15,270), harmlessly. The first `cdrop` samples come at 4,010 and 4,020.
- **A correction to the brief.** It said the trace's first full line already shows `c=00000001:…`. It does not: the `S` line at field 3,700 reads **`c=00000000:F0B690A0`**. The counter's high word becomes 1 between the `F` lines of fields 3,930 and 3,940: **the 2^32 crossing falls inside the window where D2 and D5 stop** (machine t ≈ 78.7 s). D4 crossed it and ran on. So D4 does not show the wrap passed before field 3,700; it shows one cut-on kernel surviving it. The wrap stays rejected on the grounds of Addendum 1 A3 (no 32-bit use of the counter anywhere; a host run crossing it does not stop), not on D4's first line. That the crossing sits inside every stop window remains a coincidence that the next diagnostic should time-stamp (B5).

### B3. The confound in the bisection: the data layout follows the cut

`nm -n` of every image, over the addresses from `g_dump` to `g_fc_watch` (D1-D3 and D5 from `eb88800e`/`ff610562`, F from `14cceab0`):

| image | stops? | the 128 bytes before the shared block | right after `g_flip_shared` (block + 768) |
|---|---|---|---|
| F, D1, D2, D5 | **yes** | `g_fc_active` alone at `0x164a00` | `g_fb_mbox_closed`, `g_fb_mbox_warned`, `g_fc_last_tail`, `g_fc_stall_fields`, `g_fc_fstall`, `g_fc_said_stall` on line `0x164d80`, then `g_fc_watch` |
| M | no | `g_fb_mbox_closed`, `g_fb_mbox_warned`, `g_fc_snap_ok`, `g_fc_active` at `0x1649d0`-`0x1649dc` | `g_fc_snap` |
| D3, G | no (G not sat) | `g_fb_mbox_closed`, `g_fb_mbox_warned`, `g_fc_snap_ok`, `g_fc_active` at `0x164a00`-`0x164a0c` | `g_fc_snap` |
| D4 | no | `g_uart0_tx_tail`, `g_uart0_tx_head` | `g_uart0_tx_stalls`, `g_uart0_wait_hook`, ..., `g_fc_active` at `0x164d30`, `g_fc_watch` |

**The four stopping images share one data layout, and every passing image has another.** The compiler places these statics by their uses, so building the cut in or out changes the layout. D3 is "D2 without the cut" in its code **and** in its data layout after `g_dump`: `gate4_diag2_evidence/layout_d2_d4_d5.out` compared six symbols only and reported D3 = D2, which is true for those six and false for the block's neighbours. D5 keeps D2's layout and stops. D4 changes both the layout and the timing, and runs.

**So the evidence so far cannot tell "the cut's code" from "the data layout the cut's code produces".** Both stay candidates, and D4's survival is either its timing (about 3 ms of flushed prints a field, inside the drain and the governor) or its layout.

### B4. The cut path re-read for layout- or timing-sensitive errors

I checked each candidate the brief named against the D2 ELF.

| candidate | what was checked | finding |
|---|---|---|
| a race with core 2 on a cache line | `back` (`0x164b00`) and `stat` (`0x164c00`-`0x164d7f`) each on their own 128-byte cells. Core 2 writes only them, `fw_mbox`, `fw_hist` and its stack. Stat's last used byte is block + 752 and the struct is 768: no core-2 store reaches line `0x164d80` | no shared line; ordering by acquire/release (`ldar` in `ks_cut`, `stlr` in `fc0_publish`) |
| a race with core 1 | core 1 writes Denise's state and the cores cells inside `g_machine` (`0x529f80`...), far from `g_fb`/`g_flip_shared` | none on the cut path |
| a missing barrier or clean | the publication's release store follows `fb_clean_lines`' `dsb sy`; `ks_cut` publishes nothing | none found |
| cache maintenance on a wrong range | the whole image has **no `dc ivac`** (invalidate-only, the only operation that can lose a neighbour's data): `dc cvac` (framebuffer cleans, init), `dc civac` (core 2's `fw_mbox`; core 0's closed `mbox_call`; `smp_fetch`), one `dc cisw` at boot. A clean or a clean-and-invalidate cannot corrupt memory, whatever its range. The framebuffer cleans cover `base + closing[i]·height·pitch` for one buffer, `closing[i] <= 4` | cannot corrupt |
| an out-of-bounds write into a neighbour | every store the cut path makes is relative to `&g_fb`: `set_field` (+84/+88), `nclosing` (+148), `closing[]` (+124..+144, index at most 4 by construction and at most 1 observed), D (+120), `fcut`, `cdrop`; `fb_on_frame`'s zeroing at +176 + 4·D | all inside `g_fb` (224 bytes); `g_fb`'s neighbours (`g_gov` before, `g_disk_select` after) are the same in D2 and D4 |
| the marker work at the long step | `max_step_cck=41984`, `pres_inline=0`, `pres_peak=200/706` at t = 75 in D2-D5 and M alike; the host runs replay the same long step through the same cut code | nothing cut-specific |

**Conclusion of the re-read: no defect is visible in the cut path's code or its compiled form.** The board-only factor is either a timing interaction or a data placement, and the code alone cannot say which.

### B5. The single most discriminating next diagnostic

**D7: D2 exactly, plus a watchdog on core 3 that dumps what core 0 was doing.** It keeps D2's `.bss` byte for byte and D2's timing to within single stores.
- **The breadcrumbs.** Core 0 stores a breadcrumb (event id, machine field, full 64-bit counter) into a 64-entry ring at a fixed address **outside `.bss`** (for example a page above `_stack_top`), so `nm` shows D2's data layout unchanged. The events: step start and end, drain start and end, `on_frame`, `ks_cut` in and out, governor in, after the publication, after `fc_field`, out, the audio producer in and out, the status print in and out, each cores wait in and out.
- **The watchdog.** Core 3, idle today, polls the ring's head every 10 ms. If it stops moving for 500 ms, core 3 writes directly to the PL011, polled, without the driver's ring:
  - the last 64 breadcrumbs;
  - the words `g_fc_active`, `g_fb_mbox_closed`, `g_fb.fc` (D, `nclosing`, `closing[]`, `head`), `fc_cut_hook`;
  - `back`, `pub.head`;
  - a hex dump of `0x164a00`-`0x164a80` and `0x164d80`-`0x164e00` (the two neighbourhoods B3 singles out).
- **What one boot gives.** If D7 stops like D2, a single boot gives: the phase core 0 stopped in, the exact counter value (against the 2^32 crossing), and whether any of those words changed. If D7 does not stop, its own tiny perturbation masked it, which itself says "timing", and the next step is D6.
- **D6: D2 plus a timing-only delay** (a busy-wait the length of D4's flushes at the marker and at the governor, no new data). It answers "timing or layout" in one boot. Its `nm` must equal D2's, checked before the sitting. It can be booted in the same sitting as D7 (about 3 minutes each).
- **What it needs.** D7 runs code on core 3, which ADR-0084 D1.1 keeps idle. As a diagnostic kernel only (option A's precedent, never a product), it needs Francesco's go-ahead as D1-D5 did.

**An honest estimate of the sittings still needed:**
- **If D7 stops as D2 does:** one sitting names the phase, and very probably the mechanism. A fix then needs one confirmation sitting (the fixed F to t = 260 on the three titles, inside the restarted sitting (b)): **two sittings** in that case.
- **If D7 masks the stop:** D6 in the same sitting tells timing from layout, and a third, targeted kernel follows: **three or more**.
- I cannot promise fewer. Six diagnostic boots have narrowed it from "the platform" to "the cut, or the layout it produces", but the remaining factor is one the host cannot model.

### B6. The alternative: ship the flip core with the cut off

**What D3's configuration is.** `AMINDS_FLIP_CUT` OFF: the same cells, the same five buffers, core 2's flip at the display's blank, and the cut at the governor's step end. That is ADR-0084 D6.3: "with the flip core on and the cut off, the same cell protocol runs with the cut performed at the governor's step end, where the flip stood: the picture is Form H (T2 present), the buffers and the flip are the new ones". **D3 ran clean to t = 265 s** (one boot, *State of the Art*, D2's core-2 numbers). The G image (F with the cut off, A-1's numbers) is built from `14cceab0` and has not been sat.

**What it delivers:**
- **T1 removed.** The flip no longer lands mid-scan: core 2 issues it at a phase of the display (the purpose of R0510-B and of Q1 (a)).
- **T2 remains.** On a step that spans a field wrap, the presented frame holds rows of two fields: **`mix` = 1,074 of 12,970 publications on *State of the Art* over 265 s (8.3 %)**, exactly T-CUT's independent count of wrap-spanning steps, and **0 on *Capricorn One* and *Workbench 1.3*** (part B 3.3). That is HEAD's and R0543's picture today (Form H): no regression against the shipped image, but not the one-field-per-frame picture Q2 (a) chose.
- **The cadence cost** is recorded, not judged (A-Q4 (b)): `cdrop` + `fdrop` + `frep` = 1,142 on D3's run.

**What it needs:**
1. **Francesco's decision.** Q2 (a), the cut at the marker, would not ship. ADR-0072 Q7 / C-PRES-MIX would stay open rather than close at the freeze, and his statement on tearing would be read against T2 remaining on *State of the Art*.
2. **An ADR-0084 amendment**, because the cut-off configuration exists in the ADR as a diagnostic and measurement image (D6.3, D9.7, D12.6), not as the product:
   - **D8.5's default rule** ("`AMINDS_FLIP_CUT` ON iff the core is", OB-4) becomes cut OFF in the shipped image.
   - **D12.3 F6** ("`mix` = 0 in every window (the cut is on)") becomes "`mix` recorded", or the rule reads a cut-off boot as row 6 (STOP).
   - The run sheet's tearing questions follow.
   - The cut stays compiled as an option under investigation (`AMINDS_FLIP_CUT`), off by default.
3. **The sitting it already needs anyway.** A-1's numbers are suspended since the firmware changed (`main` at `5c00b945`), so sitting (a)'s calibration is repeated on the new firmware before any product image is judged. The cut-off product would be the G image at the new A-1 numbers.
4. **No new code.** The cut-off path is the measurement image's (part A), proved on the host (T-CUT's cut-off build, `mix` = 1,074) and on the board (M to t = 260, D3 to t = 265).

**Weighing it.**
- **For:** it unblocks R0546 with what is proved: the flip core works and T1 goes, and the cut is kept for a later release once B5 has found its defect. That would be an honest split, with the open defect carried as a register row.
- **Against:** it ships a known-defective option, compiled but off. If the defect is in fact layout-dependent (B3), the cut-off image's correctness rests on its layout too, until the cause is known. D3 and M passing are two boots, not a proof.
- **Recommendation:** run D7 (and D6) first, in the same sitting as the restarted calibration. Take the cut-off route only if that sitting does not name the line. Either way the decision is Francesco's.

---

## Addendum 3 (2026-10-17): D7's watchdog dump decoded; core 0 never leaves `am_fb_rpi4_fc_publish_closing`

**Model:** Opus 5.5 (`claude-opus-5-5`), assigned by the orchestrating session; the same recorded deviation as above. Diagnosis only: no `src/` edit, the board not touched. Symbols are from `build-r0546-diag-d7/aminds_rpi4_boot.elf` (built from `acc0cd23`; its `.data`/`.bss` equal D2's by `nm`, as `b09146f5` records).

**His words, as received:** **"Avvio 1 e 2 completato log e foto nella directory indicata, avvio 3 bloccato a t=75 anche il quaesto caso il log disponibile nella directory indicata"**. The captures are `logs/r0546_f1_probe.log` and `logs/r0546_f2_cal.log` (with `logs/r0546_r_foto/`), and **`logs/r0546_f3_d7_sota.log`**. D6, boot 4, has not been reported at the time of writing.

### C1. The dump, decoded

**The header.** `stall ms=500 k=1 n=64265632 t=00000000fda72e2d a=0000000002fb3b7b`:
- The recorder was armed at CNTPCT `0x2fb3b7b`, which is 0.926 s of uptime, at `fc_start`.
- The dump fires 500 ms after the last crumb.
- The second dump (`k=2`, `stall ms=11523`, the same `n`) shows core 0 still stopped 11.5 s later: it is a permanent stop, not a long stall.
- `pc: not readable`, as designed.

**The last crumbs.** Ids from `flip_diag_watch.h`; CNTPCT runs at 54 MHz.

| crumb | id | field | CNTPCT | meaning |
|---|---|---|---|---|
| …624 | 13 STEP_IN | 3875 | `fc0a5f3a` | the last step begins (field 3875 ran many tiny steps, about 1 µs each, alternating 13 and 14) |
| …625 | 2 MARK | 3876 | `fc0a6737` | the field marker, inside that step's drain |
| …626 | 3 CUT_IN | 3876 | `fc0a6740` | `ks_cut` entered |
| …627 | 4 CUT_OUT | 3876 | `fc0a6760` | `ks_cut` returned, after 0.6 µs |
| …628 | 14 STEP_OUT | 3876 | `fc0a6761` | the step returned |
| …629 | 1 FIELD | 3876 | `fc0a6773` | `ks_field` entered |
| …630 | 5 GOV_IN | 3876 | `fc0a6781` | the governor's cut branch |
| …631 | 6 PUB_IN | 3876 | `fc0a678a` | **`am_fb_rpi4_fc_publish_closing` called. No crumb follows.** |

The last-of-kind table agrees:
- PUB_OUT (7) and GOV_OUT (8) last at field 3875, CNTPCT `fbfa40be` / `fbfa40cf`. That is exactly one field (1,058,508 ticks, 19.6 ms) before this PUB_IN.
- DRAIN (9/10) last at field 3875.
- STAT (11/12) at field 3756: the t = 75 line, the last printed.

**Where it stopped in time.** At `fc0a678a` = 4,228,540,298 ticks = **78.306 s of uptime**. `g_gov` (B dump, `0x1642f0`) gives `t0` = `0x3036e9b` (0.936 s), `cck0` = `0x114aa` and `freq` = 54,000,000, so this is **machine t ≈ 77.37 s, field 3,876**. The 2^32 crossing (79.536 s) is **1.23 s later**: the stop is not at the wrap. This settles B2's open coincidence.

**D: `g_fb.fc` (`fc0_t`) at `0x164380`.**
- `head` = 3,770 (`0xeba`);
- `d` = 2;
- `closing[0]` = 1, `closing[1..5]` = 0;
- `nclosing` = 1;
- `nbuf` = 5;
- `cdrop` = 105 (`0x69`);
- **`fcut` = 3,771 (`0xebb`)**.

`fcut = head + 1` with `nclosing = 1`: the cut at field 3876's marker closed buffer 1, and **`fc0_publish` never ran** (it would have made `head` 3,771 and `nclosing` 0). Every value is in range.

**K: `back` at `0x164b00`** = `0x00000eba_00000001`: `tail` = 3,770 = `head` (core 2 consumed everything published), and `busy` = {0}. Buffer 0 is on the screen, and no hold remains, as expected 0.5 s after the last publication.

**A: `0x164980`-`0x164b00`.** This is `g_fc_active`'s cell and its neighbours (`flip_diag_watch.c:385`), not audio or DMA state as the brief guessed:
- the tail of `g_dump` (zeros);
- **`g_fc_active` = 1** at `0x164a00`;
- the start of `pub`.

**S: `g_flip_shared` ± 128 bytes.**
- **`pub`:** `head` = 3,770; the slots `slot_idx[0..7]` = 3, 0, 4, 3, 0, 1, 2, 4; the slot for publication 3,769 (index 1) is buffer 0, stamped `fbfa40bd`, one tick before field 3875's PUB_OUT.
- **`ctl`** (`0x164b80`): `start` = 1, `stop` = 0, `nbuf` 5, `height` 512, `hold_margin` 1,000, `phase` 0, `mode` 0, `health` 1,000, `reanchor0` 100, **`h_guard` 12,000**, `l_late` 10,000, `win` 5,000, `shown` 0, `pitch` 2,560. These are D2's numbers.
- **`stat`** (`0x164c00`), `seq` = 186 (even, not torn): `state` 1, `fl` 3,627, `fdrop` 37, `frep` 118, `fskip` 2, `fsync` 5, `win` 15, `fage` 10,939/15,085, `fph` 5,400/8,900/12,800, `fskew` max 8, `frt` 53/52/104/2,503, `hrt` 11/13, `fL` 19,944, `temp` 47,188, `throttled` 0, `t_read` `fbe8afe4`, `period_us` 20,000, `r12` 62,924,951.
- **The line after the block** (`0x164d80`): `g_fb_mbox_closed` = 1, `warned` 0, **`g_fc_last_tail` = 3,769**, `stall_fields` 0, `fstall` 0, `said_stall` 0, then `g_fc_watch`, an exact copy of window 15's `stat`.

All of S is consistent with a healthy core 2. **None of the B3 neighbourhood words is corrupted.**

**B: `g_fb` ± 64 bytes.**
- base **`0x3e5ba000`** (bus `0xfe5ba000`, alias 0b11);
- pitch 2,560, width 640, height 512, depth 32, `ready` 1, `double_buffered` 1;
- `flip_resp` = `0x80000000`, `fc_virt_h` 2,560, `fc_nbuf` 5;
- `fc` as in D;
- `fc_rows_after_marker[]` all 0, `fc_mix` 0;
- **`fc_cut_hook` = `0x83930` (`ks_cut`), `fc_cut_ctx` = `0x164310` (`&g_fb`)**;
- then `g_disk_select` (its catalogue string "State of the Art (Spaceballs).adf").

### C2. Where inside `publish_closing` core 0 can stop

`am_fb_rpi4_fc_publish_closing` (`am_fb_rpi4.c:1181-1201`; in the D7 ELF the outlined `am_fb_rpi4_fc_publish_closing.constprop.0`, as in D2) does four things:
1. **The mix loop** over `nclosing` = 1: one load. It cannot stop.
2. **`fb_clean_lines` on buffer 1**: `0x3e5ba000 + 1·512·2560` = `0x3e6fa000` to `0x3e83a000`, 1,310,720 bytes, 20,480 `dc cvac` at the 64-byte stride. The wait hook is called every 1,024 lines (20 calls); `g_wait_hook` is `hal_wait_cb` = `am_audio_rpi4_drain` (`dma_produce` → `am_pwm_dma_service` → `append_segment`/`dma_fill`/`rs_take`, the DMA and PWM MMIO reads, `mmio_clean`) followed by `kbd_input_poll` (`uart0_getc_nb` until the RX FIFO is empty).
3. **The CNTPCT read.**
4. **`fc0_publish`**, not reached (C1, D).

**So core 0 stopped inside step 2: the clean loop or one of its 20 hook calls.**

Every loop on that path was read in the board code; each is bounded by its software alone:
- the clean loop by `end` and the stride;
- `am_pwm_dma_service`'s append loop by `nseg - 1`;
- `rs_take` by the ring;
- `mmio_clean` by its length;
- `pwm_delay` and `pwm_space` by constants;
- the chain's re-fetch self-test by three laps;
- `kbd_input_poll` by the RX FIFO.

That leaves **three ways to stop silently, with no exception and no FATAL**:
- **(i) The clean loop never ends because the stride it reloads reads 0.**
  - In the board code the loop reloads `g_clean_stride` (`.data`, `0x163cb4` in D2/D5/D6/D7) at every step: `ldr w1, [x21, #3252]` at `0x83b44`, `0x83b74`, `0x83b88`, `0x83b9c` of the D2 function, because the hook call and the `dc` asm clobber memory.
  - With a stride of 0, `p` never advances, the hook keeps being called every 1,024 iterations, the audio producer drains a ring that nothing refills (silence), and the picture freezes. These are exactly his symptoms.
  - **No writer of `g_clean_stride` after `am_fb_rpi4_init` is known, and the dump did not include it.**
- **(ii) A bus stall on a memory or MMIO access inside the hook**: the DMA channel's `CS`, `CONBLK_AD`, `TXFR_LEN`; `PWM_STA`; the UART's `FR`/`DR`. Or a stall on a `dc cvac` of the framebuffer.
  - A read from a peripheral that never answers stops the core without an exception.
  - The same reads run in the cut-off images, from `ks_drain`, the governor's wait and the UART waits. So if this is the mechanism, what the cut changes is the context, not the access.
- **(iii) An unbounded software loop on the path.** **None exists** (above).

### C3. Why only the cut configuration reaches it: what the evidence does and does not say

**Where and when `publish_closing` is called.**
- **Cut off** (D3, M): from `gov_present_gated`'s not-cut branch, through `fc_cut_publish`, immediately after `fc0_cut`, under the lace gate. LTO inlines it into `ks_field` (the D3 ELF has no `publish_closing` symbol; its clean loop is at `ks_field+0xd6c`, reloading the stride the same way, `ldr w1, [x2, #4]`).
- **Cut on** (F, D1, D2, D5, D7): at the top of the cut branch, every field, after `ks_cut` has already closed the buffer and moved D at the marker. LTO keeps it outlined as `.constprop.0`.
- **Its arguments and the closing buffer are the same kind in both:** one buffer, cleaned whole, the same hook.
- **Re-entrancy: none.** `hal_wait_cb` reaches the audio ring and the UART RX only, never `am_bus_present`, `ks_cut` or `fc0_*`. `am_bus_present` guards itself with `draining`, and the drain does not run from any hook. The cut's state (`fc`) is not touched by anything the hook reaches.
- **A DMA control block or FIFO state:** `append_segment`'s CBs live in `g_audio`'s store (`0x525db8`...), written and cleaned by core 0 alone. Nothing on the cut path touches them, and the dump does not cover them.

**The configuration difference is still confounded with the data layout** (Addendum 2 B3), and the D7 data confirm it is the layout that travels with the hang:
- The `.data` section is 8 bytes: `g_clean_stride` and `g_fc_virt_req`, the last objects before `__bss_start`.
- In **every stopping image** (F, D1, D2, D5, D6, D7) **`g_clean_stride` comes first**. In M, D3 and G, `g_fc_virt_req` comes first and `g_clean_stride` sits after it. D4 (stride first, but at `0x163d34`, and with ms of prints) is the one exception.
- The `.bss` neighbourhoods of B3 likewise travel with the cut.
- **A fixed-address stray write is excluded:** F's stride is at `0x163ccc`, D3's `g_fc_virt_req` is at `0x163ccc`, and F stops while D3 runs.

The evidence therefore narrows the place (inside the publication's clean, at field 3,876, in machine time) but not yet the agent.

**D6** (D2's layout, D4's timing as a busy-wait) decides between the two remaining explanations of D4's survival:
- **If D6 stops**, the trigger travels with the layout, and (i) becomes the leading mechanism.
- **If D6 runs**, the trigger is timing-sensitive, which favours (ii).

### C4. The next instrument, if D6 does not settle it: D8 = D7 plus four probes, D2's layout kept

1. **Crumbs inside the clean.** Before and after each `g_wait_hook` call in `fb_clean_lines`, and every 4,096 lines a crumb carrying the line address. A stride of 0 shows as the same address repeating with hooks in between. A stall shows as a missing "after".
2. **Crumbs inside `hal_wait_cb`:** audio in, after `dma_produce`'s `PWM_STA` read, after `am_pwm_dma_service`'s `CS` / `CONBLK_AD` / `TXFR_LEN` reads, audio out, `kbd` in and out. The last crumb names the access that never completed.
3. **The watchdog also dumps** `g_clean_stride`, `g_fc_virt_req`, `g_wait_hook`, `g_wait_hook_ctx` and the 64 bytes around `.data`.
4. **The watchdog then probes the peripherals itself**, printing each label *before* the read: `PWM_STA`, the DMA channel's `CS`, `CONBLK_AD`, `TXFR_LEN`. If core 3 prints a label and nothing after, that peripheral's bus is hung (ii); if every read returns, the bus is alive and (i) or a core-local cause remains.

Each probe is a one-instruction crumb, the form D7 used to keep `nm` equal to D2's. Building it is a diagnostic kernel, so his decision first.

**Fix direction once the agent is named (none implemented):**
- **Under (i):** make the clean's stride a local constant computed once (or a `const` from `CTR_EL0` at init, passed in), so that no memory word can stall the loop. Then find who writes `g_clean_stride`.
- **Under (ii):** a bounded wait or a guard on the peripheral read. Under ADR-0084 D3.8's reasoning it may need its own decision, because it touches the audio path (ADR-0056), not the flip core.
- **Either way,** the cut-off alternative of Addendum 2 B6 remains available, with the caveat B6 states: the cut-off images' safety from this defect is a property of their layout until the agent is known.

### C5. D6 stopped too: weighed with D7's location

**His words, as received:** **"AVVIO 4: D6 si è bloccato al t=75. Confermo che la scheda aveva ancora il start4.elf e fixup4.dat del 6 ottobre, nessun armstub*.bin, e config.txt di main senza modifiche."** The capture is `logs/r0546_f4_d6_sota.log`: banner `r0546-diag-d6`, last line `t=75s frame=3756`, no FATAL or WARNING. The firmware, armstub and `config.txt` are those of the D7 boot.

**What D6 removes.** D6 is D2's layout with D4's print cost as a busy-wait (`flip_diag_pace.c`, `fdp_busy`: a spin on CNTPCT). **The time spent does not rescue D2's layout.**

**D4 and D6 still differ in two ways**, and D4's survival must come from one of them:
- **(1) The data layout.** 57 objects moved in D4 (Addendum 2 B3); its `.data` sits at `0x163d34`.
- **(2) What D4 did while it waited.** Its waits were `uart0_tx_flush`, whose loop calls the UART's wait hook, `hal_wait_cb`, between transmitted bytes (`uart0.c:217-222`). So for about 3 ms a field D4 ran **the audio producer** (`am_audio_rpi4_drain` → `dma_produce` → `am_pwm_dma_service`) and **the UART RX drain** thousands of extra times. D6's spin calls nothing.

**Together with D7's location**, inside the publication's buffer clean, whose only outside calls are the 20 `hal_wait_cb` calls, (2) has weight. **Addendum 3's mechanism (ii) is narrowed to (ii'): the audio producer, called from the wait hook inside the clean, takes a path that never returns at field ≈ 3,876.**
- D4 kept the DMA queue topped up by constant extra producer calls. So at the critical moment the producer inside the clean would find no free segment and append nothing: no `dma_fill`, no CB writes and cleans, no links.
- In D2, D6 and D7 the queue has just been drained by the long steps around t = 75. Every image shows `fill_min` 1,830, `lead_min_us` -1,856 and `late=3` there, and the audio window's `rs_step` minimum. So the producer inside the clean appends.
- **What (ii') still has to explain:** why the cut-off images, which run the same producer from the same clean at the same machine moment, survive. The candidates are again their layout, which moves `g_audio`'s neighbours too, or the cut-only call structure (`publish_closing` outlined, with its own frame, rather than inlined into `ks_field`). **No code defect in the producer has been found**: every loop in it is bounded (C2).

**(i), the stride reading 0, is not excluded by D6.** It travels with the layout and would stop D6 just as it stops D2.

### C6. The most discriminating next boots (diagnostic kernels; his decision first; each keeps D2's `.data`/`.bss` by `nm`)

- **D9: D2 with the wait-hook call removed from the publication's clean only.** The clean in `am_fb_rpi4_fc_publish_closing` runs without `g_wait_hook`; the init clean, the UART waits, `ks_drain` and the governor's wait are unchanged. Code change only, no new data.
  - Under (ii') D9 runs past t = 80, perhaps with a brief audio dip at each clean.
  - Under (i) it still stops (a stride of 0 spins with or without the hook), now with the audio going silent at once instead of after the ring empties.
  - **One boot tells (i) from (ii').**
- **D8 (C4): D7 plus the crumbs inside the clean and inside `hal_wait_cb`, the `.data` dump, and core 3's labelled peripheral probes.** If D9 runs, it names which access in the producer never completes. If D9 stops, it shows whether the clean's address stopped advancing.
- **Order:** D9 first, because it is the cheaper build and the sharper answer. D8 in the same sitting, if he agrees to two boots.

**What the decision would be after them.**
- **Under (i):** an implementation fix inside the ratified ADR: the stride becomes a value computed once and passed, not a memory word reloaded in the loop. Then the writer is found.
- **Under (ii'):** a fix in the audio producer's path, or simply no producer call inside the publication's clean. That touches ADR-0056's (audio) "every wait feeds the FIFO" rule as R0447 and R0453 applied it to `fb_clean_lines`, and needs its own annotation and his decision.
- **Either way:** a confirmation sitting on the three titles.

---

## Addendum 4 (2026-10-17): D9 passed; the hook path examined; the root cause not yet at instruction level; the smallest confirming boot for Francesco's "b"

**Model:** Opus 5.5 (`claude-opus-5-5`), assigned by the orchestrating session; the same recorded deviation as above. Diagnosis only: no `src/` edit, the board not touched. Code was read in the D2 ELF (`build-r0546-diag-d2`) and the sources at `4da8513d`.

**His words, as received:**
- **"D9 è arrivata sino in fondo."** The capture is `logs/r0546_g1_d9_sota.log`: banner `r0546-diag-d9`, to `t=255s frame=12770`, `ratio=100`, `cut=1`, `mix=0`, no FATAL or WARNING, `fifo_empty_drains=0`, `max_drain_gap_us=14020`, `fill_min` 2,162, `throttled=0x00000000`.
- **His decision on the fix: "b"**: find and fix the real defect in the hook and producer path within the ratified ADRs. D9's avoidance is the fallback only.

### D1. What D9 proves, and what it does not

- **D9** is D2 with one change: the publication's clean (`am_fb_rpi4_fc_publish_closing`) calls `fb_clean_lines_nohook`, the same loop without the `g_wait_hook` call (`am_fb_rpi4.c`, under `AM_CORES_FLIP_DIAG_NOHOOK`). D2's `.data`/`.bss` are kept by `nm`.
- **It ran to the end.** So the stop requires **the wait hook, `hal_wait_cb`, called from inside that clean**. Without it the audio did not starve (`fifo_empty_drains=0`, `max_drain_gap_us` 14,020, as in M).
- **D9's loop still reloads `g_clean_stride` at every line** (the `dc` asm clobbers memory). A stride corrupted *independently* of the hook would still have stopped D9. Mechanism (i) of Addendum 3 is therefore excluded except in the form "the hook's execution corrupts the clean's state", which D2 below finds no code for.

### D2. The hook path, examined in the board's code

`hal_wait_cb` (D2 ELF `0x8b170`) runs either `am_audio_rpi4_drain.part.0` (the polled drain) or `dma_produce` (the DMA producer), then tail-calls `kbd_input_poll`. `dma_produce` reaches `am_pwm_dma_service` (inlined), which calls through the port (`mmio_cs`, `mmio_conblk_ad`, `mmio_txfr_len`, `mmio_now`, `mmio_clean`, `mmio_barrier`, `mmio_quiesce`, `mmio_arm`) and the source (`dma_prefill_ready`, `dma_can_fill`, `dma_fill` → `rs_take`). On a failure it runs `chain_fail` → `mmio_quiesce` → `dma_reset_channel`, then `pwm_fifo_restart` and the switch to the polled drain.

| question | finding |
|---|---|
| **an unbounded software loop?** | none. The append loop is bounded by `nseg - 1`; `rs_take` by the ring; `dma_fill` by `npairs`; `mmio_clean` by its length; `dma_reset_channel` by `DMA_RESET_SPINS` (1,000); `mmio_quiesce` by its deadline (1 ms); `pwm_delay`/`pwm_space` by 300; the re-fetch self-test by three laps; the polled drain (`am_audio_rpi4.c:525-549`) ends on `PWM_STA.FULL1` **or** on the ring running empty after a pair, so at most a ring's worth; `kbd_input_poll` ends when the RX FIFO is empty |
| **a callee-saved register the hook fails to preserve?** (the clean loop keeps `p`, `end` and the stride's base in x19-x21 across the call) | a path-sensitive check of the D2 code (every path from entry to `ret` or tail-call, tracking saves and restores of x19-x28) over `hal_wait_cb`, `dma_produce`, `kbd_input_poll`, `am_audio_rpi4_drain.part.0`, `dma_fill`, `dma_can_fill`, `mmio_quiesce`, `mmio_arm`, `mmio_clean`: **all preserve them**. No inline assembly on the path declares fewer clobbers than it writes (only `dsb`, `isb`, `mrs` and `dc cvac`) |
| **a stack overflow into the caller's frame?** | no variable-index store to the stack in `dma_produce` or `kbd_input_poll`; their frames are 224 and 208 bytes; the one `memset` (`kbd_input_poll` → `memset.constprop.0.isra.0`, 16 bytes) zeroes a global (`x21 - 0x88`), not the stack |
| **re-entrancy?** | none. The hook reaches the audio ring, the DMA store, the PWM, the DMA channel and the UART RX. It never reaches `am_bus_present`, `ks_cut`, `fc0_*` or `g_fb` |
| **a control block or source buffer in memory the publication's clean touches?** | no. The CBs and segments are in `g_store` (`0x4f1480`, 0x48c0 bytes) and the chain in `g_chain` (`0x1640e0`, 0x1a0 bytes), the same addresses in D2, D3 and M. The clean covers `0x3e6fa000`-`0x3e83a000`, the framebuffer in the VideoCore's region |
| **the coherency of the CB area** | `append_segment` writes the segment, the hold and both CBs, cleans each with `dc cvac` and `dsb sy` before linking; the link is written in both places and cleaned again before the second `dsb sy` (`am_pwm_dma_rpi4.c:326-377`). That is ADR-0056's ordering, and the image has no invalidate-only operation (Addendum 2 B4) |
| **`pwm_fifo_restart`** | three register writes with `pwm_delay` spacing, reached only after a chain failure, which ends with the polled drain, itself bounded (above) |
| **the UART RX drain** | it reads `FR` and `DR` until `RXFE`. No input was connected (`kbd_present=false`, `uart_rx_overruns=0` on every line), so it returns on its first read |

**Conclusion of the reading: no software defect on the hook path can keep core 0 inside it**, in any state its data can take. **What remains is an access that never completes** while the hook runs inside the publication's clean:
- a DMA channel register (`CS`, `CONBLK_AD`, `TXFR_LEN`, `DEBUG`);
- a PWM register (`STA`, `FIF1`, `CTL`, `DMAC`);
- the UART's `FR`;
- or one of the producer's own `dc cvac`/`dsb`, issued while the clean's 1.3 MB of write-backs to the VideoCore's region are in flight.

**The D7 dump cannot say which:**
- its A, S and K regions are the flip core's cells and `g_fc_active`'s neighbourhood, not the audio state;
- `g_chain` (`0x1640e0`-`0x164280`) ends just below the B dump's first address (`0x1642d0`);
- `g_audio` and `g_store` were not dumped.

**Why only this configuration, in the evidence so far.** The same hook runs inside a 1.3-MB framebuffer clean:
- every field in the shipped R0543 image (its flip clean);
- in the cut-off images (M to t = 260, D3 to t = 265: the same `publish_closing`, inlined into `ks_field`);
- from `ks_drain`, the governor's wait and the UART waits everywhere.

None of those has stopped. The cut-on images stop at field ≈ 3,876 every time, unless the producer is kept busy elsewhere (D4: thousands of extra producer calls during its UART flushes) or kept out of this clean (D9). The machine's audio around t = 75-77 drains the DMA queue (every image: `fill_min` 1,830, `lead_min_us` -1,856, `late=3`), so at field 3,876 the producer inside the clean appends a segment.
- **What makes the cut-on images different at that instant is not found in code.** The candidates are the code and data placement that travels with the cut (Addendum 2 B3, Addendum 3 C3), and the outlined call structure: `publish_closing.constprop.0` with its own frame, against inlined in `ks_field`.
- **I cannot name the access or the reason from the evidence in hand, and I will not guess one** (Manifest 6.4).

### D3. The smallest boot that names it: D10, D2's layout kept

D10 = D2 + D7's recorder and watchdog (as built at `acc0cd23`), plus one-instruction crumbs (the form D7 proved layout-neutral) **inside the hook path**:
- `hal_wait_cb` entry, after the audio half, after `kbd_input_poll`;
- in `dma_produce`: after the `PWM_STA` read;
- in `am_pwm_dma_service`: after the `CS` read, after the `CONBLK_AD` read, after the `TXFR_LEN` read;
- around `append_segment`: before `dma_fill`, after it, after the CB cleans, after the link's `dsb`;
- at `chain_fail`, after `mmio_quiesce`, at `pwm_fifo_restart`;
- at the polled drain's entry and exit;
- in the publication's clean, the line address at each hook call.

Core 3's dump adds:
- `g_chain` (0x1a0 bytes: `state`, `reason`, `reason_word`, `seq[]`, `linked[]`, `seen[]`, `tail`, `next_seq`, the counters);
- the head of `g_audio` (ring `head`/`tail`, `rs_step`, `rs_frac`, the `dma` pointer, `ready`);
- `g_store`'s 17 control blocks;
- `.data` (`g_clean_stride`, `g_fc_virt_req`).

Then come **labelled probes**: core 3 prints a label, then reads `PWM_STA`, `PWM_CTL`, `PWM_DMAC`, the DMA channel's `CS`, `CONBLK_AD`, `TXFR_LEN` and `DEBUG`, and `UART FR`, one at a time. A label with nothing after it names a peripheral whose bus no longer answers.

**One boot of about 80 s. If it stops as D2 does:**
- **the last crumb** names the access (the instruction is then known);
- **`g_chain` and the CBs** show the producer's state at that moment;
- **the probes** tell a dead peripheral bus from a core-local stall.

**If D10 does not stop**, its crumbs inside the producer perturbed it (the D4 effect), and the crumbs are reduced to those around the MMIO reads only. Building it is a diagnostic kernel, as D1-D9 were, so his decision first.

### D4. The fix, under "b"

**Not yet concrete, because the access is not yet named.** What D10's outcomes lead to:

| D10 shows | the defect | the fix (within the ratified ADRs?) |
|---|---|---|
| the last crumb before a DMA or PWM register read, and core 3's probe of that register also hangs | that peripheral stops answering in the producer's state at that instant (for example a register access sequence too close to a `CS.RESET`, or a write to `PWM_DMAC`/`CTL` without the spacing R0438/R0440 used) | correct the access sequence (spacing, or the order of the quiesce and reset), proved by D10 rebuilt with the fix to t = 260. **Implementation within ADR-0056 D7** if the sequence is ADR-0056's own text applied wrongly; an **annotation** if ADR-0056 itself must change |
| the last crumb before a register read, but the probes answer | a core-local stall: the read issued inside the clean's write-back storm | separate the producer from the storm without removing the feed: the publication's clean calls the hook only between whole buffers or every N lines with a `dsb` first (a variant of D9 that keeps "every wait feeds the FIFO" in spirit). That is an **annotation of ADR-0056's rule as R0447/R0453 applied it to `fb_clean_lines`**, his decision |
| the clean's address stops advancing with the hooks continuing | the clean's state corrupted by the hook (not visible in the code today) | a stride and bounds held in locals computed once; the writer found from the crumbs. **Implementation**, within the ADRs |
| the last crumb in the polled drain or `kbd_input_poll` | a loop condition read from hardware that never changes | bound that loop by its FIFO depth. **Implementation**, within ADR-0056 / ADR-0068 |

**The fallback, (a), stays as written:** D9's change made permanent. It needs an annotation of ADR-0056's "every wait feeds the FIFO" as applied to `fb_clean_lines`, and his decision. D9 shows the audio does not starve without it on *State of the Art*.

**Its residual risk, honestly:** the same hook runs inside other long waits in every image. If the root cause is an access that can hang in a producer state reached elsewhere too, (a) removes only the one call site where it has been seen, and a future change of layout or timing could expose another. That is how a latent defect surfaced at R0546 in an image that only added a cut.

### D5. Does it threaten the shipped image (R0543) or the cut-off path?

- **No stop has been observed in either.** R0543's shipped image runs the hook inside its flip clean every field and passed its sittings (tier 1 on the three titles, ADR-0082). M ran to t = 260 and D3 to t = 265, both with the hook inside the same clean.
- **That is evidence, not proof.** Until D10 names the access, the defect is not shown to be confined to the cut-on images' placement. **The honest statement is that R0543 and the cut-off path are exposed to the same unexplained mechanism and have not triggered it in the boots recorded.**
- Should D10 implicate the producer itself, the fix of D4 applies to every image, R0543 included, and its confirmation should include a shipped-configuration boot.

### D6. A host test

**Not before D10.**
- The path's software is bounded on the host as on the board (D2).
- What remains is an access that never completes, which the host cannot model: no PWM, no DMA engine, no VideoCore region.
- Once D10 names the access and the register values around it, the producer's logic can be replayed on the host against a fake port (R0454's host tests already drive `am_pwm_dma_service` through `am_pwm_dma_port_t`) to pin the sequence that leads there, and the fix can be proved against that sequence before the board confirms it.

### D7. State and the next step

The hang is localised to `hal_wait_cb` called from the publication's clean (D7's crumbs plus D9's pass). The instruction is not yet named. **Next: D10, one boot, his decision; then the fix of D4 and a confirmation sitting** (D10 rebuilt with the fix to t = 260 on *State of the Art*, then the restarted sitting (b) on the three titles). Two sittings at least.

---

## Addendum 5 (2026-10-31): the closure path - cause located, level-1 fix applied, the failing access unnamed (the level-2 release's residue)

**Model:** Opus 5.5 (`claude-opus-5-5`), Gate 3 part C, assigned by the orchestrating session under Q10 (Gates 2 and 3 on Opus): no deviation for this step. The board was not touched.

**His decisions, as received (2026-10-31):**
- **"u09 si l'ho interrotta io"** - recorded in `gate4_lottery.md` ("The u09 question, closed"); it changes no outcome.
- **"R0546: correzione D9; poi release per il livello 2"** - put to him as: R0546 adopts **level 1**, D9's change (no wait hook in the publication's clean, `am_fb_rpi4_fc_publish_closing`, only; every other caller keeps the hook); **a separate later release takes level 2** (no audio hook inside any framebuffer clean, in every image including the shipped one, with an audio measurement sitting); the level-1 change needs an annotation of ADR-0056's "every wait feeds the FIFO" rule (D7), which his words approve.

**E1. The cause, located.** Core 0 stops inside the wait hook (`hal_wait_cb`: the audio producer, then the UART receive drain) called from the publication's buffer clean, in the images with the cut at the marker, at field ≈ 3,876 (machine t ≈ 77 s) on *State of the Art*:
- D7's watchdog dump put core 0 inside `am_fb_rpi4_fc_publish_closing`, in the clean or one of its 20 hook calls (Addendum 3 C1-C2);
- D9, the same kernel with no hook in that clean, ran to t = 255 s (Addendum 4 D1);
- the layout lottery (`gate4_lottery.md`) stopped the unfixed kernel at t = 75 s in every placement of its U arm that ran (u00-u10; u09 counted or not, by his word) and never stopped the kernel with D9's change at eight placements (X); Fisher's one-sided probability of that by chance, if the change did nothing, is 1/24,310 (u09 excluded) or 1/43,758 (counted). So the stop is not a code-placement accident: it needs the hook called from that clean.

**E2. The fix, applied (Gate 3 part C, `docs/gate3_part_c.md`).** `src/hal/rpi4/am_fb_rpi4.c`, commit `cccd1de1`: under `AM_CORES_FLIP_CUT` the publication cleans each closing buffer with `fb_clean_lines_nohook` (D9's loop without the hook); every other clean and wait keeps the hook; images without the cut keep their source view, and every flip-off image is byte-identical to the base (the OFF identity, 17 rows). ADR-0056 D7 is annotated where it lives; ADR-0084 carries the note of 2026-10-31 and annotation A-2 (the new firmware's numbers, commit `8ca283b1`). The product image F built with the fix and A-1's numbers is the lottery's X00 kernel byte for byte except its 13-character name (`docs/gate3_part_c.md`): the code that ran clean at eight placements is the code shipped to sitting (b2).

**E3. What remains open, honestly.**
- **The failing access is not named.** No software defect on the hook path was found (Addendum 4 D2): no unbounded loop, no clobbered callee-saved register, no stack overrun, no re-entrancy. What remains is a memory or MMIO access, or a cache operation, that does not complete when the producer runs inside that clean (Addendum 4 D2's list). D10 and D10r, built to name it, ran to the end: their crumbs moved the code (`7cf60a13`).
- **Level 1 removes one call site, not the mechanism.** The same hook runs inside other long waits in every image, the shipped R0543 image's flip clean included; none has stopped in the boots recorded (Addendum 4 D5). If the access can hang in a producer state reached elsewhere, a future change of layout or timing could expose another call site.
- **Both belong to the level-2 release**, which his words name: no audio hook inside any framebuffer clean in every image, with an audio measurement sitting. The kernels that reproduce the stop are kept reproducible: F (`14cceab0`), D1-D7, D9, DA, DR and the lottery's U and X kernels (`2adf46ba` and before), byte for byte as their records list them. From part C on, the same options built from this tree carry the fix (the macro `AM_CORES_FLIP_DIAG_NOHOOK` changes nothing any more); the diagnostic options stay in the tree, OFF and refused by default, until the freeze removes them.

**E4. State.** Finding B1-HANG is **closed for R0546 by the level-1 fix**, pending its confirmation by the repeated sitting (b) (`docs/run_sheet_b2.md`), which is Francesco's alone. A stop of the same kind at sitting (b2) would reopen it (D12.4 row 1: a hang is a STOP with a finding).
