# CUSTOM CHIPSET MILESTONE — Persistent State

> **CLOSED 2026-09-10 by Francesco's instruction ("chiudi custom chipset e
> apri historical boot").** This file is now closed history, kept for
> precedent like the CPU, Machine Timing and Memory System files. **The
> resumption point is `HISTORICAL_BOOT_MILESTONE_STATE.md`.** Every
> register row that was still open on closure is carried into that file's
> register verbatim, with its owner and trigger; the closed rows stay here.
> Closing state: the Roadmap v1.4 component order CIA A → CIA B → Agnus →
> Copper → Paula → Blitter → Denise all SHIPPED and target-validated; the
> Platform Output milestone's items (display R0436/0440/0442, audio
> R0437/0438/0447, input R0419–R0424, real-time governor R0444) SHIPPED
> inside it; RTF-3 CLOSED at R0444 against the 1.15× criterion and read at
> 1.25× (busy+output 125) after R0446; the last releases R0445–R0448 shipped
> and A72-confirmed; Kickstart 1.3 rev 34.5 available locally (L2-d) and
> shown to boot on the host model (`research/Historical_Boot_Readiness/`).


**Read this file first.** It is the resumption point for the active
milestone, the way `CORRECTNESS_CAMPAIGN_STATE.md` was for the
campaign. Non-normative: where this file and the Manifest, the Roadmap
or an ADR disagree, **they win** (§11.1) — fix this file.

**OPENED 2026-08-26 by Francesco's explicit instruction** ("apriamo
la milestone Custom Chipset"), the Roadmap decision that R0397 had
prepared and reserved to him. The milestone reconstructs the complete
OCS chipset; the objective is historical machine behavior rather than
hardware imitation (Roadmap §9).

The standing autonomy grants apply. **The one inviolable exception,
with no exceptions of its own: Bare-Metal Target Validation on
physical Raspberry Pi 4 hardware is performed by Francesco alone.
Never attempt it, never simulate having done it, and stop and hand off
cleanly when a release reaches that step.**

---

## 1. Where the work stands

> **R0439 (Denise out-of-window fast path — ADR-0047 D2, the RTF
> track) — OPEN: Gates 0-1 complete; Gate 2 — three blind Opus attempts, all FAIL on artefact statements (no design fault: the equivalence re-traced and probe-measured each time), all findings applied, the third narrow and closed with the author's recorded source verification — no new ADR (substance = ADR-0047 D2, ratified); **R0439 CLOSED 2026-09-06 — IMPLEMENTED, MEASURED, NOT SHIPPED.** Gates 0-4 on `release/r0439-denise-out-of-window-fast-path` (head 2d3f591, kept); the target figure (`tests/target/01-R0439_branch_PMU.log`) is a REGRESSION: `den:vclosed` −5.0 and `den:border` −6.6 cycles/CCK where the fast path fires, `den:window` **+24.2** where it does not, the whole busy run **~5% slower** (ratio 114 → 109; every engine's run, untouched code included). The pre-declared rule's second case applied. ADR-0042 restored to its ratified text (the amendment = alternative (J); full text in R0439's `docs/adr_history.md`); ADR-0047 D2 annotated NOT ADOPTED; D5's order proceeds to D3 (the display release) with busy at 1.25× — D3 alone projects busy+output AT the line, Francesco's open recorded decision. **R0440 OPENED 2026-09-06 — Platform Output: the framebuffer copy off Core 0 (the DMA line copy; ADR-0047 D3's disposition, C-DN8's remedy).** Gate 0 complete on the platform ground truth (BCM2711 datasheet ch. 4 + §1.2.4, firmware mailbox 0x60001 — fetched, extracted, stored in the release's `docs/sources/`; F-DM1–F-DM14); Gate 1 = **ADR-0048** (PROPOSED): per-line conversion into two cache-resident staging buffers + a BCM2711 full DMA channel (lowest usable from the firmware mask) copying each line into the framebuffer; XRGB8888 and single-buffering unchanged; fallback to the direct draw if no channel; pre-declared reading rule = Francesco's (≥1.25× closes RTF-3; at the line his open decision; <1.24× opens Q-DN-COST with 16 bpp evaluated first). **Gate 2: two blind Opus attempts (FAIL 3B/8C/10m; FAIL 3B/9C/9m — no design fault either time, all findings applied), then the reviewer-prescribed mechanical verification pass; ADR-0048 RATIFIED by Francesco 2026-09-07 (note: the DMA is a peripheral bus master, not a core — no multicore); ADR-0044 D3 annotated in place. **R0440 CLOSED 2026-09-07 — IMPLEMENTED, MEASURED, NOT SHIPPED.** Target boot (tests/target/01-R0440_target.log): bands pixel-identical to R0436, busy display clean, coherency VERIFY PASSED, counters 0 — the DMA path is CORRECT. But the numbers are a REGRESSION: none×3 = 125 (flat, valid), **+fb = 115, +fb+audio = 114** — acceptance (+fb ≥ 118) fails and it is worse than the direct draw's 117/118. Likely cause (analysis): the DRAM-backed staging routes Core 0 through a synchronous per-line dc cvac drain that lazy eviction used to overlap, and the engine re-reads staging from DRAM — total DRAM traffic rises. Per D5's not-shipped branch: not merged (branch kept, head e6d3fec6, as R0439's), direct draw stays on main; the rule is read on the direct-draw numbers (busy+output 1.16× < 1.24×) → **RTF-3 stays open, Q-DN-COST opens — 16-bpp (halve the framebuffer bytes on the DIRECT draw) is its first presentation-side lever.** TWO recovery levers now measured as regressions: R0439 (D2 Denise fast path) and R0440 (D3 DMA copy). RESUME: `releases/R0440_Display_DMA_Line_Copy/`.** **R0441 OPENED 2026-09-07 — LEVER A, the 16-bpp framebuffer (RGB565): Francesco's decision to take the presentation-side lever first (lever_comparison.md; §7.3 fidelity-first, ADR-0047 D5's first-named lever, cheap information). Gate 0 complete, Gate 1 = ADR-0049 (PROPOSED, amends ADR-0044 D4/D5): expand_12_to_rgb565 (4→5/6 bit replication, lossless for OCS 4:4:4), depth-16 mailbox request with the granted depth/pitch(1824)/byte-order re-verified on the board (fallback to 32-bpp if refused), format contract + a host mapping test (boundary and host mock unchanged). Four ratification points carried: (D4) pre-declared acceptance +fb16+audio ≥ 120 (recover ≥ half the 32-bpp fb erosion; <120 → not shipped + reopen the byte-proportionality hypothesis); (D5) final rule reading (1.24-1.25× Francesco's margin decision; ~1.20× opens Q-DN-COST with the representative guest and Lever B's ADR); (D6) Lever B's pre-code prerequisite — a representative busy guest (non-uniform playfield) + golden authored in parallel during A's Gate 3, B closed to code until its number exists; (D7) §4.5.1 fallbacks recorded not opened. **ADR-0049 RATIFIED 2026-09-07; Gates 3-4 COMPLETE on `release/r0441-display-16bpp` (pushed, head 6e78836a): verify 28,685/0 twice; host test 4096/4096 OCS colours distinct (RGB565 lossless); both expansions kept, granted depth read back, boundary/host-mock untouched; shipped image 517,256 bytes sha 651acab0…. D6 representative busy guest AUTHORED (busy_real.c = busy.c + BPL1MOD 0→−40 only; golden 5b1cb0db…; timing-invariant; research/Representative_Busy_Guest/). HANDED OFF: Francesco's one boot with the branch's shipped image — the [R0441] fb: line (expect depth=16 pitch=1824), the eight-band photo (a red band showing blue = set AM_FB_RPI4_RGB565_SWAP), the five-run R-PO block; Gate 5 reads D4's acceptance (+fb16+audio ≥ 120) then D5's RTF-3 rule. **R0441 TARGET DONE 2026-09-08 — MEASURED, NOT SHIPPING; byte-proportionality REFUTED (tests/target/01-R0441_target.log). Board granted 16-bpp cleanly (depth=16 pitch=1824 order=RGB, bands correct, no swap). R-PO cool/flat: none=123, +fbeff=114, +fbeff+audio=113 (1.13×). D4 ship gate (≥120) MISSES by 7 → NOT SHIPPED, shipped sink stays 32-bpp XRGB8888. D4's failure branch and ADR-0049's Future-implications both PRE-DECLARED this: 16-bpp display erosion +7.7% ≥ 32-bpp's +6.8% → halving the bytes did NOT reduce the cost → the cost is PER-PIXEL WORK on Core 0 (~285K conversions+stores/frame), not byte bandwidth. Triangulated across R0439 (regression) + R0440 (regression) + R0441 (no help): the next lever is a 4096-entry COLOUR LUT (one indexed load replacing the ~10-op conversion) and/or dirty-line skipping — findings.md. TWO items are FRANCESCO'S at the formal Gate 5 close (NOT applied unilaterally): (a) the D4 validity floor is technically VOID (none=123 < 124) — but 123 is R0441's own benign code-layout shift (cool, flat, throttled=0, not thermal), so my floor was MIS-ANCHORED to the 32-bpp image's 125 and should have been relative/per-image; my error, surfaced, floor NOT reinterpreted after the fact to escape the void; (b) the D5 rule reads on a void/failed measurement, so it is not applied. Gate 5 formal close + floor-definition fix pending Francesco.** **R0441 CLOSED 2026-09-08 — NOT SHIPPED (Francesco: "non spediamo R0441"). Branch kept, not merged (as R0439/R0440); shipped sink stays 32-bpp XRGB8888. The 7-point ship-gate miss fails at any honest baseline so the void-floor technicality is moot; the floor mis-anchoring is RESOLVED going forward (ADR-0050 D4's relative floor, target-validated). R0441's lasting value: its negative result refuted byte-proportionality and triangulated R0442 (the colour LUT, SHIPPED +1.19×).** RESUME: `releases/R0441_Display_16bpp/`.** **R0442 OPENED + RATIFIED + HANDED OFF 2026-09-08 — the COLOUR LUT, the lever the R0441 finding triangulated (the store side is not the bottleneck; the residual is per-pixel work on Core 0). Replace expand_12_to_xrgb8888's ~10-op inline conversion, per pixel, with ONE L1-cached indexed load into a static 4096-entry table (16 KB BSS, no heap), built once at init from the same mapping function → BYTE-IDENTICAL output, pure performance, zero fidelity exposure. Gate 0 (docs/research_gate0.md): the ~5.8 cyc/pixel budget makes the conversion a PLAUSIBLE-NOT-CERTAIN share, so the LUT benefit is a HYPOTHESIS this release measures (not a projection); a negative result refutes it and opens dirty-line skipping. Gate 1 = ADR-0050 (amends ADR-0044 D5 in MECHANISM only): D1 the table; D2 byte-identical + exhaustive host oracle; D3 ship rule = pure optimisation ships iff coherent AND not a regression (+lut ≥ +fbeff); D4 pre-declared ONE-boot matrix none/+fbeff/+lut/+lut+audio with a RELATIVE validity floor + throttled=0x0 gate (fixing R0441's mis-anchoring WITHOUT dropping the clock gate); D5 the RTF-3 rule on +lut+audio; D6 dirty-line skipping recorded NOT opened; D7 bounds. Gate 2: two blind Opus — attempt 1 FAIL (1 BLOCKING: the host-oracle run mechanism as written could not execute — check_rpi4_driver_syntax.sh is syntax-only; the cited R0440/R0441 host tests were standalone/unwired — 2C/5m), all applied; attempt 2 PASS WITH CONDITIONS (0B; B1 confirmed fixed; C1 throttle gate restored; C2 the bandwidth-vs-per-pixel contradiction in findings.md reconciled with a SUPERSEDED note; M1-M5 resolved; 2C: cite test_rgb565.c as git-history/unmerged, flag the host test as novel to verify so Gate 3 proves the -Werror compile+run), all applied. **ADR-0050 RATIFIED by Francesco 2026-09-08 ("Ratifico"); D4 ship bar = the not-a-regression default (no sharper number set).** Gates 3-4 COMPLETE on `release/r0442-display-colour-lut` (pushed): am_fb_rpi4.c static g_xrgb_lut filled at init, fb_on_line one masked indexed load; host oracle test_colour_lut.c (#include the driver, asserts table==inline over the WHOLE uint16 domain 65536/65536) wired into verify as its own add_executable+add_test, demonstrated clean under -Wall -Wextra -Werror (B1-b discharged: first EXECUTED host test over an src/hal/rpi4 TU); main.c R-PO stage adds lut_on_line (a twin of efficient_on_line, table-lookup vs arithmetic the ONLY difference) and prints +lut/+lut+audio beside +fbeff with D4/D3/D5 rules; the eight bands render through the real shipped sink. verify green (test_colour_lut #108); cross build green; boot-image checks pass; kernel8.img 516,872 bytes sha256 5d355a1d3e085ca68a1bcd6a3a6d33f4f1e2db1153a3de2720c616bdcecb91c7; diff = am_fb_rpi4.c + main.c + CMakeLists.txt + release folder (no src/machine/, no include/aminds/); sizeof(am_machine_t) unchanged (tables are HAL BSS). HANDED OFF: Francesco's one boot with the branch's shipped image — the eight bands must look IDENTICAL to main (coherency check, byte-identical output, NOT a colour re-verify), plus the R-PO block (none/+fbeff/+lut/+lut+audio + temp/throttle). Gate 5 reads D4 validity (relative floor + throttled=0x0), the +lut-vs-+fbeff finding (better → conversion arithmetic WAS the residual; ≈ → refuted, dirty-line skipping opens), D3's ship rule, then D5's RTF-3 rule. Hand-off: releases/R0442_Display_Colour_LUT/docs/gate4_handoff.md. **TARGET SESSION DONE 2026-09-08 (3 boots, throttled=0x0 throughout) — R0442 SHIPPED, R0443 confirmed, RTF-3 still open. Merged to main (merge b9daba75).**
- **Boot 1 (Image A, R0442 R-PO):** validity PASS (none flat 123, throttled=0). `+fbeff`=1.15×, **`+lut`=1.19×**, `+lut+audio`=1.18×, bands coherent → **D3 SHIPS** (the colour LUT recovers ~half the 8-point display erosion — the projection held; confirms R0441's per-pixel-conversion finding). **RTF-3 (D5): 1.18× < 1.25× → RTF-3 STAYS OPEN; below the 1.24× band → dirty-line skipping opens (ADR-0050 D6).** Capture: releases/R0442.../tests/target/01-R0442_target.log.
- **Boot 2+3 (Images B/C, PMU on the shipped LUT image, busy + busy_real):** **R0443 collision LUT CONFIRMED on the A72** — `dncol` raw = exactly the 9-cyc/call instrument floor → net ~0, IDENTICAL on busy and busy_real (collision is now content-independent and free). The **~50% collision figure is DEFINITIVELY REFUTED by the target** (dncol net ~0 yet Denise still ~40%); the real Denise cost is `den:window` ~204 cyc/CCK / ~31% of the run (serialiser+colour+sprite+priority — the core pixel pipeline, NOT collision, and NOT a simple LUT). The ~18% busy_real win's mechanism is confirmed (branchy content-dependent collision → constant load+OR); the direct A72 before/after would need Image E (pre-R0443 busy_real), optional/not built. Captures: releases/R0443.../tests/target/02,03-*.log.
- **RTF-3 status: busy+output ~1.18× (with R0442 shipped), needs ≥1.25×.** Remaining levers: dirty-line skipping (opened, presentation side, next) and den:window's serialiser/colour path (~31%, the model's biggest term, fidelity-critical). E1 idle bound 5.5% (< 7.2% — E1 alone insufficient, as known). **STOPPED here at Francesco's request to verify the state before opening the next lever.** R0441's target was DONE (not shipping).**
**CRITERION CORRECTION 2026-09-08 (Francesco, §4.5.1): the RTF-3 operational criterion is `busy+output >= 1.15x`, NOT 1.25x — the 1.25x in ADR-0047/0049/0050, the RTF-3 rows below and the Platform Output findings is STALE. Every RTF reading from here is against 1.15x. Re-read: busy+output ~1.18x (R0442 shipped) is ABOVE 1.15x → RTF-3 is essentially met on the busy guest; it needs only the pacing release to confirm busy+output+pacing >= 1.15x before it formally CLOSES.**
**R0444 OPENED 2026-09-08 — PACING / the REAL-TIME GOVERNOR (Francesco's mandate). The missing Platform Output component: paces the free-running model (ADR-0044 D3) to real Amiga rate, completes the milestone, closes RTF-3 after measure, enables Historical Boot. Gate 0 COMPLETE (docs/research_gate0.md): the two ADR-0044 D3 deferrals are now decidable on R0436/R0438 bring-up — (F-PG1) physical clock, own-the-scan-out (pace to the R0375 generic timer @54MHz) vs lock-to-display (HDMI vsync) (Exec §4.4); (F-PG2) elastic audio (R0438 bring-up: produced 82422/drained 78328/underruns 0 -> elastic resample to device rate, ANNEX §A.3); (F-PG3) the governor's OWN cost is the risk. **Pre-declared target acceptance (Francesco): busy+output+pacing >= 1.15x; governor cost mandate <= 0.03x (optimized: double buffering + efficient present, efficient copies, low-cost elastic resampling). Failure branch: NOT shipped, precedent measured, governor optimization before any other lever.** Gate 1 = ADR-0052 (Real-Time Governor) deciding F-PG1/F-PG2 + the buffer/present policy under the cost mandate. **ADR-0052 DRAFTED + Gate 2 COMPLETE, AWAITING FRANCESCO'S RATIFICATION.** Decisions: D1 own-the-scan-out (pace the model to the R0375 generic timer @54MHz at the PAL colour-clock rate; lock-to-display rejected — it would distort real time); D2 double-buffer + ZERO-COPY page flip via the "set virtual offset" mailbox tag 0x00048009 (no CPU copy → meets the ≤0.03x mandate; a whole-frame copy would be ~57MB/s, and R0440's DMA-stage was a net loss); D3 elastic audio controller on ADR-0046's ring (slow tracking, not a per-sample resample); D5 the acceptance METRIC (see the correction below). Two blind Opus reviews: attempt 1 FAIL — **1 BLOCKING: my acceptance metric was INCOHERENT** (a governor that correctly throttles to real time reads 1.0×, which is < 1.15× → a perfect governor failed both criteria; the cost metric charged it 0.18× for the intentional slowdown). FIXED: the metric measures the governor's OVERHEAD with EVERY real-time-sync idle-wait EXCLUDED (throttle + vblank-align + ring backpressure), reading residual CAPACITY, so "capacity ≥ 1.15×" ⇔ "overhead ≤ 0.03×" (the machine holds real time with ≥15% margin; a running paced machine reads ~1.0× by design = success). attempt 2 PASS WITH CONDITIONS (B1 resolved, C1-C5/M1 resolved, N1/N2 + N3/N4 applied; architecture sound, citations clean). Baseline pinned busy+output=1.18× (R0442 Boot 1); slack effectively zero. On success (capacity ≥1.15×): RTF-3 CLOSES, Historical Boot opens. **ADR-0052 RATIFIED 2026-09-08 ("ratifico"). Gates 3-4 COMPLETE on `release/r0444-pacing-governor` (pushed) — implemented via the gate-new-mechanism-implementation subagent (Opus), orchestrator-verified: am_fb_rpi4 2x-virtual-height double buffer + am_fb_rpi4_flip (TAG_SET_VIRT_OFFSET 0x48009, zero-copy) + single-buffer fallback; am_audio_rpi4 elastic controller (slow per-field fill tracking, not a per-sample resample) + measurement-mode drop-on-overrun; guest_measure_pacing (on_field callback); main.c governor (gov_deadline = t0+(cck-cck0)*CNTFRQ_EL0/AM_TIMING_CCK_HZ_PAL, CNTFRQ read at runtime; gov_field_measure throttle-OFF=capacity, gov_field_paced throttle-ON=D4c) + the R-PO +pacing capacity/overhead stage. Cross builds both configs green (no new warnings), host verify green (129 suites, sizeof(am_machine_t)=1319336 held → model untouched), diff only src/hal/rpi4/, no heap. kernel8.img 521,320 bytes sha 8a8b4c2c; staged ~/aminds-target-images/kernel8-pacing.img. HANDED OFF: Francesco's one boot — the bands (now double-buffered, expect tear-free) + the [R-PO] +pacing block (capacity, overhead, paced~1.0x, elastic/flip diagnostics). Gate 5 D5 go/no-go: capacity ≥ 1.15x (⇔ overhead ≤ 0.03x) + paced ~1.0x → RTF-3 CLOSES + Historical Boot opens; else not shipped + optimize governor first. docs/gate4_handoff.md. **TARGET SESSION DEFERRED to this evening (Francesco 2026-09-09, ~10h out); the branch is pushed and the image staged, nothing expires.** RESUME ON THE BRANCH.** **TARGET BOOT DONE 2026-09-09 — R0444 SHIPPED, RTF-3 CLOSED (docs/gate5_reading.md; tests/target/01-R0444_target.log).** Valid (none 123×4 flat, throttled 0x0, 34→41 °C). **busy+output 118, capacity 117 (≥ 115 ✓), overhead 0.01× (≤ 0.03× ✓), paced 1.00× (37,996 ms / 38,000 ms of Amiga time — real time held to 4 ms), underruns 0, flip accepted (virt_h 626, double-buffered), bands clean.** D5's pre-declared consequence applied: merged to main `--no-ff`; **RTF-3 IS CLOSED against the 1.15× criterion; the Historical Boot milestone OPENS.** NOT discharged: D4(d)'s elastic GAIN — the controller corrects one sample per field, the R0438 stage in the same boot measures the rate mismatch at ~5.2 % (82,397 produced vs 78,303 drained in ~3 s ≈ 27 samples/field), so the ring saturates (final_fill=4095; drops=3806 accumulated over all three runs, counters reset only at init) and the ring's drop-on-overrun discards the excess in paced mode — pacing works, the audio rate matching does not yet: **R0447** (register row). **R0447 OPENED 2026-09-09 — AUDIO RATE MATCH (HAL only, no ADR: completes ADR-0046 D5's range/divisor VERIFY with the measured target; ADR-0052 D3's '~5 %' corrected by erratum annotation — the real mismatch is 2.10×: tap 55,420 pairs/s vs PWM 54 MHz/2/1024 = 26,367; R0438's produced−drained = 4,094 was the RING SIZE). Branch `release/r0447-audio-rate-match`: DIVI 1 / range 974 → 55,441 pairs/s (+0.038 %, ≈ 21 dups/s — inside D3's one-per-field reach), sample scaling to the range, per-run counter reset + the paced run's own drops/dups/ring_dropped/final_fill printed, the R0438 stage prints the measured drain rate; host verify 130 suites green. **Platform Output convention C-AO-R1 (9.93-bit samples at 55,441 Hz; fallback DIVI 2/487 at 8.93 bits if the board refuses DIVI 1) — Francesco's to ratify with the release.** Image `kernel8-r0447-audio.img` 523,008 b sha 0a65dc1e staged; target acceptance pre-declared in the release doc (drain rate 55,441 ± 1 %; paced run ring_dropped 0, final_fill 2048 ± 256, underruns 0; audibly clean; R0444's figures unchanged ±1). **BOOT 1 DONE 2026-09-09 — criterion 1 FAILED: drain rate 38 pairs/s (the 54 MHz undivided PWM clock does not run on this board; ring_dropped 2.1 M, drained 523 in the paced run). Pre-declared fallback in force: DIVI 2 / range 487 = 27 MHz, 55,441 pairs/s, 8.93 bits — C-AO-R1 restated on those terms; image `kernel8-r0447b-audio.img` 523,032 b sha 55526e7c HANDED OFF as boot 2 (read the drain rate ≈ 55,441, the paced run's ring_dropped ≈ 0 / final_fill ≈ 2048, and listen). Side reading from boot 1: busy+output 124 on the busy guest with R0445 (was 118), capacity 123, paced 1.00×.** **BOOT 2 DONE — the clock runs (54,871 pairs/s = nominal × 0.990, the same −1.0 % R0438 showed at DIVI 2/1024) but criterion 2 FAILED for a cause outside the driver: delivery — `DRAIN_EVERY 4096` steps (~5.8 ms) against a 16-word PWM FIFO that empties in 144 µs, and the governor's throttle busy-wait draining nothing (drained 223,142 of 2.1 M in the paced run, GAPO set). Scope extended to the same defect family (argued in the release doc): DRAIN_EVERY → 32 (derived), the busy-wait drains, the elastic correction proportional clamped 16/field (covers ±1.4 %). R-PO's audio column now carries the real delivery cost (stated; later readings not comparable on that column). Image `kernel8-r0447c-audio.img` 526,008 b sha 85b27f22 HANDED OFF as boot 3: expect drained ≈ produced ≈ 2.1 M, ring_dropped 0, final_fill 2048 ± 512; drops ≈ 21 k if the −1 % is real, else dups ≈ 800 — either passes; and the listening.** **BOOTS 3–9 DONE 2026-09-09 (captures 03–06):** boot 3 the ring clean (drained 2,105,122 of 2,105,650, ring_dropped 352 in the first field, final_fill 2,125) but drop/dup clicks (884 in 10 s) → boot 4–6 the elastic controller becomes a SLOWLY-VARYING RESAMPLE RATIO (16.16 `rs_step` ± 2 %, linear interpolation; rs_step reads 65,508–65,562 ≈ ±0.08 %) and the UART progress lines are removed from the paced run (each was a crackle — polled UART blocks ~3 ms; rule recorded: no UART while audio is live, or delivery must be interrupt/DMA-driven); the very-first-stage LISTEN hung once (boot 5, cause not located) → LISTEN after bring-up; a C-major-scale guest (`tests/execution/scale.c`, AUD0, 16-sample sine) is the listening instrument by Francesco's instruction ("almeno una scala diatonica"; the scale is the first test of every image). Boot 8: A (no flip) = B (flip) on every counter, half_pairs 0. **Boot 9 (`kernel8-r0447i-audio.img`): C (the scale synthesised by the HAL, no model) CLEAN, A (model, no flip) CLEAN, B (model, with the flip) CRACKLES in the first notes of each scale** — the model's stream verified exact on the host (221,680 taps, every value a sine value × 64, no skip, right channel 0): the crackle is the core spinning in the flip's mailbox round-trip longer than the 8-pair FIFO's 144 µs. **Boot 10 HANDED OFF: `kernel8-r0447k-audio.img` 526,720 b sha 6b941810** — F = the flip with the audio drain as the framebuffer driver's mailbox WAIT HOOK (`am_fb_rpi4_set_wait_hook`; the driver knows nothing of audio), then B = boot 9's flip as control; both print `fifo_empty_drains` (drains that found the FIFO already empty) and `max_drain_gap_us`, GAPO cleared after a 1 s warm-up. Expected: F clean with 0, B > 0. The durable architecture — DMA (DREQ-paced) delivery from the ring to the PWM FIFO — is recorded in the release doc for its own ADR, not opened. **HISTORICAL BOOT READINESS — exploratory Research 2026-09-10 (`research/Historical_Boot_Readiness/findings.md`, Roadmap §6, no gates): model-side inventory A1–A24, source-side B1–B3 (ROM header/strings read in place, AHRM nodes; RKRM absent locally), gap list G1–G13, candidate first release. HOST DRY RUN OF THE REAL IMAGE (Part D): Kickstart 1.3 rev 34.5 boots on the model — overlay released, grey→grey→white, DMA/interrupts on, copper display, exec running — in < 3 s of Amiga time with no step failure; with the idle DSKCHANGE* = 1 the trackdisk arms a track read the model can never complete and the system parks in exec's idle STOP (G2 confirmed as THE blocker); with DSKCHANGE* low the probe passes into strap's polling loop but no hand is drawn within 10 s (a bitmap allocated, no bitplane enabled, COP1LC unchanged) — the first Gate 0 question of the next milestone. Custom Chipset's component order and the Platform Output items are all SHIPPED and A72-confirmed; RTF-3 closed; L2-d resolved. **Closing this milestone and opening Historical Boot is Francesco's decision.** **R0448 (build hygiene) OPENED+SHIPPED 2026-09-10 (housekeeping, no ADR; register rows below): `verify` in Release, `link.ld` PHDRS, and the R0447 post-ship erratum — the engine-profile cross build of main had not compiled since R0447's merge (row below).** **BOOT 10 DONE 2026-09-09 — R0447 SHIPPED (merged to main `--no-ff` = `5cfe4763`; capture `07-R0447_target.log`): F (flip with the audio drain in the mailbox wait) CLEAN by ear, `fifo_empty_drains` 0, worst inter-drain gap 29 µs; the control B (boot 9's flip) crackles, `fifo_empty_drains` 7, worst gap 1,846 µs — the cause measured, not inferred. All four pre-declared criteria pass (criterion 1 by the resampler's steady-state step 0.9996–1.0001, i.e. the PWM consumes within ±0.05 % of the tap; the 3 s-window print is biased low by the ring's pre-fill). Shipped form: the hook installed once after the audio init so every mailbox wait in every stage feeds the FIFO; LISTEN = one paced scale with the counters, the standing audio VERIFY of every image (Francesco: the scale is the first test). Image `kernel8-r0447-shipped.img` 526,296 b sha 659d3471. Host `verify` green on merged main (usual configuration, 2026-09-09). ADR-0046 D5 and ADR-0052 D3 annotated with the shipped numbers. **C-AO-R1 (487 PWM levels at 55,441 Hz, PWM clock 27 MHz) RATIFIED by Francesco 2026-09-10 (register row).** Recorded for a follow-up, not opened: DMA delivery (register row).** RESUME: `releases/R0447_Audio_Rate_Match/`.** RESUME: `releases/R0444_Pacing_Governor/`.** **R0445 OPENED 2026-09-09 — DENISE PIPELINE HOISTS (housekeeping; Francesco: "ok procediamo con S1+S1b"): the two EXACT micro-restructurings of the Denise-cost research's cycle 1 consolidated on `release/r0445-denise-pipeline-hoists` (rebased on main 1826cc62). S1 = ADR-0037 D3's steps 1-3 (six-plane serialiser + history shift registers) computed once per colour clock for its four periods (k = min(nshift, den_sr_left) reproduces the run-dry-mid-clock case; one 4-bit history push; tap = bit (3-q) of the 4-bit field); S1b = den_colour's colour-path decode (cpath ORD/DBLPF/HAM/EHB in D4's precedence, PF2PRI) hoisted once per clock into den_tick. The per-period TAIL (window/colour/sprites/collide/emit/hold) stays per period — NOT ADR-0042's rejected (G); all 15 structural checks unchanged. Gate 1 = **ADR-0053 (PROPOSED)** — implementation-only amendment of ADR-0037 D3/D4 + ADR-0042 D3's placement sentence; D3 proof = every existing oracle bit-identical (verify 129 suites incl. denise_state_* per-clock goldens; busy/busy_real 134,784,170 CCK, rulez 134,782,603) PLUS a preserved-reference host test `test_denise_hoists` (pre-change steps 1-3 + pre-change den_colour retained under AM_DENISE_HOISTS_SELFTEST, ADR-0051's C-M2 rule) over the whole state domain; D4 ship rule = bit-identical + equivalence PASS + host not-a-regression, with the A72 disposition FRANCESCO'S at ratification (recommended: ship on host evidence as R0443, A72 confirmation batched on a PMU image of main with a pre-declared revert rule on den:window vs Boot 3's 204.3 cyc/CCK; alternative: hold the merge until the A72). **Combined measurement (MEASURED ON QEMU/M1, -O3 -flto, interleaved x4 vs fresh main, every R0445 run under every main run): busy_real 5.118→4.892 s (−4.4%), busy 5.073→4.858 s (−4.2%)** — more than the parts (1.7% + 1.3%). No header, sizeof(am_machine_t) 1,319,336 held, no heap, no golden regenerated, no new PMU slot. The prototype's dropped ADR-0037 in-code explanations (the 6, the 2·d, C-DN5, the BPU mask) RESTORED at the batched steps (§7.2). **Gate 2 COMPLETE (two blind Opus): attempt 1 FAIL — B1 the 1.15× criterion misattributed to Manifest text (it is Francesco's §4.5.1 decision; Manifest §4.5.1 carries no number) + C1–C10 + M1–M5; attempt 2 PASS WITH CONDITIONS — C11–C17 (extraction range 7627–7760 with three named edits; profile flag is `-DAMINDS_ENGINE_PROFILE=ON` not the nonexistent AM_RESEARCH_PMU; the A72 threshold restated in den:window terms = ≥7% of the slot ≈ 2% of the run; the revert branch pre-declared; a SIXTEENTH structural check on the four shift-register fields' writers; ADR-0047:240-243 added to the enumeration and annotated; Gate 4 must re-measure the shipped helper-split form) + M-N1–N6; all applied. Both reviewers re-derived D1/D2 independently (0 differences) and reproduced the goldens. **ADR-0053 RATIFIED 2026-09-09 ("Ratifico" — ship on host evidence + the 7% threshold confirmed as proposed). Gates 3-5 COMPLETE, SHIPPED: merged to main `--no-ff` = `eb883876` (first parent 1826cc62).** Gate 3: `den_shift_cck` + `den_cpath` helpers; `den_shift_reference` (main 1826cc62:7627-7760, three permitted edits, diff recorded) + `den_colour_reference` under AM_DENISE_HOISTS_SELFTEST; `test_denise_hoists` in verify (D1 2,506,752 clocks ×3 consecutive with full state; D2 all 65,536 bplcon0 + 50,331,648 end-to-end cases, pinned domain); SIXTEENTH structural check (den_sr/den_sr_left writers = den_load + den_shift_cck; den_out/den_hist = den_shift_cck alone; mutation-verified); five annotations in place (ADR-0037 D3, R-4, R0433 annotation; ADR-0042 D3 + sketch; ADR-0047 lineage). Gate 4 (docs/gate4_result.md): verify 130 suites, goldens bit-identical, no heap, sizeof held; **shipped form busy_real −4.3% (7.43×→7.76×, all runs below baseline), busy −2.7% (7.56×→7.77×, one outlier)** — MEASURED ON QEMU/M1. Gate 5: docs/adr_history.md; images staged in ~/aminds-target-images/: shipped `kernel8-r0445-shipped.img` 518,472 b sha e84c0c4f; **A72 arms for D4's reading: `kernel8-E-r0445-arm.img` (eb883876, ENGINE_PROFILE, busy_real) 527,340 b sha 26f6f75d and `kernel8-E-base-arm.img` (1826cc62, same) 526,444 b sha c0f6d987 — they differ by R0445 alone.** **A72 READ 2026-09-09 — KEPT: `den:window` 204.209 → 182.177 (−10.8 % vs the ≤ −7 % bar), `chip:all` −4.7 %, whole machine +2.7 %; captures tests/target/04-, 05-.** Tonight's pacing image (R0444 branch) is unaffected. RESUME: `releases/R0445_Denise_Pipeline_Hoists/`.** **R0446 OPENED 2026-09-09 — DENISE DEFERRED + QUIET RUN (the Denise-cost research's S2′ candidate; opened autonomously after R0445's ratification). Branch `release/r0446-denise-deferred-quiet-run` (docs only so far; the measured prototype is on `research/denise-s2-defer`). Gate 0 (docs/research_gate0.md, F-DD1..F-DD8): a program observes Denise's pipeline only through CLXDAT (read-and-clear; C-CX3 already quantises it to the end of the last completed clock) and the published line (bus hook at hpos 0 after the tick); every Denise input is written through custom_write or the plane-1 landing; deferral is therefore exact by construction (trace oracle identical on 3 guests). Gate 1 = **ADR-0054 (PROPOSED)**: D1 the pending run flushed at input writes / CLXDAT read / line boundary / sync, landings LOGGED per line (64); D2 the quiet run (both quiescence flags, no landing inside → one loop per run; R0439's idle path per RUN, no per-period predicate); D3 `den_window` + `den_emit` helpers keep checks 6/8/11 single-sited, check 12 re-decided to two named sites, new check 17 (flush sites); D4 `am_chipset_denise_sync` for observers (tests, profiler) — the per-clock goldens NOT regenerated, reproduced with sync-before-record; D5 trace goldens from main-before-change + host ≥ +5 % busy_real with the helpers + TWO pre-declared A72 readings on NON-profile arms (`kernel8-S2-base.img` vs `kernel8-S2-spike.img`; the median `wall_ms` of each boot's six `none` runs, spike ≤ 96.5 % of base = ≥ 3.5 % faster, `none` flat ±1, throttled 0x0, identical steps/cck) — the first GATES GATE 3 (below → withdrawn like R0439), the second (merge commit vs first parent) gates the ship — this ADR does NOT ship on host evidence; D6 bounds (+840 B am_chipset_t = 1,320,176; no HAL, no heap). Host prototype: busy_real +7.0 %, busy +8.1 %, rulez +43 %; projected busy+output 1.18× → ~1.26× (ESTIMATED, A72 TO VERIFY). **Gate 2 attempt 1 (blind Opus) FAIL — B1 the contract's precondition violated once in the tree (test_interlace_timing.c writes den_color[1] directly), B2 the sync sweep undercounted (collisions 35 not 6; two special sites), B3 the A72 metric unnamed/mis-derived/asymmetric — none a design fault (exactness re-derived sound); + C1–C13 + M1–M7; ALL APPLIED: contract scoped + check 18, sweep with criterion, A72 metric = the cal run's ratio ≥ +3.5 % (Francesco's number), checks 3/15/16 over den_load_words, the profiling instrument PRESERVED under deferral (research 22d31e9c; spike arm rebuilt 529,900 b sha 0071b5a3), 49 landings, ADR-0038 D6 licensed, (G)'s objections one by one, check 17 pins guard + append, labels, trace-golden coverage pre-declared, 24 goldens, reset equivalence, couplings; M7 = CLAUDE.md's stale effortLevel sentence corrected. **Attempt 2 FAIL** (three second-order recurrences: the writer sweep had skipped releases/, the observer criterion missed alias reads — all 24 goldens need the sync — the A72 bias/resolution wrong → the A72 instrument changed to NON-profile arms); **attempt 3 FAIL on one paragraph** (D5's statistic: a median of six undefined, '≈ 4 units' contradicting 3.5 % → the wall_ms statistic, validity + identical-workload checks); **attempt 4 (closure-scoped) PASS WITH CONDITIONS** (N1–N3 pre-boot: raw capture as evidence, the six runs' positions, the research pointer; N4–N9) — all applied. The design was independently re-derived exact FOUR times; every FAIL was artefact accounting. **ADR-0054 RATIFIED 2026-09-09 ("Ok ratifico": the 3.5 % / ≤ 96.5 % threshold confirmed and unmovable; check 18's two argued exclusions and the log arrays' loop reset ratified as §6.3 decisions). Clean text in docs/adr/0054; history in docs/adr_history.md. WAITING FOR THE TARGET — Gate 3 (Opus, brief ready in docs/gate3_brief.md) opens iff the first A72 reading meets D5; below → withdrawn like R0439. **FIRST A72 READING DONE 2026-09-09 — PASSED: spike median wall_ms 28,023.5 vs base 30,071.0 = 6.81 % faster (bar ≥ 3.5 %); busy+output 119 → 128 on busy_real. GATE 3 OPEN on `release/r0446-denise-deferred-quiet-run` (gate-new-mechanism-implementation, Opus, `docs/gate3_brief.md`).** **GATES 3–4 DONE 2026-09-09 (Opus subagent, 7 commits on the branch, pushed, NOT merged): EXACTNESS PASSES — the 24 denise_state goldens reproduce byte for byte with the harness syncing (never regenerated), the three trace goldens (46,176/46,176/46,126 records) reproduce, frozen guests bit-identical, 18/18 structural checks (every amendment mutation-verified; check 17 gained `den_defer_hpos0` in its token sequence, rendering R-3), no heap, `sizeof` 1,320,176 at all three sites, cross builds clean. **D5's HOST FLOOR MISSED: busy_real +1.05 % (floor +5 %), busy +2.19 %, rulez +23.3 % — the prototype on the same host +4.98 % / +6.41 % / +41.3 %; an attribution arm (shipped tree with the prototype's own loop in place of `den_emit`, nothing else) recovers the whole gap: the shortfall is `den_emit` alone** (per-period bound test + stores through `chipset` inside the loop the quiet run exists to collapse). Two caveats recorded: this host does not reproduce the research host's +7.0 % for the prototype either (+4.3…+5.4 %), and the A72's +6.81 % was read on the PROTOTYPE image (the A72 has never run `den_emit`). Three test-authoring bugs found and fixed in passing (a verify echo apostrophe, a silent golden-generator error path, three sync insertions inside multi-line expressions). **D5's failure branch → FRANCESCO'S DECISION: (a) ship the +1 % form and let the second A72 reading decide (bar ≥ 3.5 % — unlikely on busy), (b) amend ADR-0054 D3 to adopt a second, named RUN-emit site (check 11 → two sites both `= rgb`; check 8 re-written to name both sites) — a ratification, ~1 session, expected to recover the prototype's gain, (c) not shipped. Recommendation: (b).** `docs/gate4_result.md`, `docs/gate3_implementation_notes.md`, `tests/host/gate4_timing_raw.txt`. The whole next session's scaletta (R0444 pacing → R0445's two profile arms → R0446's two ordinary arms, what to capture, how each is read) is in `releases/R0446_Denise_Deferred_Quiet_Run/docs/target_session_handoff.md`.** **FRANCESCO CHOSE (b) 2026-09-09.** Before amending, the main session re-checked the Gate 4 attribution on the host (busy_real, interleaved, `-O3 -flto`, MEASURED ON QEMU/M1) and first recorded — wrongly — that it did not reproduce: the session's own "attribution variants" turned out never to have changed the quiet-run loop (their edit scripts had not applied; verified after the fact), so they measured the shipped form four times over. **CORRECTED the same evening: the attribution STANDS on the evidence that does exist** — the prototype's whole `am_chipset.c` in the branch tree reads +4.7 % (V5), the prototype's file with the branch's den region swapped in reads +0.2 % (V6), the sync hook and the reset loops are excluded (+0.85 / +0.61 %), and the binaries differ visibly: `den_flush` is 1,840 bytes in every fast build and 708 in every slow one (the per-period `den_emit` call inside the quiet run changes what the compiler does with the flush). The decisive builds are running: V10 = the branch with the prototype's `den_quiet_run` verbatim; V12 = the branch with Amendment A1's `den_emit_run` (one bounded loop through line/code/spr pointers, called once per run). ADR-0054 Amendment A1 (D3: `den_emit_run` as the second named emit site; checks 8/11 re-decided) is DRAFTED on the branch's working tree with the number pending V12, and goes to a short blind Gate 2 and Francesco's ratification once V12 is a fact. `docs/adr/0054` clean text unchanged until then. **AMENDMENT A1 MEASURED + REVIEWED 2026-09-10 — RATIFIED by Francesco 2026-09-10 ("Ratifico", including the D5 floor disposition as proposed); Gate 3 addendum + Gate 4 re-run DONE 2026-09-10 (Opus): bodies byte-identical to the measured candidate, checks 8/11/17 re-written, 9/9 mutations caught, EVERY ORACLE EXACT (24 goldens with sync, three trace goldens, CCK identities, 18/18, no heap, `sizeof` 1,320,176, Release `-Werror` clean), timing a1 +4.63 % vs prototype +4.60 % in one run — PASS under the ratified criterion. **GATE 5 DONE 2026-09-10: merged to main `--no-ff` = `5f059e84` (first parent `d5e28095`). THE SECOND A72 READING IS THE SHIP GATE (D5): `kernel8-R0446-base.img` (526,296 b, sha 0a7d9186) then `kernel8-R0446-spike.img` (528,152 b, sha 10cd40d6), busy_real swapped, default configuration; KEPT iff spike median `wall_ms` ≤ 96.5 % of base, else one revert of `5f059e84`. Scaletta: `docs/target_session_handoff.md` §4. Host `verify` GREEN on the merged main 2026-09-10 (R0446 + R0447 together).** **SECOND A72 READING DONE 2026-09-10 — R0446 SHIPPED, A72-CONFIRMED (`docs/gate5_reading.md`; captures `tests/target/03-`, `04-`): spike median `wall_ms` 28,141.0 vs base 29,681.5 = 94.81 % → 5.19 % faster against the ≤ 96.5 % bar; valid (none 128 ×4 / 135 ×4 flat, throttled 0x0, identical steps/cck). Whole machine: busy+output 119 → **125** (1.25× with every sink attached, vs RTF-3's 1.15×), capacity 117 → 125, overhead 0.02×, paced 1.00×, timed guest 2.05× → 3.39×; the scale clean on both arms (fifo_empty_drains 0). ADR-0054 status SHIPPED/A72 CONFIRMED. RELEASE CLOSED.** Decisive builds: the release tree with the prototype's `den_quiet_run` verbatim +4.4 %; with A1's `den_emit_run` (indexed stores) **+4.77 %** against the shipped form's +1.20 % and the prototype's +4.49 % in the same interleaved ×9 run (pointer stores +4.85 %, rejected on principle: invisible to check 8). Disassembly, not sizes: the shipped `den_flush` has NO SIMD store (scalar unrolled per-period loop); A1's fill is two 128-bit stores + four `memset`; the prototype's eight 128-bit stores. Blind Gate 2 of the amendment (Opus): PASS WITH CONDITIONS, 0 blocking, C1–C9 + M1–M6 all applied in the text (`docs/gate2_amendment_a1_review.md`): equivalence = n calls of `den_emit` (n ≥ 1; n = 0 unreachable; the 912 bound unreachable at 908); checks 8/11 specified to the letter (site lists + the run's bound pinned by normative spellings; 11 gains the site list it never had), check 17 gains the call-site clause, mutation set named; alternative (D) adopted for emit/hold in the disciplined manner, rejected for the window; §7.3 and the maintainability price stated; the A72 instrument-chain argument (the first reading was taken on a run-fill form — A1 puts the shipping code back in that population); six ratified passages annotated in place. **THE ONE ITEM IN HIS HAND (C5): D5's +5 % host floor is NOT met (+4.77 %); proposed one-time recorded exception — re-base to the floor's structural intent, "within noise of the prototype's own same-run reading" (+4.77 vs +4.49); refusing it = option (c).** After ratification: Gate 3 addendum (Opus, narrow brief), Gate 4 re-run in full, Gate 5 with the second A72 reading (unchanged instrument). RESUME: `releases/R0446_Denise_Deferred_Quiet_Run/`.** RESUME ON THE BRANCH.** RESUME: `releases/R0442_Display_Colour_LUT/`.** **R0443 OPENED+RATIFIED+MEASURED 2026-09-08 — Q-DN-COST / Lever B, the DENISE COLLISION LUT (ADR-0051, amends ADR-0039 implementation only; RATIFIED by Francesco incl. a one-time recorded exception to ADR-0049 D6 = proceed on the host measurement, target confirms A72 magnitude). den_collide becomes table-driven: hits = g_clx_hits_lut[(clx_cpf_lut[code]<<4)|clx_sp_lut[present]], the two per-machine tables rebuilt eagerly on every clxcon change (register write + reset + INIT — the C1 trap the blind Gate 2 caught: init's memset left tables inconsistent with clxcon=0, which must give CLXDAT $0001; the denise-quiescence golden caught it). Gate 2 blind Opus PASS WITH CONDITIONS (0B/4C/4m all applied). Gates 3-4 COMPLETE on `release/r0443-denise-collision-lut` (pushed): FIDELITY bit-identical — test_collision_lut (in verify) LUT==preserved-oracle over a broad clxcon sample; --full = all 2^16 clxcon x64x256 = 1.07B cases; reset->$0001 + write-then-use state machine; frozen goldens bit-identical (rulez 134,782,603 CCK, busy 134,784,170); sizeof(am_machine_t) 1,319,336 at all 3 sites; no heap. **PERFORMANCE (MEASURED ON QEMU/M1, -O3 -flto): busy_real 6.12x->7.45x (~+18%, 1.22x model); uniform busy 7.66x->7.58x (~1% SLOWER).** THE ~50% den_collide FIGURE WAS A PROFILING ARTIFACT (the -pg/-fno-inline builds' call+mcount overhead of 135M+ calls); in the shipped -O3 -flto build the compiler already optimizes the inlined branchy loop, so the LUT only wins where REAL bitmap content exercises it (busy_real), not on the degenerate uniform busy guest whose code=0 closed form is already cheap. **The earlier ~2x projection is RETRACTED.** DISPOSITION IS FRANCESCO'S: the pre-declared D3/D4 gate centred the BUSY guest (not-a-regression), where this is a ~1% regression -> by the pre-declared gate it does NOT pass; the representative guest wins ~18% at zero fidelity cost. Ship-for-real-content vs hold-to-the-busy-gate touches the pre-declared criterion -> his call (condition-trigger-discipline). docs/gate4_result.md. **SHIPPED 2026-09-08 — Francesco chose to SHIP ("spedisci, facciamo i test sul Target RPi4"): merged to main (merge 62b80d19), accepting the ~1% uniform-busy micro-regression for the ~18% representative-content win at zero fidelity cost. R0443 is the FIRST of the display/model performance levers to actually ship (R0439/0440/0441 were not-shipped regressions; R0442 handed off). A72 magnitude confirmation is batched into the single-session target plan (a new Image D: PMU den/dncol on the SHIPPED image, busy + busy_real). verify green on merged main.** RESUME: `releases/R0443_Denise_Collision_LUT/`.** Resume: `releases/R0440_Display_DMA_Line_Copy/`.; opened 2026-09-06** by ADR-0047's
> ratification. **How we got here, in one paragraph:** RTF-3's closure
> condition was measured with Platform Output on the board (research/
> Platform_Output_Cost): busy+output 1.16× < 1.25× with the shippable
> fill (reproduced on two boots; the ~6% output cost is memory-bandwidth-
> bound, not an artefact), so the pre-declared rule opened E1's
> evaluation; two per-engine PMU sessions (pmu_profile.md) showed Denise
> at 42.7% of the busy run (194 cyc/CCK in window, 70 with nothing to do)
> and the strictly-idle budget at 6.01% = 1.82 s against 2.36 s needed —
> E1 as a scheduler cannot close the gap. **ADR-0047 (ratified
> 2026-09-06, two blind Opus reviews):** D1 E1 evaluated and NOT adopted;
> D2 this release; D3 the output copy off Core 0 (the display release;
> C-DN8 fired, trigger amended in place); D4 Q-DN-COST only if needed;
> D5 the rule and order unchanged: **R0439 → busy re-measure → display
> release → busy+output re-measure → the rule.** R0439's own scope, Gate
> plan and model policy (Opus for Gates 2 and 3, as R0433): its release
> document. Resume at the Gate 2 reviews:
> `releases/R0439_Denise_Out_Of_Window_Fast_Path/docs/gate2_review_attempt{1,2}.md`
> (both FAIL on artefact statements, no design fault, all applied; attempt 3 narrow).

> **R0438 (the HAL audio sink + Pi 4 audio) — FROZEN (Gate 5)
> 2026-09-05.** The "heard" half's physical output: gives R0437's
> `am_chipset_audio_output` its first consumer — a HAL `am_audio_sink`
> (`on_sample(ctx, left, right)`, one mixed stereo int16) invoked by a
> NULL-guarded STATELESS `timing->cck % 64` tap on the bus (~55.4 kHz;
> 64 CCK < the ~124-CCK min output period so no sample is skipped), mixing
> by the representation's published side map (0,3=L; 1,2=R), plus a Pi 4
> SPSC-ring PWM audio device (built, NOT hardware-validated). **Fully
> discharges ADR-0008's deferred HAL interface** (video at R0436, audio
> here). ADR-0046 ratified post-Gate-2 (blind Opus PASS WITH CONDITIONS,
> C1–C7 applied) with three conditions: R1 the underrun-hold is a Platform
> Output behaviour not the machine's; R2 SPSC/by-value → multicore needs a
> lock-free queue but no interface change; R3 the audio-path cost is
> recorded with the owed R0436 framebuffer cost for RTF-3 closure. Elastic
> audio (§A.3) and the DAC-clock governor (Exec §4.4) DEFERRED to the
> pacing release, as R0436 deferred the display governor. Host verify
> 28,684/0 (28,636 + 48; every prior check byte-identical); cross green.
> **Bare-metal bring-up (D5) CLOSED 2026-09-06: Paula is AUDIBLE on the
> Pi 4** (Francesco confirmed a clean ~3s tone on the 3.5mm jack). Five
> boots + a Fable deep investigation resolved it: reset-wiped-tone → no
> pacing → a PWM BERR (unspaced register writes lost the channel enable) →
> and finally the Pi 4 jack is on GPIO 40/41 = **PWM1** (0xFE20C800), not
> PWM0, with L/R swapped (BCM2711 datasheet + Pi 4 schematic + Circle
> cross-check, `docs/deep_investigation_pi4_pwm_audio_routing.md`). The
> audio device (PWM1-to-jack, 54 MHz osc, ~26.4 kHz) is hardware-validated;
> the RTF-3 audio-path COST (a timed R0375-method charge, distinct from the
> path working) remains owed together with the R0436 framebuffer cost — the
> timed-cost instrument is not yet built. Files:
> `docs/adr/0046-hal-audio-sink.md`, `releases/R0438_Audio_Sink/`.

> **R0437 (Paula's audio output representation) — FROZEN (Gate 5)
> 2026-09-05.** The "heard" half's first release: completes Paula's
> deferred DAC read-out (ADR-0029's stored-not-consumed bundle) — the
> `penhi`-selected 8-bit signed sample stored at the two arc instants and
> `out = sample × live AUDxVOL` in a new `am_chipset_audio_output`
> accessor, with the stereo sides (SRC-4: 0,3=LEFT, 1,2=RIGHT, resolved
> against a web-vs-printed-manual conflict by §7.3). ADR-0045 ratified in
> advance ("emendo/ratifica, procedi"); three blind Gate 2 reviews + a
> Fable deep investigation established the faithful mechanism: the DAC
> reads the volume LIVE (`volcntrld` = counter phase-reset, not a value
> latch — node0017/00F2/00E7, RKM node0035), so mid-playback volume
> envelopes track ≤64 CCK with no DMA restart, and **ADR-0029's arc table
> is correct and unamended** (no re-ratification). Host verify 28,636/0
> (28,608 + 28; every ADR-0029 audio observable byte-identical). No HAL
> boundary / no Pi 4 audio device (D5) — the next release adds the audio
> sink on the ADR-0044 pattern. Files: `docs/adr/0045-paula-audio-output.md`,
> `releases/R0437_Audio_Output_Representation/`.

> **PLATFORM OUTPUT MILESTONE OPENED 2026-09-05 (R0436, the display
> framebuffer).** With the RTF-3-closure criterion met (busy 1.30×,
> above 1.25×), the Roadmap's next milestone after Custom Chipset is
> unblocked, and it is also the milestone whose own measurement
> discharges the RTF-3-closure condition (§1's R0435 note; the live
> register row on line ~555). **ADR-0044 (the HAL display-sink boundary)**
> was ratified by Francesco ("ratifico", 2026-09-05) after two blind Opus
> Gate 2 reviews (attempt 1 FAIL→remediated, attempt 2 PASS WITH
> CONDITIONS), and **R0436 is FROZEN (Gate 5, 2026-09-05)** and merged to
> main. It discharges ADR-0008's long-deferred abstract HAL interface for
> the VIDEO half: a per-completed-line display sink (`am_display_sink.h`),
> a NULL-guarded per-CCK hook on `am_bus_t` (off by default → every prior
> run bit-identical), a host mock (the Gate 4 proof), and a Pi 4
> VideoCore-mailbox framebuffer built but NOT hardware-validated. Host
> verify 28,608/0 (28,567 bit-identical +41). **The RTF-3-closure
> measurement is now instrumented but still owed to Francesco's bare-metal
> step**: R0436 provides the framebuffer, but its per-frame target cost —
> the datum the RTF-3-closure condition needs — is measured only on the
> board (§34.5). **Bare-metal bring-up (D4) 2026-09-05: the framebuffer
> WORKS on the board** — mailbox OK (after `hdmi_force_hotplug=1` fixed a
> cold-boot display-detect miss), granted 912x313@32bpp, the eight-band
> pattern rendered full-width in the right vertical order (pixel path,
> units->columns, vpos->row all verified). Two defects found and fixed,
> awaiting a confirmation capture: F-TGT1 an R<->B channel swap in the
> pixel pack, F-TGT2 framebuffer cache coherency (a `dc cvac` flush after
> the draw; continuous-display coherency is the pacing release's to
> decide). **Boot 3 (2026-09-05) CONFIRMS both fixes on hardware**: the
> eight bands render in the intended colours, clean and full-width, no
> streaks — the **display-sink and framebuffer PATH is hardware-validated**
> (F-TGT1/F-TGT2 confirmed). Francesco's boot-3 review then found two more
> artifacts, both in the bring-up TEST-PATTERN driver (`main.c`), NOT in
> the sink/framebuffer HAL: **F-TGT3** a field overrun (227*40*8 = 320
> lines > the 312/313-line PAL field, so orange wrapped over row 0 — orange
> at the top as well as the bottom) and **F-TGT4** a mid-line seam (COLOR00
> rewritten between mid-scanline CCK elapses). Both fixed by driving the
> pattern line-aligned (COLOR00 only at a vpos change) for exactly one
> field. Boot 4 confirmed F-TGT3 fixed (orange only at the bottom, right
> edge clean); a residual left-edge notch at band boundaries (F-TGT5) was
> characterised as a synthetic-test-pattern artifact (the CPU rewrites
> COLOR00 at each scanline boundary and the framebuffer maps the full line
> incl. the horizontal border; verified: the model has no COLOR00 write
> latency), NOT a display-path defect and never seen with real content.
> **Francesco accepted F-TGT5 as documented and froze (2026-09-05); D4
> CLOSED, R0436 complete, framebuffer hardware-validated.** The "active
> window vs full line" mapping question travels to the display/pacing
> release. Captures + log:
> `releases/R0436_Display_Framebuffer/tests/target/`; details in that
> release's `tests/host/validation_report.md`. A dedicated
> Platform Output state file (and the CLAUDE.md item-1 pointer) will be
> opened when the second Platform Output release (pacing/audio) opens;
> until then this file remains the resumption point, because the RTF-3
> tie-in lives in its live register. Files:
> `docs/adr/0044-hal-display-sink.md`, `releases/R0436_Display_Framebuffer/`.


**Most recent freeze: R0435** (BUILD RESERVE, RTF-2 — the one-shot
R0374 §8 reserve SPENT: the bare-metal image is now built `-O3
-mcpu=cortex-a72 -flto`, which the Real-Time Fidelity Research measured
recovers the busy machine from 0.81× to **1.30×** on the target, above
the 1.25× criterion, golden byte-identical; the three LTO-vacuous symbol
checks re-based; no `src/machine/` change; host verify 28,567/0; target
validated by Francesco's session-3/5 captures; accepted 2026-09-05 with
the RTF-3-closure condition — Platform Output must be measured before
RTF-3 closes, and if it erodes the machine below 1.25× the closure
suspends and E1's evaluation opens). Before it: **R0434** (SERIAL QUIESCENCE GATE — RTF-3's third
release: a two-bit mask skips the transmitter at rest and the receiver
hunting on an unchanged pin, cleared at the SERDAT write and the RXD
seam, re-derived after each arc; eighteen serial-state goldens from the
unmodified engine; three of the five predicate terms found to be
equivalent mutants and kept as redundant defence; ADR-0043 ratified and
frozen 2026-09-04; verify 28,567/0; host proxy −3%, the target figure —
88 ns/CCK ungated in session 1 — owed to RTF-3's campaign; zero bytes
added; the ungated-engine pattern's last measurable instance closed).
Before it: **R0433** (DENISE QUIESCENCE GATE — RTF-3's second
release: inside `den_tick`'s per-period loop the serializer, colour,
sprite and collision work is skipped when its outputs are provably
constants (empty serializers, zero histories, no sprite armed, shifting
or latched), every buffer write, the HAM hold and CLXDAT's continuous
bit unchanged; the playfield flag exact per clock, the sprite flag at
the line boundary; twenty-four Denise-state goldens from the unmodified
engine; the fifteenth structural check; ADR-0042 ratified and frozen
2026-09-04; verify 28,462/0; host proxy 56.9 → 24.2 ns/CCK on the idle
guest (4.9× → 11.6×), a finding not a criterion; zero bytes added
(tail padding); target figure owed to RTF-3's campaign). Before it:
**R0432** (AUDIO QUIESCENCE GATE — the first
release of the approved Real-Time Fidelity Recovery milestone's RTF-3:
an audio channel in state 000 with DMA off and its period counter
already reloaded is skipped, re-armed by any DMACON or AUDx write;
equivalence at every instant, proven by fifteen audio-state goldens
generated from the unmodified engine; ADR-0041 ratified and frozen
2026-09-04; ADR-0029 D7 AMENDED — the channel order is ascending and
load-bearing, not free; verify 28,324/0; host proxy −6.4 ns/CCK; the
target figure owed to RTF-3's campaign; interim register: this file's
§3d). Before it: **R0431** (INTERLACE TIMING — the master clock's
first input: BPLCON0's LACE published on change by the bus, the field
flop LOF alternating 313/312 (PAL) and 263/262 (NTSC) fields, the NTSC
line alternation carried by a free-running flop per node004D's
four-field pattern, VPOSR's LOF from the flop; I-6 DISCHARGED; ADR-0040
ratified with conditions C-R1/C-R2 and frozen 2026-09-04; verify
28,205/0; obligation 11's R0375 measurement HANDED OFF to Francesco —
§3d; **the Custom Chipset milestone's chipset work is complete**: only
the performance prompt Francesco announced and R-e of the Input work
remain open in this file). Before it: **R0430** (KEYMAP REACHABILITY CORRECTIVE — three
A500 keys no PC keyboard could produce, and the invariant that now
forbids the whole class; frozen 2026-09-03 after Francesco confirmed
End/Insert/Home on the board). Before it: **R0422 and R0424** (the Input work's two
hardware-touching releases — the Pi-side packet decoder and the RP2040
keyboard firmware — both frozen 2026-09-03 after Francesco validated
them on the board; the whole path from a USB keypress to the CIA-A
model now exists and is validated on real hardware, and only **R-e**,
binding the keyboard into a running machine, remains of the Input
work). The chipset component order's own last frozen release, and the
resumption point for it: **R0429** (DENISE COLLISIONS — CLXCON/CLXDAT
computed per hires period in the machine from the planar codes and
sprite presence, the READ_EFFECT class's second member; the Denise
phase's last element, F-SP11 closed, Annex A.1 condition 1 discharged;
ADR-0039 ratified and frozen 2026-09-04; verify 28,096/0; the chipset
component order is COMPLETE — the interlace-timing release remains).
Before it: **R0428** (DENISE SPRITES — eight comparator/serializer pairs
on the window's own axis, attachment, the fixed and BPLCON2 priorities
with node0159's cyclic case, the merge into the Display Representation
plus a per-period sprite-presence buffer for R0429; ADR-0038 ratified
and frozen 2026-09-03; verify 27,997/0; no new constant; conventions
C-DS1–C-DS10 below) and **R0427** (DENISE
PLAYFIELD — the machine's first
pixels: ADR-0037 ratified 2026-09-03, implemented on Opus, frozen the
same day — six serializers loaded by BPL1DAT, the history tap for the
fetch-to-display latency and BPLCON1 scroll, the 32-colour table,
single/dual/HAM/EHB selection, the display window and border, and the
Display Representation — the last completed line, colour + planar code
per hires period; the Exec §18.3 publication boundary decided at Gate 2:
option (b); verify 27,801/0; conventions C-DN1–C-DN10 below). Before it:
**R0426** (BLITTER — the last Agnus DMA engine:
ADR-0036 ratified 2026-09-02, implemented on Opus, frozen 2026-09-03 —
the open-slot participant with the third arbiter predicate, both
datapaths, Table 6-2's cycle engine, nasty, BBUSY/BZERO/BLIT/BFD live;
verify 27,613/0; nineteen conventions C-BL1–C-BL19 and six renderings
R-1–R-6 in the register below). Before it: **R0425** (CPU PREFETCH QUEUE / DS-1 — the level-1
prefetch model that shifts the CPU's opcode fetch onto the R0395 slot
grid at the instruction tail, so the Blitter can be modelled against a
CPU that fetches where the hardware does; X-C1/STOP discharged; the
2-word-prefetch family left as a Visual68000 level-2 residual per
Francesco's scope decision). Before it: R0420 (KEYBOARD RECEIVE MODEL —
R-b of the Input work: the guest-observable keyboard behaviour of ADR-0034 D3
behind the event boundary, and the binding that clocks it through
R0419's CIA-A receiver. **Seven Gate 2 attempts, six failures** — the
hardest-won release of the milestone. The architecture that survived
is ASK-THE-OWNER: the keyboard model reads the receiver's bit phase
(`am_cia_serial_phase`) and takes the handshake pulse latch
(`am_cia_sp_pulse_take`) from `am_cia`, the one owner, and mirrors
nothing — which is what finally closed a §15.6 two-owner drift and a
sampled-edge deadlock that six attempts and three distinct
deadlock causes had chased. **ADR-0034 D9 fully RATIFIED** (D1, the
D9.4 alignment obligation and mechanism, and D9.7 the pulse latch);
CC-39/CC-40 rowed, CC-40's `/KBRST` departure Francesco's; the
supplied golden reference retired to as-supplied; verify **27,336/0**.
The process lesson at its centre — never `git checkout` a tracked
file with uncommitted real work in it — was learned when a repair was
reverted before commit and shipped as a dangling declaration, caught
only by a review reading the compiled code. **FROZEN Gate 5,
2026-09-02, Francesco's approval.**)

*Superseded: R0418* (PORTS/POTENTIOMETERS — the Paula
phase's LAST release, and the model's first INPUT surface: nine
fields, seven decode rows, three seams, one per-line stage, with
the quadrature step in the seam because the pins are the counter's
clock. **Four Gate 2 attempts**: three FAILED — POTGOR reading the
driven DAT bit instead of the pin (the right and middle mouse
buttons unreadable); a delta-2 rule that made two joystick
diagonals read as no direction; the video-standard read placed
where it cannot compile — and attempt 4 died on an account limit,
so **rev 4 reached Gate 3 unreviewed** and Francesco closed Gate 2
by ratification. A post-ratification implementation check then
found **two more blocking defects in shipped code**: `am_chipset_reset`
setting three fields of nine, and a pending START destroyed by any
later POTGO write in the same line. Both fixed and mutation-tested;
the acceptance suite that could not catch the first was itself the
release's THIRD vacuous suite. Conventions CC-30 and CC-34 retired
unused; CC-31/32/33/35/36 live; SRC-10 resolved 3-to-1. Protocol
rule **A-iv-quater** installed — figure nodes carry no text, so no
sweep can reach them; Figure 8-3, the gate-level schematic of the
very decode two attempts had failed on, had never been opened.
**ADR-0033 rev 4 and the ADR-0028 C-13 amendment RATIFIED
2026-08-29; Gate 5 FROZEN 2026-08-29 on Francesco's approval.**
verify **27,278/0**.)

*Superseded: R0417* (SERIAL UART — Paula's bit-serial
machinery: eleven scalars with three TRANSCRIBED nonzero resets,
the literal TSRE predicate (the $00 byte rescued), CC-28/CC-29,
SRC-8/SRC-9 both RESOLVED with named winners (SRC-8 corroborated
by DiagROM's own polling idiom), the RXD/TXD seam, and **the
external-oracle harness PROVEN end to end** (a synthetic ROM with
DiagROM's exact btst idiom: 25/25 characters decoded; **DiagROM
itself refuses on the ratified map — 512 KB @ $F80000 vs
ADR-0016's 256 KB @ $FC0000: RESOLVED 2026-09-02, the map is FROZEN
as ratified (ADR-0016 annotated in place); DiagROM's real binary is
out of scope for the A500 map, the harness uses a synthetic $FC0000
ROM. Francesco's decision.**);
verify **27,136/0**; three Gate 2 attempts + the pasted-sweep
process condition; **ADR-0032 RATIFIED 2026-08-28, TX+RX confirmed**).
Before it: R0416 (DISK DMA — the model's FIRST
memory-WRITING channel: the fourteen-signature de-const fold
(ADR-0026 D4 / ADR-0015 D2(b) / ADR-0022 amended in place, the
read-only property now a DISCIPLINE guarded by the new
check (4)), the double-write arming interlock, WORDSYNC/resync as
sync-markers, DSKBYTR's READ_EFFECT class, the drive boundary as
this release's test seam, TEN scalars; verify **27,017/0**; FOUR
Gate 2 attempts — the reviews measured the cascade to the truth
(5→7→14, compiler-proven) and installed TWO permanent guide rules
(A-iv-bis the silent ISO-8859 grep, A-iv-ter the hard-wrap-blind
grep); **ADR-0031 RATIFIED 2026-08-28**). Before it:
R0413 (AUDIO DMA — the Paula phase's
first release, the THIRD engine class: four per-channel state
machines transcribed arc by arc from Figure 5-8, D9's pipelined
request cadence, the delayed block-done instant (all sources
reconciled), attach at the pbufld instants, 26 selects; verify
**26,908/0**; FOUR Gate 2 attempts — the record: FAIL (napnav/exit
provenance/Figure 6-9 never read → R0414/derivation undecided),
FAIL (the un-audited arc + the machine stuck in 101), FAIL (two
arithmetic errors caught by mechanical execution), PASS WITH
CONDITIONS (a second independent simulator agreeing
event-for-event) — all archived with the oracle in the release's
docs/; **ADR-0029 RATIFIED 2026-08-28**). Before it,
frozen the same day: R0414 (the GRID ANCHOR CORRECTIVE —
Figure 6-9 read for the first time: refresh $01-$05 + CC-24, disk
$07-$0B, audio $0D-$13, sprites $15-$33 ($15+4n/$17+4n), $35/$37
free; the clamp INVARIANT — refresh, disk, audio AND sprite 0
structurally beyond any DDF program; verify **26,614/0**, twelve
unrelated suites byte-identical; Gate 2 PASS WITH CONDITIONS with
the reading independently confirmed and the counter-hypothesis
killed six ways; **ADR-0030 RATIFIED 2026-08-28**;
ADR-0028 and ADR-0025 amended IN PLACE). Before it: R0412 sprite
DMA — the eight fixed-slot channels on what R0412 believed were
the odd $19-$37 pairs *(corrected to $15-$33 by R0414 — this
sentence kept with its erratum note per C-10)*, beam-driven
(CC-20 rev 2), CC-21's two-clause field restart, 48 selects in the
one decode table, SRC-1 discharged by BPU-parameterized derivation;
verify **26,605/0**; Gate 2 FAIL → PASS WITH CONDITIONS, plus an
independent BLIND review CONCUR WITH NOTES — three reports archived
in the release's docs/, every check re-executed from sources;
**ADR-0028 RATIFIED 2026-08-28**). Before it: R0411 the
Copper — the second DMA
claimant on the EVEN class, the chipset-owned decode table, the
STROBE-on-any-access class, CC-18 suppress-and-continue, R0410's
bounded-denial guarantee RETIRED and the retirement demonstrated on
day one by `test_agnus_skeleton`'s own COPEN writes; verify
**26,425/0**; two-attempt Gate 2 — rev 1 FAILED on five blockers,
the decisive two being the WAIT mask zeroing the unmaskable VP7 and
the slot parity REVERSED against the code's own even-free grid;
both reports archived in the release's docs/; **ADR-0027 RATIFIED
2026-08-28**). Before it: R0410 bitplane DMA
(ADR-0026 ratified), R0409
Agnus skeleton, R0408 E-synchronized access (H-M4 discharged),
R0407 interrupt backbone, R0406 CIA implementation, R0405 CIA
architecture, R0404 the milestone's Gate 0 research. **The CIA
phase of the milestone is COMPLETE** except deferred items on their
named lists (SDR shifting, SP/FLAG, CNT drivers, the entry-timing
deviation).

**R0405 gate history (now frozen; kept compressed for the record):** ADR-0022 revision 1 was ratified by Francesco in writing
2026-08-26 with the Gate 2 review in flight; the review returned
**FAIL** (3 blocking findings, 11 conditions). The decisive finding:
revision 1's reset convention CC-4 contradicted AHRM node0153 — one of
**five Appendix F leaves R0404 never fetched** — which documents the
8520 reset state (timer latches reset to **$FFFF**, not zero). All
fourteen conditions are applied as **ADR-0022 revision 2** + design
revision 2 (OVL/RESET re-routed through the CIAs discharging ADR-0016
D5, explicit `am_memory_attach_chipset` routing, complete semantics,
CC-5 partiality rule, §17.6 classifications, successor scope re-cut
into two single-source releases). **Revision 2 needs Francesco's
re-ratification** — revision 1's ratification is recorded, not carried
over. The chip-core draft (`am_cia.h/.c` + `test_cia_core.c`,
untracked) is being updated to revision 2's semantics.

**ERRATUM against R0404 (recorded 2026-08-26, §30.9):** its record's
claim "Appendix F fetched complete this session" was **false** — nodes
014F/0150/0151/0152/0153 were unfetched (all five on-point; node0153
contradicted CC-4). Now fetched, verified, and the link graph swept to
its leaves (node02E1 example listing also cached). Transcription
accuracy separately spot-checked verbatim at six points: the defect
was completeness, not accuracy. Full text: R0405's release document
§3. The frozen R0404 folder itself is untouched (§11.2).

**Gate 2 re-attempt (2026-08-26): PASS WITH CONDITIONS** — all three
blockers verified discharged; 10 further conditions, none moving the
seven decisions, applied the same day (the largest: `reset_line`
writer discipline — two writers inside the CPU module, machine
read-only, `stopped`'s invariant kept; CRB INMODE=11 fires as mode 10
on the idle-high CNT level gate; counter reset = interpretation I-2;
CC-5 restricted to genuine silences + a §24.3 deferral list; casualty
list corrected to `test_memory_map.c:715`; implementing releases'
Gate 3 on Opus per rule 13, Gate 2 inheritance recorded as a rule-10
extension). Both review reports archived in R0405's `docs/`. Draft
core 89/89 PASS standalone. **R0405 frozen with ADR-0022 "Accepted
subject to re-ratification"** (ADR-0021 precedent).

**ADR-0022 rev 2: RE-RATIFIED** and **ADR-0023: RATIFIED** by
Francesco in writing, 2026-08-27. **ADR-0024: RATIFIED by Francesco
in writing, 2026-08-28** ("ok ratifica"), after his three-check
pre-ratification verification (per-phase test executed on all five
phases; sweep confirmed against the transfer-at-anchor shape twice;
the entry-bias magnitude/trigger/owner added to the H-6 row in the
same act). **ADR-0025: RATIFIED by Francesco in writing, 2026-08-28** ("ok
committa, ratifico ADR0025"), with the I-8/CC-13 register rows added
in the same act. **No ADR ratification is currently owed.**

**R0406 FROZEN 2026-08-26** — the 8520 pair is live in the machine.
Gate 3 on Opus (rule 13) + Gate 4 independent confirmation: `verify`
**25,728 PASS / 0 FAIL** (+206 over R0405's measured 25,522), six
rule-14 disclosures in the release's validation report (largest: the
ADR's "zero new code for word access" prediction needed one shared
byte-level resolution), one named casualty reworked, structural guard
now covers every participant TU. The overlay's two authorities agree
after RESET by construction — attempt 1's failure scenario is
unreachable and a test asserts it.

**R0407 FROZEN 2026-08-27** — the interrupt backbone is live:
CIA /IRQ → I-4 falling edge → INTREQ → INTENA gate → derived level →
CC-9 composition with the connector → boundary poll → ADR-0012 entry,
end to end, test-covered in both service orders. `verify` **25,859
PASS / 0 FAIL** (+131). Gate history: ADR-0023 rev 1 FAILED Gate 2
(migration executed by the reviewer: 31 broken checks; node030C in a
falsely-"complete" subtree disproved CC-6's silence premise →
re-decided EDGE as I-4; RESET-vs-Paula undecided → D6; `max`
unnumbered → CC-9 OR); rev 2 PASSED WITH CONDITIONS (10, applied);
Gate 3 on Opus (rule 13); ADR-0023 RATIFIED before freeze. **Four
errata now recorded on the completeness failure mode** (R0404
Appendix F; R0407 RKM ch. 26; R0408 the UM's scanned Appendix B,
invisible to the text layer) — standing correctives: extract and
diff the link graph; never write "the sources do not state X"
without checking what they state adjacent to X; **a source
survey states what the PDF's page count says the document contains,
not what its text layer happens to surrender** (the R0408 tell: the
TOC listed Appendix B, the text ended at Appendix A); and — R0409's,
the first caused by READING rather than fetching — **a complete
cache guarantees nothing about coverage: every register-level claim
is swept for ALL nodes naming its register or bits, chapter
exclusions notwithstanding** (node018A's beam-register bit table
lives in ch. 8 because of the light pen, and a chapter-level
exclusion swallowed it). **And the meta-corrective, earned by R0409's
second Gate 2 FAIL and ranked above the other four: A CORRECTIVE IS
NOT APPLIED UNTIL IT IS EXECUTED AND ITS EXECUTION IS SHOWN.** Twice
in one release a corrective was authored and not run (the register
sweep at rev 2; a commit message claiming a state-file edit its diff
did not contain at rev 3's first pass). R0409 carries a **second
erratum against its own Gate 0** for the first of these; from now on,
applied-ness is confirmed against `git show`/diff, never against a
commit message or a session's report.

**AGNUS Gate 0 research record: WRITTEN (2026-08-28), extended
through two errata to F-AG20** —
`releases/R0409_Agnus_Beam_And_Arbiter/docs/research_agnus_ground_truth.md`,
verbatim from the complete cache (priority order, the
226-slot budget, even-cycle 68000, blitter-nasty, DMACON $096/$002,
TAS third confirmation, VPOSR/VHPOSR bit layouts, VERTB at line 0,
the refresh slots' strobes incl. the 227/228 long-line
identification). Five open questions handed to Gate 1, listed in the
record.

**R0409 FROZEN 2026-08-28** — the beam is readable (VPOSR/VHPOSR
from the master clock, chip ID per profile: PAL $00 / NTSC $10),
DMACON exists (gating nothing, saying so), VERTB is the first
custom-chip hardware interrupt source. `verify` **26,151 PASS / 0
FAIL** (+111). Gate 2 took THREE attempts (two FAILs — LOF reversed
on the sources; the sweep corrective authored-not-executed — then
PASS WITH CONDITIONS, diff-verified); Gate 3 on Opus with the
casualty sweep attributed and five mutation checks; Gate 4 confirmed
independently. **ADR-0025 awaits Francesco's ratification.**
*(Historical text as written at R0409's freeze; ADR-0025 was
RATIFIED 2026-08-28 — the ledger row is authoritative.)*

**Next action: PORTS/POTENTIOMETERS** (the Paula phase's LAST
item): JOY0DAT/JOY1DAT/JOYTEST, POT0DAT/POT1DAT/POTGO/POTGOR —
closing the phase, after which the component order moves to the
BLITTER (which inherits: DS-1 prefetch FIRST by Francesco's
standing decision; the odd free slots $35/$37; the slot-request
scalar question; BLTDDAT's ER class membership; BFD/I-7).
**ADR-0032 RATIFIED 2026-08-28 (TX+RX confirmed).** And
**the DiagROM map question is HIS**: support requires widening
the ROM window to 512 KB @ $F80000 — a map ADR amending ADR-0016
(H-M2's own row: "any widening belongs to a map ADR").
**ADR-0031 RATIFIED 2026-08-28.** **ADR-0029 RATIFIED
2026-08-28.** Both formerly-suspended decisions
are CLOSED 2026-08-28: §25 RATIFIED; the ADR-0008 re-pointing
ACKNOWLEDGED (noted in place in ADR-0008).

*(The original PAULA next-action framing, kept:)* PAULA (component
order position 5 — audio and
disk DMA on the fixed grid's audio/disk slots, the ADR-0008
Exec-Architecture principle ratification due no later than its
Gate 2 per §3's owed list). Under the Gate 0 Research Protocol:
sweep shown, dispositions complete, weighting per family B. Note
the sprite release consumed the SPRITES step (it was Agnus-side
machinery, not a component of its own — the rev-1 "position 4"
label was wrong against the enumeration below, where position 4 is
the Copper and 5 is Paula). **ADR-0028 RATIFIED 2026-08-28** — no ADR ratification is
currently owed.

*(Superseded R0412 next-action text, kept for context; its slot
identities were computed on the pre-R0414 anchors:)* the eight
sprite DMA channels, inheriting SRC-1 and the fetch-vs-fixed-grid
overlap rows — both DISCHARGED at R0412: SRC-1 closed by the
BPU-parameterized derivation (under R0414's corrected map the
closure SIMPLIFIES: node0089 exact from BPU≥2, sprite 6 never
touched by a $30 window), the overlap row modelled as CC-20 rev
2's denial semantics.

*(Superseded R0411 next-action text, kept for context:)* the
MOVE/WAIT/SKIP instruction set (ch. 2, fully cached), its odd-cycle
bus requests (node0048 — R0395's F-13 outlier, whose dissent the
Copper release directly inherited: the outlier LOST — the Copper
rides the EVEN class, and rev 1's odd-parity reading was a Gate 2
blocker), COPEN becoming load-bearing, WAIT consuming R0409's beam
counters.

*(Superseded original next-action text follows for context:)* The source problem
is SOLVED in advance: on 2026-08-27 the session fetched **the
complete AHRM guide — all 745 nodes, closure verified by extraction
and diff (zero unresolved references)** — to the scratchpad
(`ahrm_full/`); the three completeness errata can no longer recur
against this source. What remains for Gate 0: read the Agnus-scope
chapters (ch. 1 clocks/beam/DMA basics, ch. 2 Copper for later, ch.
7's DMA control, Appendix A/B register summaries) and write the
verbatim research record; then ADR + design; Gate 2 independent
review before freeze (R0398); Gate 3 on Opus. Scope: the beam
(hpos/vpos are already the master clock's), VERTB's wiring into the
R0407 backbone, the DMA slot-grid arbiter on R0395's fixed grid,
chip-RAM contention (H-2/H-3's first real stress). Owed to Francesco
meanwhile: **ADR-0024 ratification** (presented 2026-08-27).

### Component order (Roadmap v1.4, unchanged)

**CIA A → CIA B → Agnus → Copper → Paula → Blitter → Denise.**

Standing schedule marks: **the prefetch trigger sits before the
Blitter release** (Francesco's decision, 2026-08-26); **ADR-0008's
HAL-interface Gate 2 fires at Paula**, and the multi-core principle
(Exec Architecture v1.4 §25) is due for ratification no later than
that Gate; the **per-component performance cadence** (R0375 frozen
method, executed by Francesco alone) runs after each component.

### Already in hand

- **The fixed DMA slot grid** (R0395) — Figure 6-9 as checked data;
  Agnus builds the arbiter on it.
- **The bus trace instrument** (R0396) — how contention gets observed;
  point it at H-2/H-3 first.
- **Machine profiles** (R0394/ADR-0020, ratified) — PAL and NTSC both
  composable; Agnus asks the machine.
- **The interrupt entry** (ADR-0012) — autovector $18+level, already
  implemented and now primary-source-confirmed (R0404 F-CC2).
- **The Exec Architecture v1.4** with its two annexes — advisory
  inputs to the Platform Output ADR and the Denise Gate 2.

## 2. The live register (inherited from the campaign, updated at R0404)

The full register text lives in `CORRECTNESS_CAMPAIGN_STATE.md` §5.4
(now closed history); this table is the delta-adjusted index. **A
range is not an enumeration** — every live item is listed.

| item | state | this milestone's involvement |
|---|---|---|
| **H-1** (NTSC long-line phase) | open; the LENGTHS were sourced at R0325 (`am_timing.c` quotes node004C verbatim) and **re-confirmed by R0409's record (F-AG11)**; the PHASE remains conventional, and the beam suite derives expectations from `am_timing_line_length()`, never asserting the phase as fact; **carrier changed at R0431: a free-running line flop (node004D's four-field pattern, F-IL3), reset 0 = R0325's phase convention; the phase itself remains conventional** | phase: a primary-source statement of the phase, or hardware evidence — the milestone's beam-counter work cannot reach it under LACE = 0, 262 being even |
| **H-2** (intra-instruction bus placement) | open; **first real competitor exists since R0410** (bitplane theft), **second since R0411** (the Copper) | bus-trace evidence; the trace discriminates steal_wait from waits |
| **H-3** (CPU slot phase / mis-phase wait) | open; **stressed since R0410** — the fetch engine denies real slots; `waits` keeps meaning mis-phase alone (steal_wait is the sibling, WIDENED at R0411 to count EITHER Agnus claimant; per-thief attribution deferred, named in ADR-0027) | bus-trace evidence on the two discriminated counters |
| **H-6** (IACK duration + E phase) | **data-access half discharged at R0408** (per-phase table sourced: best 10 / worst 19 clocks, Appendix B read); **IACK half source-answered** (F-ES6: the vector fetch IS an E-synchronized cycle) with the model keeping X-C7's printed 44(5/3) as a **disclosed §24.3 deviation** (ADR-0024 D5) | resolution: a dedicated entry-timing release reusing the ESYNC mechanism — **the model runs SHORT by 6..15 clocks (3..7.5 CCK) per autovectored entry, one-sided, accumulating** (ADR-0024 D5); trigger: **no later than the Historical Boot milestone opens** (interrupt-heavy Kickstart code is where the bias accumulates); owner: the milestone release flow |
| **H-7** (IPL sample point) | open; consequential since R0407; the boundary-poll convention stands; **R0408 disposed of it explicitly** (ADR-0024 D7): the ESYNC change alters cycle durations, not sampling granularity *[AMENDED by ADR-0023 A2 (R0563), RATIFIED 2026-11-18: the reason is inaccurate (Figure 5-11, UM p.5-10, places the sample at the end of S4 of the last bus cycle; G0 t1 §2). H-7 now covers chipset-event level changes only ("sampled at the boundary CCK", kept, reason rewritten in A2.3 D-A2.3, trigger: bus-trace evidence). Register-write changes are CC-41 / R-IPL-LAT.]* | Figure 5-11 re-read moves to the bus-trace/Visual68000 track, where intra-instruction evidence first exists |
| **H-8** (pre-fault clocks) | open | bus-trace evidence |
| **H-9** (CIA TOD wiring) | **limb 1 VERIFIED, limb 2 corrected at R0404** | residual: TICK's physical origin — A500 schematics |
| **H-M1/M3** (unmapped/device conventions) | open | windows claimed as components arrive |
| **H-M2** (no mirrors) | open; **disposition recorded in ADR-0022 Consequences**: don't-cares INSIDE the windows modelled, mirrors across the wider space not — a stated choice (window bounds belong to the map ADR), not an evidence difference | any widening belongs to a map ADR *[R0565: re-decided for $080000-$1FFFFF by ADR-0016 A1, CC-46 (RATIFIED 2026-11-22, his Q2 a): chip RAM repeats there at address AND $7FFFF; every other window keeps H-M2]* *[R0584 FROZEN 2026-12-11: closed for the CIA block by ADR-0016 A2 (CC-49); open for every other window; the corners A13 = A12 stay UNMAPPED, rows R-CIA-CORNER-00/-11 in `SIMD_PATHS_MILESTONE_STATE.md`.]* |
| **H-M4** (CIA pages UNCONDITIONED) | **DISCHARGED at R0408**: the windows are ESYNC (5..9 CCK by E phase, transfer at the anchor); best 10 / worst 19 clocks sourced (Figure 10-6 text layer + Appendix B read) | residuals live in ADR-0024: I-5's half-clock, CC-12's ordering, CC-11's parity |
| **H-M5/M6** (ROM write / overlay width) | open | Historical Boot |
| **H-M7** (custom-reg ARBITRATED, has a failing observable) | open — **promoted at R0407** from unobservable inference to the live timing class of four registers (ADR-0023 D7's rider: interrupt suites assert ordering, never CCK totals resting on it) | Agnus work exercises the 3-CCK pin |
| **H-M8** | **RETIRED at R0414 — its own trigger fired** ("a legible reading of Figure 6-9 at that region"): the figure shows disk's three cells at $07/$09/$0B inside its own DISK DMA TIME arrow — the convention's QUESTION (which odd position of $08-$0F is unused) was mooted, not answered: disk is not inside $08-$0F at all. The old grid's free $0F was an artifact of the wrong anchors (it is audio channel 1's slot) | retired |
| **DS-1** (prefetch) | decided: implement **before the Blitter** | its own release + ADR + Gate 2 |
| **DS-2** (TAS lock) | **disposed at R0410**: the first DMA participant exists, the ADR-0015 D12 trigger fired; resolved as no-lock-by-platform-doctrine (third independent TAS source — node012B: the indivisible RMW "will not fit into a DMA memory access slot") | residue: TAS's RMW timing against slot theft — the bus-trace/blitter evidence track |
| **DS-3/DS-4** | **NOT prefetch (corrected 2026-09-02, R0425 Gate 2 C1)** — DS-3 = X-P12 (MOVEM transfer loop, S-3, R0347 §5); DS-4 = X-P14 (S-4, R0349 §7, already discharged R0379) | do **NOT** discharge with DS-1; DS-3 with the MOVEM transfer-loop model, DS-4 already closed. See `CORRECTNESS_CAMPAIGN_STATE.md` DS-3/DS-4 rows |
| **I-8 residui** (hex reading of node00A2's chip-ID values; bits 7-1 rendered 0 against the bus-residue node00A2 itself documents) | open, LOW consequence: the PAL reference machine reads $00 under any reading — only the NTSC constant and unobserved bits are touched | trigger: **any release that reopens VPOSR** (bitplane-DMA touches BPLCON0, not VPOSR — realistically the ECS scope opening, today outside Roadmap §12, or hardware evidence if ever admitted); owner: the milestone release flow |
| **CC-13** (DMACON reset = 0, genuine silence verified twice) | open, **trigger FIRED at R0410**: the enables gate a real engine and reset-0 has its observable (no fetch until enabled — in suite) | further discharge: hardware evidence only |
| **I-6** (LOF=0) | **CLOSED — DISCHARGED at R0431 (ADR-0040 D1/D4):** the literal is the field flop, reset 0 (short); toggles under LACE from the next wrap; the base value's interpretive step is corroborated by node0085's Table 3-13 | trigger for the base value (the normal frame is the short field): hardware evidence; owner: the milestone release flow |
| **I-7** (BBUSY/BZERO=0) | sourced at R0409 (node0123/0126) — **RETIRED at R0426**: DMACONR composes `dmacon \| BBUSY<<14 \| BZERO<<13` from the blitter's live scalars (ADR-0036 D8; ADR-0025 annotated) | closed |
| **CC-14** (BPU=111 fetches nothing; clamp-to-6 weighed and rejected) | open | trigger: hardware evidence; owner: the milestone release flow; **the mid-line-BPU=7 edge clarified at ratification**: stops fetching at the next slot, the per-slot gate pattern |
| **CC-15** (DDF windows inverted AFTER the hardware clamp claim nothing) | open | trigger: hardware evidence; owner: the milestone release flow |
| **CC-16** (HIRES with BPU=5/6 — unsourced) | planes 1-4 only (the hires pattern's own cells) | trigger: hardware evidence; owner: the milestone release flow |
| **CC-17** (Copper reset: FETCH1 pinned = 0, COPCON reset-0 sourced node0029) | convention, R0411 | trigger: hardware evidence; owner: the milestone release flow |
| **CC-18** (blocked MOVE = SUPPRESS-AND-CONTINUE; the suppressed MOVE still costs its two slots — the gate blocks the destination, never the cycle; rev 1's halt is the recorded rival, rejected on node0052's FULL sentence) | convention, R0411 | trigger: hardware evidence; owner: the milestone release flow |
| **CC-7 scoped exception** (R0411: the STROBE class is excluded — a strobe holds no value to have half of, so a byte write to $088/$089 strobes once; every value-holding register keeps CC-7 unchanged; sourced F-CP12 any-access) | recorded in ADR-0027 and `am_memory.c` | trigger: any release adding a strobe register re-applies the same reasoning; owner: the milestone release flow |
| **SRC-2** (Copper destination ranges — node0052 modelled: <$40 blocked, $40-$7E CDANG-gated, ≥$80 free; node004A and node00AC print different boundaries, recorded not modelled) | node0052 is the modelled source, R0411 | trigger: hardware evidence; owner: the milestone release flow |
| **Unbounded denial under a Copper MOVE run** (§24.3, ADR-0027 — R0410's bounded-denial guarantee RETIRED; faithful non-termination is the adopted posture; **demonstrated at Gate 3**: `test_agnus_skeleton`'s own COPEN writes hung it, repaired with the manual's stop idiom) | impact: a guest bug hangs ARBITRATED accesses, presenting as a CPU/memory defect during Historical Boot; a DIAGNOSTIC step budget (debug aid, not semantics) is the named option | trigger: Historical Boot's first encounter, or Francesco's request; owner: the milestone release flow |
| **SRC-1** | **CLOSED at R0412, closure REWRITTEN at R0414** (the R0412 sentence was computed on the wrong anchors): under Figure 6-9 as read, node0089's "this will disable sprite 7" is EXACT and EXHAUSTIVE from BPU≥2 and vacuous at BPU 1 — a $30 window can never reach sprite 6; node012B's "one or more" covers wider windows. No parameterization needed | closed; the residual I-9 carried is DISCHARGED (below) |
| **I-9** | **DISCHARGED at R0414 — its own trigger fired**: Figure 6-9 read legibly at the region; the in-order assignment is a TRANSCRIPTION (pairs 0-7 printed beneath the cells), the anchors corrected to $15+4n/$17+4n (sprite 7 = $31/$33). SRC-1's inherited residual discharges with it | closed |
| **Fetch-vs-fixed-grid overlap** | **MODELLED at R0412** as CC-20 rev 2's denial semantics (bitplane claim → sprite slot fetches nothing, sequencing proceeds); the full steal table published in the design | further discharge: hardware evidence on the denial micro-consequence |
| **CC-19** (sprite reset: FETCH_CONTROL pinned = 0; F-SP14's shown silence — node0171 silent, CC-13's reasoning supplies zero) | convention, R0412 | trigger: hardware evidence; owner: the milestone release flow |
| **CC-20 rev 2** (beam-driven sequencing: transitions bind to slot positions; denied slot / NULL storage = no fetch, no advance, sequencing proceeds; gate-off = channel frozen entirely, node00BE-supported — DISTINCT from denial; termination-under-theft conditional on the vertical gate, the DIWSTRT-0/1 corner disclosed and suite-rowed) | convention, R0412 | trigger: hardware evidence on the denial micro-consequence; owner: the milestone release flow |
| **CC-21** (field restart: two clauses — FETCH_CONTROL at the vpos 0→1 boundary, UNGATED by DMACON on the Copper-reload precedent; no engine fetch on line 0 regardless of state; rejected rival (0,0) breaks node02D2's own listing 5-of-8; edge: VSTART equal to the control-fetch line cannot match — a case node00C4's blank-line rule forbids anyway) | convention, R0412 | trigger: hardware evidence or a primary statement of the actual fetch-start line; owner: the milestone release flow |
| **CC-22** (audio timing posture: requests served at the channel's slot, the word delivered the same CCK; BOTH readings of node00F2's "14 clock cycles" recorded — skew-after-slot vs transfer-to-slot latency, under the second the model is exact) | convention, R0413 | trigger: bus-trace-level audio evidence (pairs with H-M7's pin); owner: the milestone release flow |
| **CC-23** (audio state encoding: the figure's own sq2-0 codes, IDLE pinned = 0; codes 4/6/7 unreachable) | convention, R0413 | trigger: hardware evidence; owner: the milestone release flow |
| **SRC-4** (stereo sides: web AHRM 0-3 = R-L-L-R vs printed 1st ed. L-R-R-L "identical to the real hardware") | recorded, no model impact (no audio output device), R0413 | trigger: the bare-metal audio-output release (which also inherits ADR-0008's re-pointed HAL trigger and the DAC stored-not-consumed bundle); owner: that release |
| **SRC-5** (the 010→011 attach-interrupt gate: the figure prints AUDxAP·AUDxON literally; the 011→010 arc's symmetry suggests /AUDxON) | the literal print modelled (§6.4), R0413; the per-word attach-period interrupt asserted as its observable | trigger: hardware evidence; owner: the milestone release flow |
| **SRC-6** (the length counter counts ARRIVALS: node00F2's prose over the figure's arc silence on 101→010 — three grounds; without it every first pass reads one word past the block) | the prose modelled, the divergence in D2's own normative row, R0413 | trigger: hardware evidence; owner: the milestone release flow |
| **Both-attached length accounting** (ATVOL+ATPER on one channel: two arrivals per word period, one lencount — the pass reads one word past the block; NO source derives this configuration) | implemented literally from D2's table; the observable asserted as disclosed-measured-not-sourced, R0413 | trigger: hardware evidence or a primary source on both-attached counting; owner: the milestone release flow |
| **Audio stored-not-consumed bundle** (`aud_outbuf`, `aud_vol`'s DAC application, the output pins; the ADKCON disk bits 14-13/12/10/9/8 → the disk release; bit 11 UARTBRK → the serial release) | stored at R0413, the LACE/I-6 shape | triggers: the owning releases named per item |
| **CC-28** (RX sampling phase: floor(3·(RATE+1)/2) after the start edge — the corpus gives the interval, never the phase) | convention, R0417 | trigger: hardware evidence or a primary source; owner: the milestone release flow |
| **CC-29** (overrun overwrite: the new word loads, the unread one destroyed) | convention, R0417 | trigger: hardware evidence; owner: the milestone release flow |
| **SRC-8** (SERDATR.TBE: ch. 8's "not a mirror" LEVEL reading wins over App A's "(mirror)" — corroborated by DiagROM's own poll, which would self-disable under the loser) | RESOLVED, R0417 | trigger: hardware evidence; owner: the milestone release flow |
| **SRC-9** (SERDATR bit 8: ch. 8's Table 8-9 wins — LONG=1 puts DB8 at 8, STP at 9; App A's gloss contradicted its own transmit diagram) | RESOLVED, R0417 | trigger: hardware evidence; owner: the milestone release flow |
| **The DiagROM map question** (512 KB @ $F80000 vs ADR-0016's 256 KB @ $FC0000 — the instrument refuses cleanly; the harness itself proven via the synthetic ROM) | OPEN — Francesco's | trigger: his decision; a map ADR if approved (H-M2's widening rule); owner: Francesco |
| **check_no_dynamic_allocation comment-blindness** (prose "free(" in a comment fails the gate; the cc -fpreprocessed fix exists in checks 3/4) | tooling residual, R0417 | trigger: the next false positive; owner: the milestone release flow |
| **CC-25** (disk feed word-granular; WORDEQUAL stable-between-feeds where hardware is deliberately brief) | convention, R0416 | trigger: the drive layer or byte-level need; owner: the milestone release flow |
| **CC-26** (input overrun overwrites; suspend keeps input live — unmoved words lost, disclosed; dsk_synced survives suspend) | convention, R0416 | trigger: the drive layer or hardware evidence; owner: the milestone release flow |
| **CC-27** (DSKDATR: CPU reads return dsk_dat — a MODELLED DIVERGENCE from node0060's ER legend, "used by DMA channel only", which states no CPU-read behavior; BLTDDAT $000 was anticipated as the class's second member — *R0426 Gate 0: it is NOT one; node001C states "This is a dummy address and cannot be read by the micro", a sentence DSKDATR's node lacks, so a CPU read of $000 keeps returning the unclaimed-offset placeholder and CC-27 stays single-member*) | R0416 | trigger: hardware evidence of a CPU read of $008; owner: the milestone release flow |
| **SRC-7** (DSKBYTR.DMAON: ch.8's three-way AND vs App A's two-way mirror omitting DSKEN — the chapter's dedicated table wins) | three-way modelled, R0416 | trigger: hardware evidence; owner: the milestone release flow |
| **The two documented disk hardware bugs** (last 3 written bits lost — below word granularity; last read word "may not come in" — nondeterministic; the model transfers exactly LENGTH and ALWAYS fires DSKBLK where hardware may withhold it) | recorded, not modeled, R0416 | trigger: the drive layer or hardware evidence; owner: the milestone release flow |
| **Read-only-by-discipline** (the storage view is non-const since R0416; every engine but dsk_tick still only reads — GUARDED by check_bus_discipline check (4)) | the D9 residual, R0416 | trigger: any second storage-writing participant (the blitter) re-argues D9; owner: the milestone release flow |
| **The $DFF180 witness** — **RETIRED at R0427**: COLOR00 is live (ADR-0037 D2); the five `$180`/`$102`/`$104` witness sites moved to the permanent `$DFF1F6` witness (node0060's RESERVED block $1E6–$1FC) or turned positive, each a claim correction | closed, R0427 | closed |
| **CC-24** (the fourth refresh cycle, unplaced: the figure draws it IN FRAME at CCK −1 under its own "adjusted chart" footnote; node0042 states "four refresh time slots" in text; $35/$37 positively excluded — the figure's −2 fetch block covers $34-$37 as bitplane DMA) | convention, R0414 | trigger: modelling the Agnus strobe registers (the Denise/beam work), or a source placing it; owner: the milestone release flow |
| **CC-24, observable since R0426**: the blitter takes any open odd slot, so a three-slot REFRESH class offers a blit ONE more open slot per scan line than the hardware's four would (ADR-0036 D6); every R0426 timing assertion is on the model's grid | consequence, R0426 | trigger: as CC-24 — the row above reopens both; owner: the milestone release flow |
| **C-BL1** (every blit step, idle included, holds one obtained slot — reversed from the Gate 0 draft on node002F/node012B) | convention, R0426 (ADR-0036 D5) | trigger: hardware trace showing the CPU inside a blit's idle slots with BLTPRI = 1; owner: the milestone release flow *[Amendment A3 (R0549), 2026-11-01: C-BL1 (rewritten by ADR-0036 A3, R0549, 2026-11-01): a blit step that moves a word holds one obtained slot; a step that moves no word (a template IDLE entry, or a D entry with nothing pending) executes in an open slot and claims nothing, at either BLTPRI. Trigger: a hardware bus trace showing the 68000 refused such a slot during a blit, or a primary statement that it occupies the bus. See also C-BL24 (LINE fourth slot) and C-BL25 (BLTPRI = 0 release on a no-move entry). The row above is kept as it was.]* |
| **C-BL2** (nasty-off = three consecutive refused CPU-eligible slots, then one released even slot; the count saturates at 3 — R-3) *[ADR-0036 A2, R0496, 2026-09-23: rewritten — three consecutive COLOUR CLOCKS unsatisfied, then one released OPEN slot at either parity, which the 68000 takes; the even-slot rendering was twice node012B's unit.]* | convention, R0426 (D7) | trigger: CPU-throughput trace against a nasty-off blit, or (A2) an original program whose timing fails under the rule and passes under a neighbour; owner: the milestone release flow |
| **C-BL3** (LINE = 4 slots per pixel `[C][-][-][D]`, no flush) | convention, R0426 (D5) | trigger: bus trace of a line blit; owner: the milestone release flow |
| **C-BL4** (Bresenham at 2× scale; SIGN recomputed from BLTAPTL; tie acc = 0 steps the minor axis; program's initial SIGN honoured for pixel 0 only) | convention, R0426 (D4) | trigger: hardware pixel dump of a zero-term line or an inconsistent-SIGN program; owner: the milestone release flow |
| **C-BL5** (texture bit for pixel k = written-word bit (BSH − k) mod 16, replicated across the B word) | convention, R0426 (D4) | trigger: a program whose line LF reads B outside the pixel position, with a hardware dump; owner: the milestone release flow |
| **C-BL6** (writes during a blit land immediately; BLTSIZE restarts; LINE rebuilds its sequence per pixel — R-6) | convention, R0426 (D2) | trigger: any source defining the "undefined" case; owner: the milestone release flow |
| **C-BL7** (BFD gates SKIP exactly as WAIT — one rule; node0059's cross-reference to node005D) | convention, R0426 (D8) | trigger: a source or trace distinguishing SKIP's BFD from WAIT's; owner: the milestone release flow |
| **C-BL8** (reset: all blitter state 0) | convention, R0426 (D1) | trigger: a source stating a non-zero reset value; owner: the milestone release flow |
| **C-BL9** (USE = 0 channels cost the template's idle slots, never fetch — subsumed by D5's template) | convention, R0426 (D5) | trigger: as C-BL11; owner: the milestone release flow |
| **C-BL10** (CPU reads of write-only blitter registers → the window placeholder) | convention, R0426 (D2) | trigger: the placeholder's own owner (display milestone); owner: the display milestone |
| **C-BL11** (immediate flush: the pending D written in the first slot after the last word's cycle — one slot more than node012A's formula, the smallest departure; rows 9/B/D's "- D" are outliers) | convention, R0426 (D5) | trigger: hardware trace of a blit tail; owner: the milestone release flow |
| **C-BL12** (BLTEN/DMAEN cleared mid-blit PAUSES the blit, BBUSY stays set; the nasty monitor keeps running — R-4) | convention, R0426 (D5) | trigger: a source or trace showing abort or completion instead; owner: the milestone release flow |
| **C-BL13** (immediate data: sourced — shifted at the load by the count then in force, disabled A re-derived per word with masks and old-word chain (Figure 6-4's alternative), disabled B presented as loaded (the warning); conventional — the load is a ROTATION, its direction follows DESC as of the write, loads leave the old-word registers alone, the two channel rules not cross-applied) | convention, R0426 (D3 step 0) | trigger: a hardware result for an immediate-B AREA blit with non-zero BSH, for a count changed between load and BLTSIZE, or for a load between words; owner: the milestone release flow |
| **C-BL14** (no A or B memory access in LINE mode, whatever USEA/USEB) | convention, R0426 (D4) | trigger: bus trace of a line blit; owner: the milestone release flow |
| **C-BL15** (fill: IFE wins when both IFE and EFE set; the mechanism runs in ascending mode too, reproducing node012D's "only works correctly in descending mode") | convention, R0426 (D3) | trigger: a source defining either; owner: the milestone release flow |
| **C-BL16** (LINE: w field not consulted, h = pixel count) | convention, R0426 (D4) | trigger: a program relying on w ≠ 2 in LINE mode; owner: the milestone release flow |
| **C-BL17** (disabled-channel pointers never move; a DMA fetch overwrites the channel's data register) | convention, R0426 (D3, D1) | trigger: a source stating otherwise; owner: the milestone release flow |
| **C-BL18** (start instant: a CPU-written blit exists from the next CCK; a Copper-MOVE blit is live in the write's own CCK but steps at the next OPEN slot — Gate 3 finding F-1 corrected the ADR's unreachable "same-CCK first step", D6 governs) | convention, R0426 (D5, annotated) | trigger: a hardware trace of the start instant on either path; owner: the milestone release flow |
| **C-BL19** (the last word of an AREA blit holds the template's full N slots; Table 6-2's six truncated tails, rows C/8/6/4/2/1, are outliers) | convention, R0426 (D5) | trigger: as C-BL11; owner: the milestone release flow |
| **R-1/R-2/R-5** (Gate 3 renderings of ADR-0036 silences: the word's datapath runs at the END of its cycle, after the D-slot — except D-only+USED, in the D-slot before the write; `blt_step_kind` records the TRANSFER (an empty D-slot and an ONEDOT-suppressed write record IDLE); a NULL storage view claims and steps nothing) | rendering, R0426 (ADR-0036 annotated in place) | trigger: a hardware bus trace, or a program observing `blt_step_kind`-level timing; owner: the milestone release flow |
| **am_chipset.c TU split is BLOCKED, not deferred** (6,320 lines after R0426; 7,090 after R0427's eighth engine `den_tick` and the colour path; ~7,600 after R0428's sprite phase inside it — ADR-0037/0038 Consequences): `check_bus_discipline.sh` check (4) exempts the translation unit BY NAME as the licensed storage-writer TU (ADR-0031 D9, ADR-0036 D5), so an `am_blitter.c` or `am_denise.c` split trips the guard | constraint, R0426, extended R0427 | trigger: a maintainability release that first re-cuts check (4) to a licensed-function list, then splits; owner: the milestone release flow |
| **The chipset tick is no longer a no-op for an unprogrammed machine** (from R0427 `den_tick` emits a colour and a planar code per hires period whatever is programmed — §19.3; `test_timing_master_clock.c`'s whole-chipset memcmp became a pre-R0427-prefix memcmp plus a positive `den_units` check — Gate 3 departure D-1, ADR-0037 D8 annotated) | fact, R0427 | trigger: none — a standing fact any future whole-chipset memcmp across time must respect; owner: the milestone release flow |
| **C-DN1** (a Denise register write — COLORxx, BPLCON0/1/2, DIWSTRT/DIWSTOP, BPLxDAT — takes effect from the first hires period emitted after it lands: the write's own CCK for a Copper MOVE or DMA landing, the next for a CPU access) | convention, R0427 (ADR-0037 D3/D6) | trigger: hardware trace of a mid-line COLOR change against the beam; owner: the milestone release flow |
| **C-DN2** (HAM's held colour = the previous EMITTED colour, border and line boundaries included, never reset) | convention, R0427 (D4) | trigger: hardware pixel dump of a HAM line whose first window pixel modifies; owner: the milestone release flow |
| **C-DN3** (HOMOD with HIRES = 1, DBLPF = 1 or BPU < 5 → HAM inactive; the fall-through drops plane 6 (`code & 31`); BPU = 7 → every plane masked, CC-14's mirror) | convention, R0427 (D3/D4) | trigger: hardware result for HOMOD with HIRES or BPU 4, or for BPU = 7; owner: the milestone release flow |
| **C-DN4** (EHB half-intensity = each 4-bit component ≫ 1) | convention, R0427 (D4) | trigger: hardware measurement of an EHB colour; owner: the milestone release flow |
| **C-DN5** (a serializer with no BPL1DAT reload runs dry after 16 pixels and emits 0 — BPLEN-off with BPU ≠ 0 shows COLOR00; node00BE's vertical bar is a SPRITE fact, R0428's) | convention, R0427 (D3) | trigger: hardware capture of a BPLEN-off display with BPU ≠ 0; owner: the milestone release flow |
| **C-DN6** (reset: COLORxx, BPLCON1/2, serializers, history, hold, buffers all 0; COLOR stored masked to 12 bits; `den_units` = 80 after `am_machine_reset` by the reset's tick structure) | convention, R0427 (D1) | trigger: a source stating a non-zero reset value or a readable upper nibble; owner: the milestone release flow |
| **C-DN7** (a BPL1DAT load while serializing replaces the serializers at once, same latency) | convention, R0427 (D3) | trigger: hardware trace of a CPU-written BPL1DAT mid-word; owner: the milestone release flow |
| **C-DN8** (the Display Representation = the last completed line, double-buffered, colour + planar code per hires period — *+ sprite presence per period from R0428, ADR-0038 D5* — pointers borrowed until the next line boundary; the Exec §18.3 publication boundary = option (b), decided at R0427's Gate 2 and confirmed three times; Exec §18.3's "priority feeds machine state" sentence corrected — Francesco's to amend in that document) | decision, R0427 (D5) | trigger *(original)*: measured Core 0 per-line video cost on the Pi 4 exceeding the Platform Output line budget — remedy on the presentation side, never moving HAM out of the machine; owner: **the Platform Output ADR**. **FIRED 2026-09-06 (ADR-0047 D3, ratified): trigger AMENDED in place — busy + output below the 1.25× criterion on the reference configuration, Core 0's video cost the cause (Denise 42.7% of the busy run + the ~6% framebuffer copy); this criterion IS the line budget the original trigger named without defining. Disposition: D3 — the output copy off Core 0 or halved (DMA / 16 bpp), under its owner, the display/pacing release's ADR. Never the model side (Denise's in-window cost is Q-DN-COST, ADR-0047 D4, its own question).** |
| **C-DN9** (BPLCON1 delay unit = one lores pixel = two hires periods in both modes) | convention, R0427 (D3) | trigger: hardware trace of hires scroll; owner: the milestone release flow |
| **C-DN10** (F-DN7's fetch-to-display latency rendered as a fixed 6-period tap after the BPL1DAT landing, both resolutions — a labelled inference from node0072's 8.5/4.5 arithmetic; *R0428 Gate 0: Figure 6-9's text box says the $38 fetch is displayable at $45, 4.5 CCK later — a recorded outlier, the arithmetic and the standard DDF/DIW pairs govern, F-DS11 — the convention now stands over a corpus CONFLICT, not a silence*) | convention, R0427 (D3) | trigger: a hardware or Visual-derived trace of the first pixel against the BPL1DAT landing, OR a third primary statement placing the first pixel (R0428 Gate 2 C7 added the cheaper trigger); owner: the milestone release flow |
| **Figure 6-9 not re-opened at R0427** — **CLOSED at R0428's Gate 0**: decoded in pure Python into two viewable halves and read; it carries a text box ("Five clocks … $38 → $45") that conflicts with R0427's F-DN7/C-DN10 by 4.5 colour clocks — recorded as a Family-B outlier against node0072's worked arithmetic (R0428 record F-DS11); C-DN10 unchanged, its row gains the source | closed, R0428 | closed |
| **The hires listing's LOF = 1 arm is unreachable** (VPOSR's LOF reads 0 permanently under I-6; node02CD's VLOOP always loads $20050) | **CLOSED at R0431 — both arms reachable since R0431** (the R0427 harness's oracles are field-aware; `test_interlace_timing` group 5 exercises both) | — |
| **C-DS1** (the sprite comparator and the display-window comparator share one lores beam axis — HSTART h displays from lores position h; only a ±1 pipeline offset stays conventional; chapter 4's "add 64" / "H = 128" prose is a recorded outlier — a halved window offset on an unhalved sprite axis; the Gate 1 draft's +65 was rejected at Gate 2 on node00B1/node006F, node02D2's "* 2" comment and sprite_move.asm's bounce limits) | convention, R0428 (ADR-0038 D3) | trigger: a hardware capture aligning a sprite's left edge with the window's; owner: the milestone release flow |
| **C-DS2** (a match while a converter is still shifting reloads it) | convention, R0428 (D3) | trigger: hardware trace of a POS rewrite mid-shift; owner: the milestone release flow |
| **C-DS3** (attached pair with one channel absent: the four-bit rule with the absent channel's bits 0 — node00C6's revert sentence generalised) | convention, R0428 (D3) | trigger: hardware capture; owner: the milestone release flow |
| **C-DS4** (presence per channel = its own code ≠ 0, attach or not, recorded every period, window-independent; its window question answered by C-CX1 at R0429 — the convention itself stays live, tested by R0429's obligation 3) | model choice, R0428 (D3, D5), re-rowed R0429 | trigger: a hardware capture of an attached pair's presence under collision; owner: the milestone release flow |
| **C-DS5** (mid-line POS/CTL/DATA/DATB/BPLCON2 writes take effect at the next period) | convention, R0428 (D2) | trigger: hardware trace; owner: the milestone release flow |
| **C-DS6** (no separate sprite pipeline latency — sprite/playfield registration rests on C-DS1 + R0427's C-DN10 together) | convention, R0428 (D3) | trigger: hardware trace of a sprite's edge against a bitplane edge (tests the sum); owner: the milestone release flow |
| **C-DS7** (a sprite crossing the line's end continues into the next line's first positions — no line-end reset) | convention, R0428 (D3) | trigger: hardware capture of a sprite matched near the line's end; owner: the milestone release flow |
| **C-DS8** (ATT, PF1P/PF2P/PF2PRI read per period) | convention, R0428 (D3/D4) | trigger: hardware trace; owner: the milestone release flow |
| **C-DS9** (the HAM hold follows the playfield path's colour, not the merged colour — node008F's literal "color of the pixel immediately to the left" overridden by its own "color output circuitry" placement and Figure 4-13's "to video priority"; ADR-0037 C-DN2 annotated) | convention, R0428 (D4) | trigger: a hardware capture of a HAM line with a sprite over it; owner: the milestone release flow |
| **C-DS10** (a CTL write mid-shift stops further loads but lets the current sixteen bits finish — Figure 4-13's latch gates only the load; node00C8's "or to the screen" the recorded outlier) | convention, R0428 (D3) | trigger: hardware trace of a CTL write during a sprite's sixteen pixels; owner: the milestone release flow |
| **Release-number sweeps miss function-header comments** (R0427's and R0428's Gate 3 each found a sixth site — a block comment describing a function's inputs/outputs carries no release number; sweep for the function's name too) | lesson, R0428 | trigger: standing — every future blast-radius sweep; owner: the milestone release flow |
| **F-SP11 — CLOSED at R0429**: elements 1, 2 (R0428), 3 (R0426), 4 (BPLCON2 placements R0428; CLXCON/CLXDAT R0429) all discharged; ADR-0028 D6 and C-13 annotated | closed, R0429 | closed |
| **C-CX1** (collisions register only where the display window is open — a convention over a silence; the bit-exact planar test is GATED by the window, not replaced by a rectangle test) | convention, R0429 (ADR-0039 D3) | trigger: hardware capture of two sprites overlapping in the border; owner: the milestone release flow |
| **C-CX2** (a bit is set in the hires period the overlap occurs and readable from the next CPU access) | convention, R0429 (D3) | trigger: hardware trace; owner: the milestone release flow |
| **C-CX3** (collision/read ordering quantised to the colour clock — a CPU read sees and clears the bits as of the end of the last completed colour clock, never mid-clock; a disclosed divergence of granularity from per-pixel hardware) | convention, R0429 (D3) | trigger: a hardware trace of a CLXDAT read landing between two pixel positions of one colour clock; owner: the milestone release flow |
| **C-CX4** (reset: CLXCON = CLXDAT = 0) | convention, R0429 (D1) | trigger: a source stating otherwise; owner: the milestone release flow |
| **C-CX6** (a plane above BPU has no "bits present" for collision — R0427's masked code, C-DN3's family) | convention, R0429 (D3) | trigger: hardware capture of a collision against a plane outside BPU whose latch holds data; owner: the milestone release flow |
| **C-CX7** (attachment does not alter collision: each channel by its own bits under ENSP) | convention, R0429 (D3) | trigger: hardware capture of an attached pair against a playfield with ENSP clear; owner: the milestone release flow |
| **C-CX8** (a playfield with no enabled planes is vacuously present on its own — the per-playfield reading of the all-disabled rule, a derivation from node0026's "enabled" plus the AND) | convention, R0429 (D3) | trigger: a hardware capture with one playfield's planes enabled and the other's all disabled; owner: the milestone release flow |
| **An unprogrammed machine reads CLXDAT = $0001 from reset onward** (the reset window is OPEN — DIWSTRT = DIWSTOP = 0 gives HSTART 0…HSTOP 256, VSTART 0…VSTOP 256 — and CLXCON = 0 disables every plane, so PF1–PF2 is "continuous" during reset's own twenty colour clocks; proved by probe at Gate 2) | fact, R0429 | trigger: none — a standing fact any future whole-chipset memcmp across time must respect; owner: the milestone release flow |
| **No early-out on the continuous collision path** (the all-disabled case is a fidelity requirement; ~908 evaluations per line accepted under §7.3) — *annotated 2026-09-04 at R0433 (ADR-0042, ADR-0039 D3/D4 amended in place): the WRITE survives on every in-window period; the six-plane loop that computed a constant for the `code = 0, present = 0` operands is replaced by a closed form exact for those operands, gated or ungated — the row's intent (bit 0 set on every in-window period) holds by construction and is asserted by R0433's 4,096-combination CLXCON sweep* | fact, R0429; disposed R0433 | trigger: none — a fidelity requirement; owner: the milestone release flow |
| **C-IL1** (LACE is sampled at the field wrap only; the field in progress keeps the length it began with) | convention, R0431 (ADR-0040 D5) | trigger: a hardware trace of a mid-field BPLCON0 write shortening/lengthening the current field; owner: the milestone release flow |
| **C-IL2** (the first field after the wrap that finds LACE = 1 is LONG, LOF 0 → 1; thereafter the flop toggles at every wrap — order sourced by node004D, anchoring to the wrap conventional) | convention, R0431 (D5) | trigger: hardware evidence of the opposite first field; owner: ditto |
| **C-IL3** (at a wrap that finds LACE = 0 the flop is forced to 0, short; a long field in progress completes at 313/263) | convention, R0431 (D5) | trigger: hardware evidence; owner: ditto |
| **C-IL4** (the NTSC line flop resets to 0 — line 0 of frame 0 short, H-1's inherited convention as the flop's reset value — and runs free across every wrap on both standards; PAL never consults it) | convention, R0431 (D5) | trigger: H-1's own — a primary-source statement of the phase, or hardware evidence; owner: ditto |
| **C-IL5** (`am_timing_t.frame` counts FIELDS — one increment per wrap of either length) | naming convention, R0431 (D5), disclosed in the header | trigger: none; owner: ditto |
| **The POT counter wraps in-screen in a 263-line NTSC field** (an open input's counter takes its 256th line boundary inside the field — the NTSC extension of the PAL in-screen wrap ADR-0033 ratified; sourced, node0186 "Nothing in the system prevents the counters from overflowing (wrapping past a count of 255)") | consequence, R0431 (ADR-0040 Consequences; ADR-0033 amended in place) | trigger and owner: ADR-0033's own residual row |
| **Obligation 11 — the R0375 measurement of R0431** | **DISCHARGED 2026-09-04** — M1 capture 1: 140.444 s, 0.27× (§3d) | — |
| **C-AQ1 — `aud_tick` evaluates the four audio channels in ASCENDING order, and the order is load-bearing** (channel x's attach delivery lands in the same colour clock as channel x + 1's reload arc; R0432's quiescence mask is read per iteration; ADR-0029 D7's "free" WITHDRAWN — a reversed loop diverges on attach-linked channels and never re-converges) | convention, R0413 (unstated) / R0432 (stated; ADR-0029 D7 amended, ratified 2026-09-04) | trigger: hardware evidence about the intra-colour-clock delivery/reload order; owner: the milestone release flow |
| **The Roadmap document does not yet carry the RTF milestone the R0432/R0433 headers name** (Real-Time Fidelity Recovery, approved by Francesco 2026-09-04 in Prompt 3; `Aminds_Strategic_Roadmap_v1.4.md` — itself a proposal pending his approval — lists no RTF-1/2/3; no RTF state file exists; these releases freeze into this file's §3d as an interim) | fact, R0432/R0433 | trigger: the next Roadmap edit (v1.5) and the opening of an RTF state file — a separate act of Francesco's; owner: Francesco / the approved revision |
| **RTF-3 target measurements** (R0432 audio gate; R0433 Denise gate) | **DISCHARGED 2026-09-04, session 2: 23.531 s / 1.61×** (`attribution.md` §8.1); the remaining idle gap to the floor is 84.6 ns/CCK, of which the ungated SERIAL engine measured 88 ns/CCK alone in session 1 | — |
| **R0434 (serial gate) — target figure**: **MEASURED 2026-09-05, session 3: 22.411 s / 1.70× (BASE_GATED_R0434)** — the serial gate's own contribution on the gated machine is 8.3 ns/CCK (−4.7%), not the 88 ns/CCK the ungated session-1 projected (which did not transfer across the clock and the other gates) | DISCHARGED | — |
| **The busy machine is BELOW real time on the target** (`tests/execution/busy.c`, session 4 2026-09-05: BUSY_GATED — live display, Copper, audio, all three gates disengaged — 46.841 s, 348 ns/CCK, **0.81×**; busy/idle = 2.09×; golden-identical, deterministic) | MEASURED 2026-09-05 — the criterion's "sustained ≥ 1.25×" is **NOT met** for the busy workload with the reserve unspent (§4.5.1) | trigger: the three-way decision below |
| **The build reserve recovers the busy machine ABOVE the criterion** (session 5 2026-09-05: BUSY + `-O3 -mcpu=cortex-a72 -flto` = 29.126 s, 216 ns/CCK, **1.30×** — from 0.81×; −37.8%; golden byte-identical) | **RTF-2 ACCEPTED by Francesco 2026-09-05, with the condition below** (`attribution.md` §12) | trigger: RTF-2 opens as a build-configuration release; owner: Francesco |
| **RTF-3 closure is GATED on a Platform Output measurement** (Francesco's condition, 2026-09-05): before RTF-3 is declared closed, Platform Output — rasterisation, audio out, pacing — is measured on the target with the reserve spent; the margin above the floor is 0.30× (1.30× − 1.0×); if Platform Output erodes the machine below **1.25×**, RTF-3 closure is SUSPENDED and E1's evaluation opens. **R0436 (FROZEN) built the display-framebuffer instrument and R0438 (ADR-0046, ratified 2026-09-05) builds the audio-sink instrument**; each release's BARE-METAL BRING-UP produces one Platform Output cost — the framebuffer-path cost (R0436) and the audio-path cost (R0438) — both measured only on the board (§34.5, Francesco's), and **recorded TOGETHER** (ADR-0046 ratification condition R3), not release by release in isolation. Both are owed to the closure decision. **MEASURED 2026-09-06 (research/Platform_Output_Cost): the Platform Output CPU cost is SMALL (~6%, thermally-matched: busy none 0.49x -> +fb+audio 0.46x). The binding constraint is THERMAL THROTTLING, not output cost — the passively-cooled A72 drops from 1.23x (cool) to 0.49x (sustained load) and stays there. The earlier 0.46x-would-suspend reading was a thermal artifact. RTF-3 CANNOT be decided from a throttled board: it needs a thermally-stabilised (cooled Pi 4) R-PO run. Do NOT open E1 on the throttled numbers (it is not the primary lever; cooling is)** | open, 2026-09-06; cost measured (small), thermal throttling is the blocker | trigger: an EFFICIENT-framebuffer-fill R-PO re-measure; owner: Francesco. **MEASURED DEFINITIVELY 2026-09-06 (force_turbo=1, heatsink, cool 33-40C, no throttle): busy none=1.25x, busy+physical-output=1.17x. The frequency/thermal scares were config artifacts (the ARM was running at 600MHz, not 1.5GHz — fixed with force_turbo=1). The real Platform Output cost is ~6%, dominated by the NAIVE per-pixel free-running framebuffer fill (the hook and audio cost ~0). 1.17x < 1.25x, so strictly the condition to suspend+open-E1 is met — BUT the shortfall is the bring-up fill, not the shippable one; recommendation (research/Platform_Output_Cost/findings.md): make the framebuffer fill efficient (DMA/paced blit — the display/pacing release) and re-measure before deciding; do NOT open E1 yet (small, fill-bound; E1 rule needs a PMU profile). RTF-3 stays OPEN.** **FRANCESCO'S RULING 2026-09-06: the literal 1.25x trigger FIRED (1.17x) but is NOT applied now — a one-time RECORDED, MOTIVATED EXCEPTION (the dominant ~5.6% erosion is the naive temporary fill, not a structural deficit; the condition detects structural deficits). PRE-DECLARED re-measure rule, NO further exceptions: with the SHIPPABLE fill on the reference config (1.5GHz locked, cool), busy+output >=1.25x -> RTF-3 CLOSES, <1.25x -> E1 opens (ADR awaits the PMU profile). The busy guest stays the normative referent (realistic workload = supplementary evidence only); no margin revisitation now (at-the-line 1.24-1.25x becomes an open recorded decision, not automatic); the R0435-1.30x-vs-1.25x baseline delta must be explained before the next number; the per-engine PMU session is scheduled in PARALLEL with the fill as a hedge (does not open E1). Details: research/Platform_Output_Cost/findings.md.** **RE-MEASURE LANDED 2026-09-06 — RULE FIRES, E1 OPENS: efficient shippable fill on the reference config (force_turbo=1, heatsink, cool 43-45C, throttled=0x0; the four `none` controls FLAT at 125): none=125 (1.25x), +fbeff=117 (1.17x), +fbeff+audio=116 (1.16x). 116 < 125, not at the line -> the pre-declared rule fires cleanly: RTF-3 does NOT close, E1 evaluation OPENS. DECISIVE FINDING: the exception's premise is REFUTED — the efficient (batchable, non-volatile) fill 117 ≈ the naive (volatile per-pixel) fill 118, so the ~6% erosion is MEMORY-BANDWIDTH-bound (writing every pixel of every line to the single framebuffer each frame), NOT the temporary compiler-can't-batch-volatile artifact the exception assumed. E1 evaluation now needs the per-engine PMU profile (the E1 rule); the DMA-offload-the-blit remedy (take the copy off Core 0 — display/pacing release's space) is recorded for E1's evaluation to weigh. Details: research/Platform_Output_Cost/findings.md.** **ADR-0047 RATIFIED 2026-09-06 — the recovery order is fixed (D5): R0439 (Denise out-of-window fast path, D2) → busy re-measure → the display/pacing release (output copy off Core 0, D3) → busy+output re-measure → THIS rule, unchanged: ≥1.25× closes; at the line = Francesco's open recorded decision.** **R0439 measured 2026-09-06: NOT shipped (a ~5% regression); busy stays 1.25×; the order proceeds to D3, whose projected ~6% alone puts busy+output AT the line — the open decision is coming.** | **→ CLOSED 2026-09-09: the Platform Output measurement is R0444's target boot — busy+output 1.18×, capacity with the governor 1.17× ≥ 1.15×, overhead 0.01×, paced 1.00× (`releases/R0444_Pacing_Governor/docs/gate5_reading.md`). RTF-3 is closed against Francesco's 1.15× criterion.**
| **E1 (next-event scheduling) is HELD, not opened, and is NOT quantifiable today** (Francesco's condition, 2026-09-05): opened only if Platform Output shows the 0.30× margin insufficient; even then, its ADR waits on a per-engine PMU-per-function profiling session on the target to quantify its recovery from data, never projection; every E1 figure in the dossier is an idle-machine bound, not a busy profile. **EVALUATION OPENED 2026-09-06 by the pre-declared re-measure rule (busy+output 1.16x < 1.25x with the shippable fill — see the RTF-3 row). E1 is OPENED FOR EVALUATION, NOT DECIDED: its ADR still waits on the per-engine PMU profile, now being built (a compile-time-guarded research instrument — byte-identical model when off — measuring one engine's PMCCNTR cycles per run across aud/dsk/ser/bpl/cop/spr/den/blt on the busy guest); and E1's evaluation must weigh the DMA-offload-the-blit alternative (display/pacing release) that could recover the headroom without a scheduling change. **PMU PROFILE LANDED 2026-09-06 (research/Platform_Output_Cost/pmu_profile.md, capture 08-*.log; 1.49-1.50 GHz on every run, throttled=0x0, instrument 9.000 cyc/call subtracted): net cost per engine on the busy guest, as % of the uninstrumented run — den 141 cyc/CCK = 94 ns/CCK = ~42%; aud 8%; bpl 6%; cia 1.8%; cop 1.3%; spr 0.03%; dsk/ser/blt below resolution (≲1 cycle — their quiescence gates already do E1's job); nine engines ≈ 59% of the run. E1 must recover ≥7.2% (1.16x→1.25x). The profile is TOTAL cost, not idle share: E1's bound per engine = cost × idle-CCK fraction on the busy guest, which is host-derivable deterministically (no target session) — that count is the next step, then E1's ADR from (profile × fractions). If Denise's active-CCK cost dominates, the lever is den_tick's per-CCK cost (C-DN8's territory) and/or DMA output offload, not scheduling — E1's evaluation decides that from the count, not by assumption** **UPDATE 2026-09-07: the DMA output offload IS R0440, and it MEASURED as a regression (+fb 115 < the direct draw's 117) — the copy through DRAM-backed staging costs more than it saves. So of ADR-0047's presentation-side options only 16-bpp (RGB565: halve the framebuffer bytes on the direct draw, attacking the bandwidth directly) remains untried; it is Q-DN-COST's first lever, before the model side (den_tick per-CCK cost).** | evaluation OPEN, 2026-09-06; PMU session 1 in hand, **session 2 (per-class) image built and handed off** | trigger: **the session-2 capture** — the instrument now tags every call with its CCK class (den vclosed/border/window, aud by active channels, bpl idle/open-outDDF/inDDF, cop dmaoff/wait/active, cia noE/E), so ONE boot yields idle fractions AND per-class costs and prints the E1 BOUND with a pre-declared reading rule (A ≥ 7.2% → E1 as scheduler; A < 7.2% ≤ C → E1 must batch Denise's border; C < 7.2% → E1 is NOT the lever, Denise per-CCK cost / DMA offload are) — pmu_profile.md §Session 2; shipped kernel byte-identical for the third rebuild (d1d4834c…); **test-layer deviation recorded: check_denise_structure.sh (6) now counts bpl_vertical_open callers over model code only (research `#ifdef` blocks excluded), the V8=/V7 single-spelling invariant kept file-wide**. **SESSION 2 LANDED 2026-09-06 — RULE APPLIED, BUCKET 2 (A < 7.2% ≤ C): against the real run, strictly-idle A = 6.01% (den:vclosed 3.75, cop:wait 1.03, bpl:open-outDDF 0.91, bpl:idle 0.20, cia:noE 0.12), Denise border B = 5.23%, C = 11.25%. A perfect scheduler recovers less than the 7.2% gap: E1 AS A SCHEDULER CANNOT CLOSE IT, from data. Denise = 42.6% of the run (window 33.7% at 194 cyc/CCK; border 5.2% at 74; vclosed 3.75% at 70 — 70 cycles per CCK with nothing visible to do). dsk/ser/blt already ≲1 cycle: RTF-3's gates already harvested most of what scheduling would. (A direction error in the pre-declared ×0.935 correction is declared and fixed in pmu_profile.md; the bucket is the same either way.) NEXT: ADR-0047 — E1 evaluated and NOT adopted as a scheduler; recovery proposed from the data: Denise blanking gate + border sweep (≤ 9%), DMA output offload (≈6%, model untouched), Denise in-window per-CCK cost (33.7%, C-DN8's territory).** **ADR-0047 DRAFTED 2026-09-06 (docs/adr/0047-e1-evaluated-denise-side-recovery.md): D1 E1 evaluated and NOT adopted (≈0% under E1's own whole-clock definition — aud:1ch on 99.997% of CCK; 6.01% = 1.82 s under the generous per-engine reading, against 2.36 s needed); D2 Denise out-of-window fast path = ADR-0042's gate extended to steps 4/5/5c, predicate hoisted, loop and single store/hold sites kept, equivalence traced by the reviewer with no divergence, bound ≤9%, projection ~5.5% (D2 alone 1.22× with output — below the line; D2+D3 ≈1.32×) → R0439; D3 output copy off Core 0 or halved (display release; C-DN8's disposition under its Platform Output owner, trigger text amended in place at ratification); D4 = Q-DN-COST (Denise in-window 33.7%) with its own trigger, opened only if D2+D3 leave busy+output <1.25×; D5 rule and order unchanged. Two blind Opus Gate 2 reviews: attempt 1 FAIL (3B/8C/8m — a false collision lemma, an unacknowledged reversal of ADR-0042 alt (G), C-DN8 read truncated), all applied; attempt 2 PASS WITH CONDITIONS (19/19 resolved, 0B/5C/6m, all applied; no third review needed). **RATIFIED by Francesco 2026-09-06** with four notes (R1 D1 acknowledged; R2 attempt-2 C-2 reclassified BLOCKING under §6.4's letter — a fabricated citation is blocking wherever found; R3 C-DN8 fired under its presentation-side owner, trigger amended in place, the amended trigger IS the line budget; R4 D5 approved, the at-the-line case his open decision). **R0439 authorised and OPENED 2026-09-06.**** | **E1 CLOSED — evaluated, not adopted (ADR-0047 D1)**; reopening trigger only: D2 and D3 measured, Q-DN-COST evaluated, busy+output still <1.25× — **D2 measured 2026-09-06 at R0439: no recovery (a regression), not shipped; one of the three conditions is now met** | owner: Francesco |
| **F-OW9 — R0439's fast-path predicate is conservative: `den_pf_quiet` is NOT required for the equivalence of Denise's steps 4, 5b and 5c** (step 4's else branch, `den_sprites`' quiet return and `den_collide`'s window return are independent of it; steps 1-3 keep running under ADR-0042 D3's own guard). Implemented AS RATIFIED (ADR-0047 D2 carries the flag) — conservative in the safe direction; "drop it" is not a mutation any golden can catch. R0439 Gate 0 F-OW9; ADR-0042 D3' | recorded 2026-09-06; **MOOT the same day — R0439 not shipped** (the fast path itself regressed the run; widening its predicate is pointless) | trigger: none — retained only as a fact about the predicate for Q-DN-COST's design; owner: Q-DN-COST |
| **C-PO-DMA1 (R0440, ADR-0048 D2 — ratified 2026-09-07):** the DMA line copy requires `ENABLE.PAGE` = 0 and both the staging block and the granted framebuffer below 0x4000_0000 (the full channels are 30-bit engines addressing RAM through the 1 GB legacy window; `ARM_TO_VC_BUS` masks with 0x3FFFFFFF and would alias, not fault, above it); checked at init, fallback to the direct draw otherwise, both bus addresses printed. A dependency on firmware and `config.txt`, outside the release's control | convention, 2026-09-07 | trigger: a firmware/`config.txt` change that grants a framebuffer above 1 GB, or a Pi model whose grant does — the sink demotes itself silently to the direct draw and the R-PO comparison is void until re-run; owner: the Platform Output ADR (ADR-0048) |
| **C-AO-R1 (R0447, 2026-09-09 — RATIFIED by Francesco 2026-09-10, "ratifica di C-AO-R1"):** Pi 4 analogue audio output = **487 PWM levels per channel (8.93 bits) at 55,441 samples/s per channel, PWM clock 27 MHz (54 MHz / 2, DIVI 2, range 487)**, replacing R0438's 1,024 levels at 26,367/s. Reason: the output rate must equal the model's tap (ADR-0046 D2, 55,420/s) so every produced sample is played — a fidelity requirement; the 974-level form at the undivided 54 MHz was tried first and the board does not run the PWM at that clock (boot 1: 38 pairs/s). Resolution loss vs R0438 1.07 bits; Paula's own samples are 8-bit × 6-bit volume. Companion rules shipped with it: the elastic actuator is a slowly-varying resample ratio (±2 %, linear interpolation), never a drop/duplicate; under polled delivery every core wait feeds the FIFO (throttle wait, mailbox wait) | convention, R0447 (ratified) | trigger: a board/firmware whose PWM runs at the undivided clock (then the 974-level form returns); owner: R0447 / the Platform Output register |
| **Polled audio delivery: any core-blocking wait longer than the PWM FIFO's 144 µs (16 words = 8 pairs at 55,441/s) is an audible gap (R0447 boots 2, 6, 10):** the throttle wait (boot 2), a polled UART line (~3 ms, boot 6) and the flip's mailbox round-trip (up to 1,846 µs, boot 10) each crackled until the drain ran inside them. Shipped rule: no UART while audio is live; the drain runs in every wait the HAL owns. Not covered: a wait the HAL does not own (a firmware call that blocks longer, an interrupt-heavy stage, a future input/storage driver's own waits), and the CPU cost of polling in every wait | residual, 2026-09-09 | trigger: the first stage or driver that adds a core wait (Historical Boot's Kickstart-era display/input/storage work qualifies), or Francesco hearing a crackle on a clean-counter run, or `fifo_empty_drains` > 0 on any paced run; owner: a Platform Output follow-up release with its own ADR — DMA (DREQ-paced) delivery from the ring to the PWM FIFO, the durable form that frees the core entirely. GAPO (PWM_STA bits 4/5) is NOT the instrument — it read set on the clean run too; `fifo_empty_drains` is |
| **R0447 ERRATUM, post-ship (found 2026-09-10 by R0448):** the last R0447 commit defined `audio_drain_cb` inside the R-PO stage's `#ifndef AM_ENGINE_PROFILE` block and referenced it from the R0438 stage (the mailbox wait hook), so **the ENGINE-PROFILE cross build of main did not compile from R0447's merge `5cfe4763` until R0448** — R0447's Gate 4 built only the default configuration for its last two images. The shipped default image was unaffected. Fixed by R0448 (the definition moved before the block). Standing rule from it: every cross-build Gate 4 builds BOTH configurations | erratum, 2026-09-10 (fixed) | (closed) owner: R0448 |
| **`src/hal/rpi4/freestanding.c:113` — four `-Wstringop-overflow=` warnings ("writing 1 byte into a region of size 0") on every cross build, both configurations:** the freestanding `snprintf`'s `emit()` store, flagged at four inlined call sites; warnings not errors in the cross build (no `-Werror` there), present since the function was written and now the ONLY warnings the cross builds print (R0448 removed the other). Not analysed: whether GCC is reasoning about a zero-size destination at a `snprintf(NULL, 0, …)`-style length probe (a false positive the guard already excludes) or about a real call site | finding, 2026-09-10 | trigger: the next housekeeping release, or a Gate 4 that wants a warning-free cross build; owner: housekeeping (read the four call sites first; §7.2 — no suppression pragma without the reason written) |
| **`verify` does not compile under `CMAKE_BUILD_TYPE=Release` (found 2026-09-09 while verifying merged main after R0447):** `tests/machine/test_serial_quiescence.c:1330` (R0434) trips `-Werror=format-truncation` at optimisation (`snprintf(trimmed, 512, "%s", line)` with a 1,024-byte `line`); the file is untouched since R0434, so the repository's `verify` has only ever been run in the default (unoptimised) configuration, where the warning does not fire. Every Gate 4 timing measurement builds the model in Release separately, so no measurement is affected; only the test binary fails to compile. A latent hygiene defect, not a regression | **RESOLVED 2026-09-10 by R0448** (`trimmed[1024]`; the Release-configuration `verify` ran green for the first time) | (closed) |
| **Linker diagnostic on the default Pi 4 image: "aminds_rpi4_boot.elf has a LOAD segment with RWX permissions" (first seen 2026-09-09 on R0447's image; reported by the R0446 Gate 4 re-run):** a property of image SIZE, not of any release's code — when `.rodata` ends within the page before `0x100000`, `.bss` starts on the 64 KiB boundary and gets its own RW `PT_LOAD`; when it does not, `ld` merges the segments into one RWX and prints the note (`gate4_amendment_a1_result.md` §4, read from `readelf -lW` and `link.ld`). The target loads the flat `objcopy` image, `.bss` is `NOLOAD`, `mmu.c` sets the attributes; no correctness effect, no size budget exists. Present on both R0446 arm images | **RESOLVED 2026-09-10 by R0448** (`PHDRS`: text R X / rodata R / data RW; the flat image byte-identical, sha 44c24df8; the note gone in both configurations) | (closed) |
| **R0439's measured lesson for Q-DN-COST (ADR-0047 D4):** Denise's out-of-window cost (70/74 cycles/CCK) is mostly KEPT per-period work — three representation stores, the bound test, the HAM hold, the four-iteration loop — not the compare/sprite/collision steps a per-CCK guard can skip (5-7 cycles/CCK, measured); and any added predicate/branch inside the per-period loop taxes the in-window periods (+24 cycles/CCK measured) more than the skip saves. A real reduction needs the collapsed loop (ADR-0042 alternative (G), ADR-0047 A8): one fill per colour clock outside the window — a structural trade with checks (8)/(11) and C-DS9's guard that only Q-DN-COST's own ADR may propose, with a per-period cost model measured FIRST (the per-class PMU instrument, plus a non-uniform-bitmap guest — the busy-guest row above) | finding, 2026-09-06 | trigger: Q-DN-COST's evaluation (ADR-0047 D4's trigger: D2 and D3 measured and busy+output still <1.25× on the reference configuration, or at the line pending Francesco's margin decision); owner: Francesco (the ADR) |
| **§4.5.1 recovery ladder (ADR-0049 D7) — recorded, NOT opened:** if Lever A (16-bpp, R0441) and Lever B (Q-DN-COST, den_tick) together leave busy+output below 1.25× and the margin is not Francesco's to accept, the remaining levers are all §4.5.1 decisions — revise the 1.25× criterion; give up strict real-time; `arm_freq` > 1.5 GHz (margin at the cost of §30.11 reproducibility and thermals); a faster reference board (Roadmap §12). Legible as a ladder, opened by nobody now | recorded 2026-09-07 | trigger: A and B measured and busy+output still short of 1.25× with no acceptable margin; owner: Francesco (§4.5.1) |
| **Multicore performance research (Francesco's 31-section prompt, 2026-09-08) — EVALUATED, ON HOLD, NOT opened:** the session's assessment (given in conversation, not yet a record): the prompt's discipline is sound; five amendments proposed before launch — (1) the research host is a QEMU VM on Apple Silicon (4 vCPU, `systemd-detect-virt`=qemu), so cross-core sync costs are the hypervisor's, label `MEASURED ON QEMU/M1`; (2) the PMU profile already shows the model is a per-CCK lockstep (~140 ns quantum) → dependency density maximal by construction, so CCK-granularity coarse/pipeline/fine-grained strategies are expected dead and the real question is TRANSFORMABLE (Denise deferred per line with a CCK-stamped register log) vs single-core; (3) the scope excludes Platform Output, which is the one embarrassingly-parallel, determinism-free multicore candidate (line conversion on Core 1 — NOT R0440's DMA) — promote it to a separately-decided first-class finding; (4) bare-metal multicore ENABLEMENT (waking cores 1-3, per-core MMU/stack/barriers) is an HAL bring-up release whose cost must sit in the target-viability criterion; (5) two phases with a checkpoint after the dependency analysis; plus: rename its "Gate 1-6" to adoption criteria, place it under `research/Multicore/`, reuse `am68k_timed_check` + `busy68k.golden` as workload and determinism oracle. **Francesco did not confirm; he is considering the hypothesis.** | on hold, 2026-09-08 | trigger: Francesco's decision to launch (with or without the amendments); owner: Francesco |
| **Host function-profile — the compute hotspot is COLLISION DETECTION (research/Host_Function_Profile/findings.md, 2026-09-08):** gprof on the busy guests located the compute cost at function granularity, independently corroborating the target PMU. Headline (corrected after a first distorted -fno-inline read was retracted): with `noinline` on only the 5 Denise functions, **`den_collide` self-time is ~47% (uniform busy) / ~50% (busy_real) of the ENTIRE model run** — cross-checked (den_collide + am_chipset_tick == the fully-inlined am_chipset_tick 68.8%/70.7%), so real self-time. It is NOT strongly workload-sensitive between these guests (the retracted 3.4%→9.8% delta was a call-overhead artefact). The CPU interpreter is ~1.5%; the "40%" the PMU left unattributed is diffuse bus/timing/memory machinery with no hotspot. **So the single concentrated compute opportunity in the whole model is `den_collide`** — per-period collision computed for every pixel unconditionally, even though CLXDAT is rarely read. Not a free win (collisions accumulate continuously on real HW → skipping needs frame-lookahead the model lacks; a fidelity tradeoff), but a future Denise lever now has a precise target: the collision path, not the colour/serialiser path. **CORRECTED 2026-09-08 (R0443): the ~50% was a PROFILING ARTIFACT** — the -pg/-fno-inline builds inflated den_collide via the call+mcount overhead of its 135M+ per-period calls. In the shipped -O3 -flto build den_collide is inlined and the compiler already optimizes the branchy loop, so the collision LUT (R0443, exact) wins ~18% only on REAL bitmap content (busy_real) and ~0 (a ~1% regression) on the uniform busy guest. Do NOT cite ~50% as the shipped collision cost | finding, 2026-09-08 (corrected) | trigger: R0443 disposition (Francesco's); the target session confirms the A72 magnitude; owner: Q-DN-COST / the Research activity |
| **PGO / code-layout — EVALUATED, NEGATIVE, closed (research/PGO_Layout/findings.md, 2026-09-08):** PGO on top of the shipped `-O3 -flto` does NOT speed up the model — MEASURED ON QEMU/M1, three Release builds (baseline / profile-generate / profile-use trained AND tested on the same busy guest = PGO's ideal case): baseline best 4.96 s / median ~5.04 s vs PGO 5.26 s (noiseless) → PGO ~4-6% SLOWER. GCC's static -O3 -flto dispatch layout already matches/beats the profile. Even ideal training gave no gain → not a lever; **do not spend a target boot on it.** Side finding: the model is bit-identical across -O3/LTO/instrumented/PGO and every run (determinism robust to compiler transforms) | evaluated, closed 2026-09-08 | reopening trigger: a concrete A72-specific reason to expect a PGO win (the host result is formally TO VERIFY, but does not clear the target-boot bar on its own); owner: the Research activity |
| **Dirty-line skipping — RESERVED, NOT opened (Francesco 2026-09-08):** redraw only the display lines whose 12-bit content changed since the last frame, cutting the pixel COUNT. **CAVEAT (Francesco's ruling): it OVERFITS the busy guest** — the static playfield gives an apparent gain that will NOT hold on real software; if ever opened, its number against the 1.15x criterion must be read with that caveat. (Earlier note said "opens per ADR-0050 D5"; SUPERSEDED — Francesco reserves it.) | reserved 2026-09-08 | trigger: **Historical Boot, or real software measured below 1.15x** — not before; owner: the Platform Output track |
| **Governor elastic controller crosses the ring's SPSC boundary (R0444 Gate 3):** the elastic controller's fill-RAISING branch advances the ring producer index (`head`) from the governor context. SAFE today — the whole governor (producer tap, controller, drain) runs in the single Core-0 pacing loop — but it crosses the ring's documented single-producer/single-consumer boundary. Flagged in-code | finding, 2026-09-08 | trigger: the multicore path (currently HOLD) opening — then this move must relocate to the producer context, alongside the N4 board-agnostic governor separation; owner: the future multicore / N4 refactor |
| **Pacing worst-case per-field budget (R0444 / ADR-0052 D5, Gate 2 C3):** the acceptance "capacity ≥ 1.15×" is an AVERAGE-headroom condition; it does NOT prove every field fits its ~20 ms real-time budget under worst-case load (a late field → audio underrun or a dropped/repeated video field). The uniform busy guest cannot exercise worst case, so the pacing target session characterises the average only | residual, 2026-09-08 | trigger: real software / Historical Boot exhibiting field-miss or underrun under load; owner: the Platform Output track |
| **Elastic audio gain undersized (R0444 D4(d), target 2026-09-09):** ADR-0052 D3's controller corrects one sample per field; the measured PWM/Paula rate mismatch is ~5.2 % ≈ 27 samples per field (R0438 stage: 82,397 produced / 78,303 drained in ~3 s), so in paced mode the ring saturates (`final_fill = 4095`) and the ring's drop-on-overrun discards ~5 % of samples continuously — periodic audible artefacts expected (no listening report yet). Pacing itself is proven (1.00×); this is the audio RATE match, pre-declared by D3 as "tuned as the D4(d) VERIFY". The counters (`elastic_drops/dups`, `dropped`) are reset only at init and printed once, so the paced run's own figures cannot be read from the capture | finding, 2026-09-09 | trigger: **R0447 OPENED (2026-09-09): the PWM rate matched to the tap** (DIVI 1 / range 974 = 55,441 pairs/s; the Gate 0 found the mismatch is 2.10×, not 5 % — the elastic gain is adequate once the rate matches), counters reset and printed per run; verified by the R0447 boot (drain rate, the paced run's own ring_dropped ≈ 0 / final_fill ≈ 2048) and Francesco's listening; owner: R0447 — **RESOLVED 2026-09-09 (R0447 SHIPPED, boot 10):** rate matched (DIVI 2 / 487), the actuator a resample ratio, the delivery cadence fixed in every core wait; ring_dropped 0, underruns 0, final_fill 1,918, clean by ear |
| **Q-DN-COST — OPENED AS RESEARCH 2026-09-09 (Francesco: "apri una release di ricerca per aggredire ed abbattere il costo di Denise"; SUPERSEDES the 2026-09-08 reservation and, for Denise's scope only, the multicore HOLD — multicore is evaluated *within* this research).** `research/Denise_Cost/charter.md` + `findings.md`. Roadmap §6 research: no Gates, NO code on main (scratch branches, discardable); a surviving strategy becomes a candidate ADR for Francesco. Hard constraints pre-declared: **determinism** (bit-identical at every CCK regardless of cores/order/run — the frozen goldens, the denise_state_* per-clock goldens, the published-contract record and the cross-instance memcmp are the oracle; no tolerances) and **the Manifest** (§7.3 fidelity first — every Denise convention stays; §7.2; §6.3 by ADR; §4.5.1 = 1.15×; ADR-0016 C10). **First measurement (host gprof, `noipa`, busy + busy_real):** Denise's cost is concentrated in **`den_tick`'s own per-CCK body (~27% of the run)** — serialiser/priority/hold/emit — not the callees (colour ~6%, sprites ~5%, collision ~0 shipped); largely content-independent (busy 25.8% vs busy_real 27.4%); Denise total ≈43% ≈ the A72's ~40%. Strategies to evaluate: S1 single-core exact reduction of den_tick's body (batch the 4 periods, hoist per-line invariants, a per-LINE idle mode — R0439's per-CCK form regressed); S2 deferred per-line Denise from a CCK-stamped event log (the crux: CPU-readable mid-line state, CLXDAT, forces an exact horizon); S3 = S2 on a helper core (only if S2 works single-core; SMP bring-up + SPSC/N4 residuals + Amdahl counted). Method lesson recorded: gprof + `noinline` misattributes (IPA clones) — use `noipa`. **CYCLE 1 DONE 2026-09-09 (findings §5-§8):** S1 (shift-register batch) and S1b (den_colour path hoist) both EXACT on every oracle but small — ~1.7% / ~1.3% at -O3 -flto (scratch branches `research/denise-s1-batch`, `research/denise-s1b-colour`; ~3% combined, shippable as housekeeping if wanted). Differential probes (A skip sprites ~6%, B skip emit stores ~4.5%; probe C's −13% was INFLATED by constant-folding — method caveat recorded: remove an opaque call or a store, never force a condition). Revised map: den_tick's ~27% is DIFFUSE per-period overhead, no single hot sub-part. **Conclusion: single-core micro-restructuring is exhausted at ~1-2%/lever; the headroom is STRUCTURAL — S2 deferred per-line Denise (admissible: event log + CLXDAT-bounded horizon, §3), then S3 = S2 on a helper core. Cycle 2 = prototype S2.** Checkpoint reported to Francesco before the S2 investment. **Francesco's disposition 2026-09-09: S1+S1b SHIPPED as the housekeeping release R0445 / ADR-0053 (RATIFIED; merged eb883876; shipped form −4.3% busy_real, −2.7% busy on the host; the A72 kept/reverted reading pending under D4's two-arm rule); S2 (est. ~1.35-1.58×, 5-8 sessions, single-core) and S3 (S2 on a helper core, est. ~1.7-2.0×, +3-5 sessions, SMP bring-up; no HW lock-in if the HAL contract is kept, S2 stays the always-available baseline) explained to him with effort/target estimates — cycle 2 (S2 spike) NOT yet approved.** **CYCLE 2 DONE 2026-09-09 (Francesco: "ok procedi con S2") — the S2 spike on scratch branch `research/denise-s2-defer` (from main 3e5f10c5; NOT merged; findings §9–§10, `report.md`).** Deferred Denise built in its cheapest exact form: den_tick appended to a pending run and replayed at input writes (all through custom_write), landings (LOGGED per line, 64 entries), a CLXDAT read, the line boundary — no event log, no shadow registers; exact on a new oracle (`tools/denise_trace.c`: every published line hashed + CLXDAT/state every 997 steps; IDENTICAL OFF vs ON on busy_real/busy/rulez, 176,675 lines each). **(a) Reorder alone (mean run 209 clocks, 92 % whole lines): −1.4 % / −2.3 % SLOWER → the dispatch/locality half of the structural hypothesis is REFUTED; the per-period body costs what it costs wherever it runs.** **(b) The QUIET RUN (one predicate per run, both quiescence flags set, no landing inside → the run's 4·n periods emitted as one loop; the per-LINE form of R0439's idle path, no per-period predicate): busy_real +7.0 % (7.55×→8.12×), busy +8.1 %, rulez (no display) +43 % — exact, every ON run below every OFF run; covers 36.8 % / 41.9 % / 100 % of clocks (≈ the A72's vclosed+border 9.5 %).** An idle Denise costs ~43 % of a display-less run today. The window's ~31 % (A72) is the structural residue and does NOT yield to reordering. **RECOMMENDATION (report.md, one): bring S2′ = deferred Denise + quiet run to a candidate ADR after the A72 arm confirms the sign; projected busy+output 1.18× → ~1.26× (ESTIMATED = 1.18 × 1.07; A72 TO VERIFY). The ADR must decide (i) the observation contract of a deferred Denise (CLXDAT + published line are flush points → a program sees today's values; the trace oracle becomes a golden-backed test; the per-clock denise_state goldens need a sync hook or a flush-point reading), (ii) the single-site invariants the prototype breaks (checks 3/6/8/11/12 — restore by shared window/emit helpers, ADR-0053's discipline, or re-decide), (iii) bounds (+840 B am_chipset_t = the load log). ~2–3 sessions. S2″ (register-resident kernel rewrite) and S3 (helper core): INSUFFICIENT EVIDENCE, deferred with triggers.** | research — cycle 2 done, S2′ CANDIDATE awaiting the A72 arm + Francesco's decision on the ADR, 2026-09-09 |
| **S2′ A72 reading — DONE 2026-09-09, GATE 3 OPENS:** `kernel8-S2-base.img` (main 3e5f10c5) vs `kernel8-S2-spike.img` (research c5449e66), both busy_real, ordinary boots, valid (none flat 126 ×6 / 135 ×6, throttled 0x0, identical steps/cck). Median of the six `none` wall_ms **30,071.0 → 28,023.5 ms = 6.81 % faster** against the pre-declared ≤ 96.5 % (≥ 3.5 %) bar; integer none 126 → 135 (+9 units vs ≥ 5). Side readings: busy+output (`+lut+audio`) 119 → **128** on the representative guest; the display-less timed guest 1.98× → 3.45×. The quiet run transfers to the A72 at the host's magnitude (host +7.0 %). Captures `releases/R0446_Denise_Deferred_Quiet_Run/tests/target/01-…S2-base.log`, `02-…S2-spike.log` | resolved, 2026-09-09 | owner: R0446 Gate 3 (Opus, `docs/gate3_brief.md`) |
| **ADR-0054 Amendment A1 (R0446, D3 — the run emit as a second named emit site; checks 8/11/17 re-decided) — PROPOSED 2026-09-09, Gate 2 PASS WITH CONDITIONS 2026-09-10 (all applied), RATIFIED by Francesco 2026-09-10 ("Ratifico")** together with the one-time disposition of D5's +5 % host floor (read +4.77 %; re-based to "within noise of the prototype's same-run reading"). Recorded here because an amendment that re-decides two structural checks is invisible from an unchanged ADR count | amendment, 2026-09-10 (ratified; SHIPPED — every oracle exact, second A72 reading 5.19 %) | (closed) owner: R0446 |
| **R0446 — two pre-declared target readings PENDING (ADR-0054 D5, PROPOSED, 2026-09-09):** (1) BEFORE Gate 3 — **DONE 2026-09-09: 6.81 % faster (median wall_ms 30,071.0 → 28,023.5), PASSED, Gate 3 open** — the S2 spike vs its base, model-only busy_real speed: Gate 3 opens iff the spike reads ≥ +3.5 % over the base (half the host's whole-run +7.0 %; the number is Francesco's at ratification and may not move after the reading); below → R0446 WITHDRAWN as R0439 was (no code on the release branch; research conclusion updated). (2) AFTER Gate 4, before ship — the same statistic on two images from the `--no-ff` merge commit and its first parent; otherwise reverted under the pre-declared branch. Instrument per ADR-0054 D5 (Gate 2 attempts 2–3: NON-profile arms, the median `wall_ms` of six `none` runs — no instrumentation asymmetry, no integer quantisation) | **RESOLVED 2026-09-10 — both readings passed (6.81 %, then 5.19 % on the shipped form); R0446 SHIPPED** | (closed) — was: trigger: the next target session (with the R0445 arms; after tonight's R0444 pacing boot); owner: Francesco's boot / R0446 Gate 5; outcome → ADR-0054, the state file, report.md. **(2) READY 2026-09-10: `kernel8-R0446-base.img` (d5e28095) then `kernel8-R0446-spike.img` (5f059e84), handoff §4** |
| **R0445 A72 reading — DONE 2026-09-09, KEPT:** the two arms (`kernel8-E-base-arm.img` 1826cc62 vs `kernel8-E-r0445-arm.img` eb883876, both profile + busy_real, valid, throttled 0x0) read `den:window` **204.209 → 182.177 net cyc/CCK = −10.8 %** against the pre-declared ≤ −7 % bar; `chip:all` 277.06 → 264.03 (−4.7 %), the cal-run ratio 111 → 114 (+2.7 % whole machine), den:border −3.1 %, vclosed −1.5 %; the base arm reproduced Boot 3 to 0.07 % (204.347 → 204.209). Captures `releases/R0445_Denise_Pipeline_Hoists/tests/target/04-…`, `05-…`. The hoists transfer to the A72 (unlike R0439's per-period branch) | resolved, 2026-09-09 | owner: closed |
| **Lever B (Q-DN-COST) pre-code prerequisite (ADR-0049 D6):** a REPRESENTATIVE busy guest — real bitplane data across a full frame (BPL1MOD −40 or a per-frame BPL1PT reload, so the playfield is NON-uniform; the current guest's BPL1MOD 0 leaves it uniform from the fifth open line, F-2) — with its own committed golden, authored in PARALLEL during R0441's Gate 3 and NOT gating it. Q-DN-COST's `den_tick` in-window cost is re-measured on this guest (the current 194 cyc/CCK understates a real bitmap — Denise's colour shortcut is active on a uniform playfield); **Lever B stays CLOSED TO CODE until that number exists** | recorded 2026-09-07 | trigger: R0441 reaches Gate 3 (author the guest); then D5's ~1.20× outcome opens B's ADR against the new number; owner: the Research activity / Q-DN-COST's owner |
| **Busy-guest representativeness (R0439 Gate 3, F-2):** with BPL1MOD 0 the frozen busy guest never rewinds its bitplane pointer, so from the fifth open line its fetches read zeroed chip RAM — the displayed playfield is UNIFORM (COLOR00, code 0) for ~250 of its 256 open lines and Denise's colour shortcut (`den_pf_quiet`) is active for most in-window periods (measured on the (ix) reconstruction: the flag is 1 between landings). The bitplane DMA traffic and `den_load` firing are real every line; the PIXEL work is not. Every busy figure (R0435 1.30×, R-PO 1.25×/1.16×, the per-class `den:window` 194 cyc/CCK) is the figure of this behaviour — a real bitmap display costs MORE in the window. `busy.c`'s comment carries a dated erratum; the binary, the golden and the referent are unchanged (the criterion's referent is fixed by Francesco's ruling) | finding, 2026-09-06 | trigger: any decision resting on the in-window per-CCK cost — **Q-DN-COST's evaluation first re-measures `den:window` with a non-uniform bitmap** (a second, non-normative guest with BPL1MOD −40 or a per-frame BPL1PT reload, supplementary evidence per the ruling); owner: the Research activity / Q-DN-COST's owner |
| **Serial quiescence gate — R0434 FROZEN 2026-09-04 (ADR-0043)** (A3): on the target the ungated `ser_tick` costs 11.8 s / 88 ns/CCK of the gated machine's 23.5 s — the largest remaining idle item by far (the host proxy had it at 2%) | finding, session 1/2 | trigger: RTF-3's third release (its Gate 0 inherits F-AQ6's shape: `ser_tx` idle iff `ser_dat == 0` and TSR idle; `ser_rx` cannot be gated to zero — the start-edge sampling needs the previous RXD level every clock — but can be gated to "level unchanged and counter zero"); owner: the milestone release flow |
| **A busy-machine frozen guest is missing**: every target figure is the idle R0362 guest's; the criterion's "sustained" and Platform Output's budget need a second R0362-class program that opens a display, runs the Copper and plays sound | finding, session 2 | trigger: a Research activity to write and freeze it (its own golden, as R0362/R0375); owner: the Research / Francesco |
| **The build reserve's session-1 no-boot was a HANDLING ERROR** (sessions 2 and 3: every reserve image — `-O2/-O3`, `-mcpu`, `-mstrict-align`, `-flto`, and the plain `-O3`/`-O3 -mcpu`/LTO images on the gated engine — boots and runs; session 1's four silent captures are refuted twice over) | closed, session 3 2026-09-05 | — |
| **The core boosts to 1.5 GHz and is NOT throttled** (session 3: cycles/wall = 1.502 GHz on the gated guest; the mailbox reports the 600 MHz idle set-point and throttled = 0 at start and end) — the sessions 1–2 "≈ 1.0 GHz lever" is **REFUTED**: no free clock lever exists | closed, session 3 2026-09-05 | — |
| **Cost class: INSTRUCTION-BOUND** (session 3: IPC 2.16, branch mispred 0.83%, L1D/L1I/L2 and TLB refills ~0) — the memory-bound prior refuted; the build reserve is the ranked lever (−16% `-O3` to −24% `-O3 -mcpu -flto`), the hot/cold struct split dropped | closed, session 3 2026-09-05 | trigger for RTF-2: Francesco's decision to spend the one-shot reserve; owner: Francesco |
| **The PMU instrument's event counters are 32-bit and wrapped** (only the 64-bit cycle count is valid from sessions 1 and 2 — session 2 re-ran session 1's PMU images by mistake) | instrument defect, repaired (overflow counted via `PMOVSCLR_EL0`), the repaired images unrun | trigger: session 3; owner: the Research |
| **Blast-radius sweeps: three false-positive families are named** (the CPU/dispatch "collision", 168 hits; ADR-0026's DMA-slot "collision", 3; the CPU addressing-mode "side effect", the bulk of the widened command's 872) and the standing rule "every function whose body a release edits has its own header comment re-read" — R0427/R0428/R0429's Gate 3 each found a function-header site no release-number grep reaches | lesson, R0429 | trigger: standing — every future blast-radius sweep; owner: the milestone release flow |
| **SRC-3** (SPRxCTL bit 3: ch.4 prints "6-3 make zero", Appendix A prints "06-04 X" with NO bit-3 row) | recorded, not modelled — the raw word is stored, R0412 | trigger: any release that consumes bit 3; owner: the milestone release flow |
| **Sprite stored-not-consumed state** (`spr_armed`, HSTART, ATT, SPRxDATA/DATB contents — write semantics live, video meaning absent; the LACE/I-6 precedent) | stored at R0412 | trigger: the Denise-phase serializer release consumes them; owner: the milestone release flow |
| **Sprite trace gap** (no bus-trace representation; steal_wait cannot carry it — sprites never contend with the CPU) | deferred at R0412 (ADR-0028 C-15) | trigger: the blitter release needs "was the odd slot REQUESTED" (node012B's open-slot rule) and owns the request-scalar decision; owner: the blitter release |
| **F-SP11 Denise deferrals, with their internal partial order** (serializer/merge FIRST — sprite parallel-to-serial + comparator consume spr_armed/HSTART; then priority (fixed + PF2PRI) and collisions (CLXCON/CLXDAT), each consuming both serializers' per-pixel presence, mutually independent; colors/ATT-interpretation with the serializer; DMA-off bar = serializer + CC-20's gate-off freeze) | deferral bundle, R0412 — the partial order is a CONSTRAINT the Denise phase's own Gate 0 inherits (the SRC-1 gesture), the exact release cut its decision | trigger: the Denise phase of the component order (fires by construction — the milestone cannot close without it); owner: the Denise-phase release flow |
| **Light-pen latch** (VPOSR freeze under BPLCON0 LPEN, F-AG10/15) | deferred — no pen device in the reference configuration; LPEN stored, reset-0 sourced | trigger: a light-pen device entering Roadmap scope; owner: **Francesco** |
| **Debt 1** (exception priority arbiter) | open | the release where interrupts, trace and errors first coincide |
| **G-1…G-4** (R0402's register) | open | G-1 (16 over-decoded MOVE-to-CCR/SR opcodes) deserves an early slot |

Exception-list classes (X-C, X-M, X-P) unchanged — see the campaign
file.

## 3. Deferred/owed items carried forward

| item | owner | trigger |
|---|---|---|
| **L1-d** license decision | Francesco | a date or event he names |
| ~~**L2-d** Kickstart acquisition path~~ | — | **RESOLVED 2026-09-10 (Francesco: "ho la rom")** — `/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`, 262,144 bytes, native byte order (header `1111 4EF9 00FC00D2`: the 256 KB Kickstart magic and `JMP $FC00D2`), version/revision words 34/5 at offset 0xC, `exec 34.2 (28 Oct 1987)`, sha256 `ee05862d8102a084…`. **Standing rule: the ROM image is NEVER committed, never copied into the repository tree, and never pushed inside a built image** — Commodore-Amiga copyright (L1-d, the licence decision, stays open); the build must take it from a path outside the tree, and any generated artefact that embeds it stays untracked (`.gitignore`) and local |
| ~~Roadmap **v1.4 approval**~~ | — | **APPROVED 2026-09-10** ("approvo Roadmap v1.4") |
| ~~Exec-Architecture principle ratification~~ | — | **RATIFIED 2026-08-28** (§25 noted in place; the Paula schedule mark discharged) |
| ~~P1-f~~ | — | **resolved at R0404** (absorbed as this milestone's Gate 0) |

## 3b. ERRATUM 2026-09-02 — the cross-build assertion nobody evaluated

**Found by Francesco**, not by the project, while running R0422's
on-hardware validation report on his own toolchain: the RPi4 image
would not build. `src/hal/rpi4/main.c`'s `_Static_assert` on
`sizeof(am_machine_t)` still read **1,310,928**; the struct is
**1,311,416** (measured, aarch64-none-elf-gcc 15.2.1 and the host
compiler agreeing).

**Why it matters more than the number.** That assertion is R0398's own
remedy for finding F-3 — a safety-relevant figure (ADR-0016 C10, the
machine must never fit link.ld's 16 KiB stack) that nothing checked.
It was placed in a file only the CROSS build compiles, and host
`verify` does not run the cross build. Between R0398 and today nobody
ran it. The figure drifted **+488 bytes across eleven releases** —
R0406 CIA (+96), R0407 (+8), R0409 (+8), R0410 (+56), R0411 (+24),
R0412 (+112), R0413 (+112), R0416 (+16), R0417 (+16), R0419 (+16),
R0418 (+24) — without one failing build. An assertion nobody evaluates
is a comment with punctuation.

**Repair (not just the number).**
`tools/check_rpi4_driver_syntax.sh` now syntax-checks `main.c` with the
host compiler in freestanding mode, so both ADR-0016 C10 assertions run
inside `verify`. Host `verify`: **27,370 PASS / 0 FAIL**. The cross
build and `tools/check_rpi4_boot_image.sh` both pass; `.bss` is
1,451,888 bytes, `kernel8.img` 409,243 bytes.

**Blast-radius sweep**, every hit dispositioned:

| site | disposition |
|---|---|
| `src/hal/rpi4/main.c` (assert + comment) | corrected to 1,311,416 |
| `src/hal/rpi4/mmu.h` | corrected to 1,311,416 |
| `src/hal/rpi4/freestanding.c` | `am_memory_init` clears **1,310,760**, not 1,310,744 — corrected |
| `tools/check_rpi4_boot_image.sh` comment | corrected; its ≥1,400,000-byte `.bss` threshold was and remains valid |
| `Aminds_Bare-Metal_Multi-Core_Exec_v1.4.md` §F22 | LEFT — it cites the figure as "measured at R0398", a dated citation that is true as written, and its ~65 MB/s argument is strengthened, not weakened, by the larger struct |
| frozen release documents (R0374, R0398, R0399, R0403) | LEFT — frozen records of what was measured then |

**Residual, with owner and trigger.** The same class of gap remains for
anything else that only the cross build compiles: `boot.S`, `link.ld`,
`mmu.c`, `uart.c`, `guest.c`. Only `main.c`, `kbd_input.c`,
`am_input_bridge.c` and the RP2040 logic files are host-syntax-checked.
Owner: the release flow. Trigger: the next release that touches
`src/hal/rpi4/`, which extends the syntax-check list to whatever it
touched — or, earlier, the first Bare-Metal Target Validation
Francesco schedules.

## 3c. ERRATUM 2026-09-02/03 — R0425's bare-metal step, and what it found

R0425 froze declaring "Host-side only, no bare-metal step". Francesco
supplied that step on 2026-09-02, on the physical Raspberry Pi 4, while
following R0422's report. Full record and capture:
`releases/R0425_CPU_Prefetch_Queue/target/validation_report.md`.

**R0374 PASS and R0375 PASS.** Target and host agree exactly, every
line and both totals, on the post-prefetch model. R0375's determinism
claim holds after R0425.

**Finding 1 — the guest's CCK total moved by −2, correctly.** ADR-0035
Decision 1 discharged X-C1: STOP performs zero bus reads, and this
guest terminates on STOP. One bus read is 4 CPU clocks, the CPU clock
is 2 × CCK, so 134,782,605 → **134,782,603**. Step count unchanged at
26,916,013 and all twenty checkpoints byte-identical, which is what
proves it is the terminating instruction and not a drift. Bisected:
`480185e~1` gives …605, HEAD gives …603.

**Finding 2 — a second unevaluated check, the same day as the first.**
`timed68k` carries R0365's bit-identity assertion and had been failing
since R0425 froze. It sits outside `verify` (m68k toolchain, a minute
of wall clock), so R0425 passed its Gates without it running. Updated
to the post-R0425 value with the reasoning at the assertion; green.

**Finding 3 — the reference target is ~4× slower than R0377 recorded.**
R0377: 5.095 s wall, **7.45×** real Amiga speed. Francesco today, same
board and flags: 20.788 s, **1.82×**. Attributed host-side, one
machine, Release, same frozen guest: `c29928e` (pre-milestone) 0.790 s
/ 48.119×, HEAD 3.139 s / 12.104× — **3.97× host against 4.08×
target**, so the cost is in the model, not the port. It is an
accumulation (nine chipset engines now advance every step), not a
defect. It does weaken an argument made elsewhere: 7.45× and 5.095 s
are load-bearing in `Aminds_Bare-Metal_Multi-Core_Exec_v1.4.md` and
were verified as such by R0403's blind review.

| residual | owner | trigger |
|---|---|---|
| Target throughput after the Custom Chipset milestone | Francesco | a measurement run under R0375's frozen method, before Platform Output opens — the milestone that spends the remaining headroom |
| The multi-core headroom argument resting on 7.45× | Francesco | the Exec-Architecture document's next revision, or Stage 5 opening, whichever is first |
| Checks that exist outside `verify` and so never run | the release flow | every release from now on runs `timed68k` before Gate 5 when it touched the CPU or bus model |

**The standing rule these two errata produced.** Twice in one day a
documented invariant drifted because the thing that checked it was
never executed: the `am_machine_t` size assertion (cross build only)
and R0365's bit-identity assertion (`timed68k`, outside `verify`). A
check nobody runs is a comment. When a release adds a check, it states
in its own Gate 5 record **which target runs it and when that target
last ran**, or the check does not count as one.

## 3d. Per-component performance cadence (Roadmap v1.4) — first entries, 2026-09-04

Recorded at Francesco's instruction in the ADR-0040 ratification note.
The frozen R0375 method (same guest binary, same capture, diff against
`tests/execution/frozen/rulez68k.golden`; the ARM generic timer's wall
clock on the Raspberry Pi 4; **execution Francesco's alone**). These
entries **supersede** the interim 7.45× figure
`Aminds_Bare-Metal_Multi-Core_Exec_v1.4` §4.3 cites as its dated
reference (annotated there in place, 2026-09-04).

| measured at | build content | wall clock | ns/CCK | speed |
|---|---|---|---|---|
| R0375 (2026-08-25) | CPU + memory | 5.095 s | 37.8 | 7.45× |
| R0425 (2026-09-03, Francesco; `releases/R0425_CPU_Prefetch_Queue/target/validation_report.md`) | CIAs, interrupts, Agnus, bitplane DMA, Copper, sprite/audio/disk DMA, serial UART, prefetch — no Blitter, no Denise | 20.788 s | 154.2 | 1.82× |
| 2026-09-03 (Francesco) — **H-P1, REFUTED 2026-09-04** by the M1 session: with Denise the machine takes 140 s, without it 20 s; no build gives ~47.5 s | (label and number both unexplained) | ~47.5 s | — | discharged as evidence; a remembered figure without a capture (§35.8) |
| R0431 (frozen 2026-09-04) — **MEASURED 2026-09-04, Francesco, M1 capture 1 (`research/RealTime_Fidelity_Recovery/data/images/target/rtf-01-BASE.log`; the image built from the research branch, whose only engine difference is inert undefined guards)** | + Denise (R0427–R0429), interlace timing | **140.444 s** (capture 13: 139.834 s) | **1,042** | **0.27×** — an open §4.5.1/§17.7 violation; the core ran at ≈ 1.0 GHz (1,039 cycles per CCK), throttle or default: VERIFY |
| the same session, engine exclusions (captures 4–8) | no engines 12.137 s / 3.13×; no Denise 20.162 s / 1.88×; no audio 120.832 s; no serial 128.628 s; no Blitter 142.674 s | | | Denise 86% of BASE, audio 14%, serial 8% |
| R0432 + R0433 (both frozen 2026-09-04) — **MEASURED 2026-09-04, Francesco, session 2 capture 1 (`rtf-s2-01-BASE_GATED.log`; main cef4388's engine)** | + audio and Denise quiescence gates | **23.531 s** (capture 4, same engine + LED marker: 23.525 s) | **174.6** | **1.61×** — the idle machine back above §4.5.1's floor and above the proposed 1.25× with the reserve unspent; the busy machine unmeasured |
| R0434 (frozen 2026-09-04) — **MEASURED, session 3 2026-09-05** | + serial quiescence gate (all three RTF-3 gates in) | **22.411 s** (PMU twin 22.574 s; core 1.502 GHz, not throttled) | **166** | **1.70×** |
| session 3, the build reserve on the gated engine | `-O3` 19.709 s / 1.93×; `-O3 -mcpu` 20.103 s; `-O2 -flto` 21.086 s; **`-O3 -mcpu -flto` 17.972 s / 2.11×** | — | 133 | **cost class instruction-bound; −16% to −24%** |
| session 4, the BUSY machine (BUSY_GATED, all gates, display+Copper+audio) | reserve unspent | **46.841 s** | 348 | **0.81× — below the floor** |
| session 5 / **R0435**, the BUSY machine with the reserve (`-O3 -mcpu -flto`) | reserve spent | **29.126 s** | 216 | **1.30× — above the 1.25× criterion; golden byte-identical** |
| session 2, the reserve on the gated engine (boot-marker builds) | `-O2 -mcpu` 22.636 s; `-O2 -mcpu -mstrict-align` 23.460 s; **`-O3 -mstrict-align` 19.932 s** | | 147.9 | **1.90×** with `-O3` — the reserve boots and works; session 1's four silent images not reproduced |
| 1.0× threshold | — | 38.000 s | 282 | 1.00× |

If H-P1 holds, everything that landed after the 20.788 s build costs
roughly 198 ns/CCK, measured with Denise absent. **Label correction
(2026-09-04, Research pre-flight):** the 20.788 s / 1.82× figure is
R0425's target measurement of a build that already contained the CIAs,
the interrupt backbone, Agnus, bitplane DMA, the Copper, sprite DMA,
audio DMA, disk DMA, the serial UART and the prefetch queue — not
"Agnus + CIA" — and the 7.45× is R0377's. Francesco's ruling, recorded verbatim in substance:
this is a Historical Fidelity finding (Manifest §4.5.1, §17.7 — frame
pacing, DMA slot timing, Copper timing and input responsiveness are
fidelity requirements; §7.3 puts fidelity first), not an optimisation
wish. **The dedicated prompt arrived 2026-09-04 (Prompt 2) and its
Research activity is delivered: `research/RealTime_Fidelity_Recovery/`
(attribution, dossier, ranking, milestone proposal; instruments on
branch `research/rt-fidelity`).** Host-proxy findings: Denise idle =
67% of the per-CCK cost at HEAD (42 ns/CCK host of 62.8), audio 11%;
predicted target ≈ 0.68× at R0431; H-P1's ~47.5 s fits an R0428-era
build, not a build without Denise. **Prompt 3 (2026-09-04): the Roadmap
revision (RTF-1/2/3; next-event scheduling as its own ADR; exit
criterion ≥ 1.25× with the reserve's state named, the 0.25× margin a
convention discharged by the first Platform Output release that
measures the output path) is APPROVED, and the M1 target session is
AUTHORISED** — twelve images, thirteen captures, reordered so BASE and
the two PMU images run first (`attribution.md` §5); the session is
Francesco's to perform (bare-metal); its results go to `attribution.md`
§7 and to this table. H-P1 stays open until capture 1. **Same day,
Francesco's "Confermo": RTF-3's design work proceeds in parallel with
the session — R0432 (audio quiescence gate, ADR-0041) and R0433 (Denise
quiescence gate, ADR-0042) OPENED 2026-09-04; both blind-reviewed twice
on Opus to PASS WITH CONDITIONS, all conditions applied; **ADR-0041, ADR-0042 and the ADR-0029 D7 amendment (the audio
channel order is ascending and load-bearing, not free) RATIFIED by
Francesco 2026-09-04 ("i ratificate, go ahed"); Gate 3 of R0432 then
R0433 in progress, goldens generated from the unmodified engine
first.** No release widens its scope to include it (§5.3, §33.3);
R0431's Gate 3 notes only RECORD any unconditionally-ticked engine it
notices in the files it touches.

## 4. Instruments and how to run them

Unchanged from the campaign: `cmake --build build --target verify`
(**27,370 PASS since the 2026-09-02 erratum**; 27,136 / 135 suites
since R0417); the corpus sweep via
`tools/vecflat.py` + `build/am68k_vectors` (317,500 cases, 0 gaps);
MCL68 to `ALL_DONE`; the R0375 frozen method for target measurements
(**Francesco alone**). The campaign file §3 has the details and the
two corpus properties worth not rediscovering.

## 5. Release ledger (this milestone)

| release | content |
|---|---|
| **R0404** | Gate 0 research: H-M4 ground truth, H-6 3/4, H-9 1/2, Q1/Q2 as silences, the CIA dowry, P1-f resolved |
| **R0405** | CIA architecture: ADR-0022 rev 2 — Gate 2 FAIL then PASS WITH CONDITIONS (both applied); R0404 erratum; ADR Accepted subject to re-ratification |
| **R0406** | CIA implementation: 8520 pair wired (chipset tick, memory attach+decode, OVL derivation, RESET re-route); verify 25,728/0; ADR-0016 D5 discharged |
| **R0407** | Interrupt backbone: INTENA/INTREQ, I-4 edge latch, derived IPL, CC-9 composition, RESET clears Paula regs; verify 25,859/0; ADR-0023 ratified |
| **R0408** | E-synchronized access: ESYNC class, transfer at the anchor, Appendix B decoded and read (G4 decoder in docs/); H-M4 discharged; verify 26,040/0; ADR-0024 RATIFIED 2026-08-28 |
| **R0409** | Agnus skeleton: beam readable (chip ID per profile), DMACON, VERTB wired; three-attempt Gate 2; verify 26,151/0; ADR-0025 RATIFIED 2026-08-28 |
| **R0410** | Bitplane DMA: fetch engine (8/4-CCK units, hardware mask+clamp), the theft with steal_wait discrimination, the threaded storage path; four-attempt Gate 2; verify 26,299/0; ADR-0026 RATIFIED 2026-08-29 |
| **R0411** | The Copper: EVEN-class second DMA claimant (F-13's outlier LOST — rev 1's odd parity was a Gate 2 blocker), chipset-owned decode table, STROBE-on-any-access, corrected WAIT mask (VP7 unmaskable), CC-18 suppress-and-continue, bounded-denial guarantee RETIRED and demonstrated; two-attempt Gate 2, Gate 3 on Opus; verify 26,425/0; ADR-0027 RATIFIED 2026-08-28 |
| **R0412** | Sprite DMA: eight fixed-slot channels ($19+4n/$1B+4n), beam-driven CC-20 rev 2, CC-21 two-clause ungated restart, SRC-1 closed by derivation, 48 selects in the one table; first release under GATE0_RESEARCH_PROTOCOL (its checklists caught five record repairs at Gate 2); FAIL → PASS WITH CONDITIONS + blind CONCUR WITH NOTES; Gate 3 on Opus; verify 26,605/0; ADR-0028 RATIFIED 2026-08-28, then AMENDED by ADR-0030 (the anchors: $15+4n/$17+4n) |
| **R0413** | AUDIO DMA (frozen AFTER R0414, which its own Gate 2 spawned): the third engine class — Figure 5-8 transcribed arc by arc at up to 16×, D9's pipelined cadence (SRC-6), the reconciled block-done instant, attach at the pbufld instants (SRC-5 literal), sq2-0 encoding, fourteen fields ×4; four Gate 2 attempts, two independent simulators agreeing event-for-event, mutation-tested; verify 26,908/0; ADR-0029 RATIFIED 2026-08-28 |
| **R0417** | SERIAL UART: the bit-serial engine (three transcribed nonzero resets, the literal TSRE predicate, CC-28/29, SRC-8/9 resolved), the RXD/TXD seam, the DiagROM harness proven end-to-end via a synthetic ROM (DiagROM itself blocked on the map — Francesco's question); three Gate 2 attempts, the pasted-sweep condition; verify 27,136/0; ADR-0032 RATIFIED 2026-08-28 |
| **R0416** | DISK DMA: the first memory-writing channel — the fourteen-signature fold (three ratified ADRs amended in place, check (4) added), the arming interlock, WORDSYNC sync-markers, READ_EFFECT class, ten scalars; four Gate 2 attempts (the cascade measured 5→7→14 by compiler; two guide rules installed); verify 27,017/0; ADR-0031 RATIFIED 2026-08-28 |
| **R0414** | GRID ANCHOR CORRECTIVE: Figure 6-9 read for the first time (the completeness family's FIFTH occurrence — 19 image-only nodes; R0395 anchored on axis-label proximity); regions re-anchored (disk $07-$0B, audio $0D-$13, sprites $15-$33), H-M8 retired, I-9/I-10 transcriptions, CC-24; the clamp invariant (sprite 0 structurally undeniable); Gate 2 PASS WITH CONDITIONS — reading independently confirmed, counter-hypothesis killed six ways, twelve suites proven byte-identical in advance; Gate 3 main session (rule 11, recorded), test_chipset_slot_grid.c primary per Francesco; verify 26,614/0; ADR-0030 RATIFIED 2026-08-28 |
| **R0426** | BLITTER: the last Agnus DMA engine — open-slot participant (third arbiter predicate, `dma_slot_taken` single-writer-per-CCK by slot-class disjointness), AREA/LINE datapaths (per-channel immediate-data model verified on Figure 6-4; fill bit-exact; Bresenham from the setup coefficients), Table 6-2's template + one-slot flush, nasty three-then-yield via the first bus→chipset notification, BBUSY/BZERO/BLIT presented in the end CCK (derive block to the tail of the tick), BFD on WAIT and SKIP; Gate 2 FAIL (B1–B9) then PASS WITH CONDITIONS (C1–C7), corpus re-fetched mid-session; Gate 3 Opus on a branch, F-1 (C-BL18 Copper clause unreachable — D6 governs), R-1–R-6, D-1–D-3; verify 27,613/0, 141/141; ADR-0036 RATIFIED 2026-09-02, FROZEN 2026-09-03 |
| **R0422** | INPUT HAL BRIDGE (R-c): the Pi-side packet decoder — byte-wise resync on the 0xA1 anchor, SEQ-gap and detach release-all in deterministic ascending order, the packet→Ordered-Input-Event mapping into the R-b model, the shared `am_packet.h` (contract §6 verbatim), the RPi4 driver + non-blocking UART RX; Gate 2 CONDITION PASS (the blocking one: `kbd_input.c` compiled nowhere and was broken — a freestanding syntax check now guards the class); the Deterministic Event Boundary queue deliberately NOT built (still PROPOSED, §6.3); **on-hardware ingest validated by Francesco 2026-09-03, six checks PASS**; verify 143/143; FROZEN 2026-09-03 |
| **R0424** | RP2040 FIRMWARE (R-d), the second codebase: the keyboard-MCU state machine (Caps Lock LOCKING owned keyboard-side per node0175, the Ctrl-Amiga-Amiga combo → a distinct RESET packet, D3.6), the packetizer, the HID→Amiga keymap (supplied, then Gate-0 cross-checked), the HID report→edge module, and mount counting per INTERFACE; the proposal's reentrancy bug (tuh_task in the reset path) NOT carried; Gate 2 PASS WITH CONDITIONS (2, both applied — the vacuous anti-storm test among them); **on-device validation by Francesco 2026-09-03 found two defects host testing could not reach** (the report-diff logic stranded as comments in `main.c`; Right Amiga reachable only from a Right GUI key the validation keyboard does not have), both repaired with regression nets that fail on their mutations; seven checks PASS; verify 143/143; FROZEN 2026-09-03 |
| **R0430** | KEYMAP REACHABILITY CORRECTIVE (to R0424, frozen — not edited): Francesco asked where HELP was mapped, and it was on HID usage 0x75, which IS named "Keyboard Help" and which no PC keyboard has or sends; an audit then found the numpad ( and ) with no HID source at all. Three unreachable A500 keys, one shape — the table had been checked exhaustively for saying the right thing and never once for being TYPABLE. Assignments (Francesco's, adapter positions not ground truth): HELP → End, KP ( → Insert, KP ) → Home. The real deliverable is the REACHABILITY INVARIANT in `test_am_keymap`: every A500 raw code must be producible by a key a PC keyboard actually has, counting key-slot usages 0x04–0x65 and modifier bits 0–6 only — **bit 7 (Right GUI) explicitly excluded**, which is what makes the invariant catch R0424's own reset-combo defect instead of blessing it. Four mutations, all caught; verify 143/143 (re-run at the freeze on a clean `main` worktree); three-key on-device check PASS 2026-09-03; FROZEN 2026-09-03 |
| **R0427** | DENISE PLAYFIELD: the machine's first pixels — six serializers loaded by BPL1DAT (plane 1 last in the frozen cell tables), a per-plane 64-bit history with the tap 6 + 2·d unifying the 8.5/4.5-CCK fetch-to-display latency and BPLCON1 scroll, the 32-colour table, single/dual/HAM/EHB selection, the display window and border, the Display Representation (last completed line, colour + planar code per hires period, double-buffered) and its accessor; the Exec §18.3 publication boundary DECIDED at Gate 2: option (b); Gate 2 FAIL ×3 (attempt 3 relaunched after an Opus session limit) then PASS WITH CONDITIONS; Gate 3 Opus — the three chapter-3 listings run as real 68000 programs, departure D-1 (the chipset tick is no longer a no-op), R-1–R-4; verify 27,801/0; ADR-0037 RATIFIED 2026-09-03 ("Continua"), FROZEN 2026-09-03 |
| **R0428** | DENISE SPRITES: eight horizontal comparators and converter pairs on the window's own lores axis (offset 0 — the Gate 1 +65 rejected at Gate 2 on sprite_move.asm's bounce limits and the shared (0,0) axis), attachment as one four-bit object (node00C6's revert cases fall out), fixed sprite priority, BPLCON2 placements with node0159's cyclic case reproduced, the merge into the Display Representation + `den_spr` presence for R0429, the HAM hold on the playfield path, the DMA-off bar and manual mode emerging from reload-while-armed; Gate 2 FAIL ×2 then PASS WITH CONDITIONS; Gate 3 Opus — sprite_display.asm as a real program, D-1 (a sixth comment site), R-1–R-7, seventeen mutations caught; verify 27,997/0; ADR-0038 RATIFIED and FROZEN 2026-09-03 |
| **R0429** | DENISE COLLISIONS: CLXCON ($098 WRITE) and CLXDAT ($00E READ_EFFECT, read-and-clear — the class's second member) computed per hires period inside `den_tick` from the planar code and the sprite presence (playfield presence = AND over enabled planes of bit == match value, vacuous when none; pairs even-always/odd-if-ENSP; the fifteen bits; window-gated C-CX1; ordering quantised to the colour clock C-CX3); the unprogrammed machine reads $0001 from reset (the reset window is open); Gate 2 FAIL ×2 (bounds enumerated not swept; the $0001 fact unpropagated) then PASS WITH CONDITIONS; Gate 3 Opus — sixteen mutations caught, the sweep re-run at 872 hits with a third false-positive family named; verify 28,096/0; ADR-0039 RATIFIED and FROZEN 2026-09-04 — the Denise phase and the chipset component order complete |
| **R0431** | INTERLACE TIMING: the master clock's first input — BPLCON0's LACE published on change by the bus (step (0) of the per-CCK order, ADR-0015 D4 amended), the field flop `lof` (313/312, 263/262; `lof = lace ? lof ^ 1 : 0` at the wrap), the free-running NTSC line flop replacing vpos parity (node004D's four-field pattern discriminates; H-1's phase unchanged), VPOSR bit 15 through `am_timing_field_is_long`; I-6 DISCHARGED; Commodore's hires_playfield.asm exercises both LOF arms; three blind Opus Gate 2 attempts (two FAIL-bounded, one targeted on the POT disposition — struck as already sourced and ratified by ADR-0033); ADR-0040 RATIFIED WITH CONDITIONS (C-R1 the R0375 measurement, C-R2 publish-on-change) 2026-09-04; Gate 3 Opus — 109-check suite, every listed mutation caught after two suite gaps were closed, the sweep at 1,039 hits; verify 28,205/0; FROZEN 2026-09-04 with obligation 11 handed off; the chipset work of the milestone complete |
| **R0432** | AUDIO QUIESCENCE GATE (RTF-3, first release): `aud_quiet` mask — a channel in 000, DMA off, `aud_percnt == aud_per` is skipped; invalidated at the DMACON SET/CLR tail and the six-register AUDx case (which the attach delivery also routes through — ADR-0029 D5 load-bearing for correctness), re-derived per iteration after each arc; fifteen audio-state goldens (101,300 records) generated from the unmodified engine in their own commit and reproduced byte for byte; twelve mutations caught (one by R0413's own frozen assertion); two blind Gate 2 passes — a false equivalence proof (the exit arcs into 000 leave the period counter stale) and a fabricated quotation found and fixed at attempt 1; ADR-0029 D7 AMENDED (channel order ascending, load-bearing); ADR-0041 ratified and frozen 2026-09-04; verify 28,324/0; host proxy −10% (Gate 3) / −6% (Gate 4 re-run); HAL untouched (the byte lands in padding, measured); target figure owed to RTF-3's campaign |
| **R0433** | DENISE QUIESCENCE GATE (RTF-3, second release): two flags after `den_hist` — playfield (`den_sr_left == 0`, `den_out == 0`, six histories 0; exact per clock) and sprites (`spr_armed`, `spr_sr_left`, `spr_out` all 0; re-derived at the end of the `hpos == 0` tick); cleared inside `den_load` (both callers) and at the SPRx case; skip paths INSIDE the per-period loop, `den_sprites` and `den_collide` (a closed form with the named CLXCON macros, the single `clxdat` store kept); twenty-four Denise-state goldens from the unmodified engine (one scenario added when two mutations survived the ADR's own list); check (15) added; two blind Gate 2 passes by the Denise owner's review — a wrong invalidation site that would have blanked every DMA-fed display, a missing `spr_out` term and four tripped structural guards found at attempt 1; ADR-0042 ratified and frozen 2026-09-04; verify 28,462/0; host proxy −57.5% on the idle guest; zero bytes added; target figure owed to RTF-3's campaign |
| **R0435** | BUILD RESERVE (RTF-2): the one-shot R0374 §8 reserve spent — `-O3 -mcpu=cortex-a72 -flto` in `src/hal/rpi4/CMakeLists.txt` (compile + link), a §30.11 reproducibility property binding the image to the A72; the three LTO-inlined symbol checks re-based in `check_rpi4_boot_image.sh` (guarantee kept by the no-undefined check); `guest.c` config string; no `src/machine/` change, host verify 28,567/0 unchanged, cross build 14/14; target-validated by Francesco's session-3 (idle 2.11×) and session-5 (busy 1.30×, golden byte-identical) captures; no new ADR; accepted 2026-09-05 with the RTF-3-closure condition; FROZEN 2026-09-05 |
| **R0446** | DENISE DEFERRED + QUIET RUN (ADR-0054 + Amendment A1; the Denise-cost research's S2′): Denise's per-clock work deferred to the first observation or input change after its clock (flush at input writes, CLXDAT read, line boundary, `am_chipset_denise_sync`), landings logged per line, runs with both quiescence flags and no landing emitted as one fill (`den_quiet_run` → `den_emit_run`, the second named emit site); `test_denise_trace` + three goldens from the unmodified engine; eighteen structural checks; `am_chipset_t` +840 B (`sizeof(am_machine_t)` 1,320,176). Bit-identical on every oracle. Host busy_real +4.6 % (amended form, same population as the prototype; the per-period `den_emit` form read +1.05 % and was replaced under D5's failure branch, option (b), with the +5 % floor re-based once by ratified exception). Two pre-declared A72 readings on non-profile arms, both passed: 6.81 % (prototype) and 5.19 % (shipped form); whole machine busy+output 119 → 125. | **SHIPPED 2026-09-10** (merge `5f059e84`), A72-CONFIRMED |
| **R0448** | BUILD HYGIENE (housekeeping, no ADR): `test_serial_quiescence.c`'s `trimmed` sized to its 1,024-byte source so `verify` compiles under `CMAKE_BUILD_TYPE=Release` (ran green there for the first time); `link.ld` gains explicit `PHDRS` (text R X / rodata R / data RW) so the Pi 4 image's segments are a decision, not a function of image size — flat image byte-identical (528,152 B, sha 44c24df8), the linker's RWX note gone; R0447's post-ship erratum fixed (`audio_drain_cb` outside the R-PO-only block — the engine-profile cross build compiles again). | **SHIPPED 2026-09-10** (merge `bc479f77`) |
| **R0447** | AUDIO RATE MATCH (Platform Output, audio release 3 — completes ADR-0046 D5's range/divisor VERIFY on the board; ADR-0052 D3's premise corrected by annotation and its actuator replaced): the PWM clock at DIVI 2 / range 487 = 55,441 pairs/s (the tap's 55,420, +0.038 %; DIVI 1 does not run on the board); the elastic controller a slowly-varying resample ratio (16.16, ±2 %, linear interpolation); delivery cadence fixed — `DRAIN_EVERY` 32 and the drain in every core wait (throttle, mailbox via `am_fb_rpi4_set_wait_hook`); no UART inside a paced audio run; the C-major-scale guest (`tests/execution/scale.c`) embedded as the standing audio VERIFY of every image; starvation counters (`fifo_empty_drains`, `max_drain_gap_us`). Ten target boots, every capture committed (`tests/target/01…07`); boot 10: clean by ear, 0 empty-FIFO drains / 29 µs vs the control's 7 / 1,846 µs. Convention C-AO-R1 ratified 2026-09-10. | **SHIPPED 2026-09-09** (merge `5cfe4763`); image `kernel8-r0447-shipped.img` 526,296 b sha 659d3471 |
| **R0440** | DISPLAY DMA LINE COPY (Platform Output, video release 2 — ADR-0047 D3 / C-DN8's remedy): the Pi 4 display sink converts each completed Display-Representation line into a cache-resident staging buffer (ping-pong, static, 32-byte aligned) and a BCM2711 full DMA channel (lowest usable per firmware mask 0x60001; CB = TI SRC_INC|DEST_INC|128-bit widths, SOURCE/DEST by the 0xC000_0000 legacy alias, TXFR_LEN = line bytes, no chain) copies it into the framebuffer; the ARM never writes the framebuffer after init (one clean-and-invalidate); polled completion with a stall counter; mapping (ADR-0044 D5) and single-buffering (D3) unchanged; direct-draw fallback if no channel; R-PO stage reduced to the target configuration. **OPENED 2026-09-06; Gates 0-2 complete — ADR-0048 RATIFIED 2026-09-07 after two blind Opus reviews + the mechanical verification pass; Gate 3 in progress on a release branch.** |
| **R0439** | DENISE OUT-OF-WINDOW FAST PATH (RTF track, ADR-0047 D2 — the first release of the ratified recovery order D5): ADR-0042 D3's guard extended to steps 4/5/5c on colour clocks where no hires period is inside the display window and both quiescence flags hold — predicate hoisted (from the tick's own hstart/hstop/vertical_open), loop kept, single store block and single `den_hold = rgb` kept; equivalence traced by ADR-0047's two blind reviews; twenty-four Denise-state goldens plus five new scenarios (ix)–(xiii) — twenty-nine — + both frozen guests bit-identical + a per-line Display Representation comparison (two DIWSTRT settings) as the proof; measured bound ≤9.0% of the busy run (vclosed 3.75 + border 5.24), projection ~5.5%; target figure via the per-class PMU image (Francesco's session). **OPENED 2026-09-06; Gates 0-1 complete the same day (Gate 0: 61+18 = 79 nodes dispositioned under both families, F-OW1-F-OW9, erratum E-1 in ADR-0047 A3; Gate 1: ADR-0042 D3' in place + spec); Gate 2: three blind Opus attempts, all FAIL on artefact statements, no design fault (3B/10C/10m; 2B/6C/6m; 2B/2C/8m), all applied, the third closed with the author's recorded source verification. Gate 3 complete on the release branch (29 goldens, verify 28,705/0, every mutation caught); host proxy −0.6%; **TARGET FIGURE: ~5% REGRESSION of the whole busy run (den:window +24 cycles/CCK; the classes the fast path fires on −5/−7) → NOT SHIPPED (rule's second case), branch kept at 2d3f591, ADR-0042 restored (alternative (J)), ADR-0047 D2 annotated not adopted. CLOSED 2026-09-06.** Model policy: Opus for Gates 2 and 3 (as R0433); Gates 0-1 on Fable 5.1 — rule-13 deviation recorded under rule 14. `releases/R0439_Denise_Out_Of_Window_Fast_Path/` |
| **R0438** | HAL AUDIO SINK + Pi 4 AUDIO (Platform Output, the "heard" half's physical output): `am_audio_sink` (`on_sample(ctx, left, right)`, one mixed stereo int16) + a NULL-guarded STATELESS `timing->cck % 64` bus tap (~55.4 kHz) that mixes by the representation's published side map (0,3=L; 1,2=R) into int16 (sum ±16k, no saturation), wired via `am_machine_attach_audio_sink` (E3); a Pi 4 SPSC-ring PWM audio device (underrun=hold, a Platform Output convention per R1) built but NOT hardware-validated; host mock + discipline guard (check 6, `am_chipset_audio_output(` only in `am_bus.c`, defining-TU excluded); **fully discharges ADR-0008** (audio half); ADR-0046 ratified post-Gate-2 (blind Opus PASS WITH CONDITIONS; C1 range, C2 stateless-tap-not-counter, C3 mix-by-side-map, C4 time-domain K, C5 AM_OK gate, C6 one underrun policy, C7 guard) with conditions R1–R3; elastic audio (§A.3) + DAC-clock governor (§4.4) deferred; host verify 28,684/0 (28,636 + 48, every prior check byte-identical); cross green; ADR-0008 annotated; FROZEN 2026-09-05 |
| **R0437** | PAULA AUDIO OUTPUT REPRESENTATION (Platform Output, the "heard" half's first release): completes Paula's deferred DAC read-out (ADR-0029's stored-not-consumed bundle + SRC-4) — a new `int8 aud_outsample[4]` holding the `penhi`-selected sample byte (high byte stored at `aud_pbufld1`, low byte at the 010→011 flip, selected explicitly from `aud_outbuf` per C7), and `am_chipset_audio_output()` returning `sample × live AUDxVOL` (clamp==node0017 bit-6 decode, range ±8192) with the fixed stereo sides (0,3=LEFT, 1,2=RIGHT — node00D9's web R-L-L-R error overruled by the printed manual + real hardware, §7.3); ADR-0045 ratified in advance, three blind Gate 2 reviews (attempt 1 latch B-1, attempt 2 fabricated-citation B-2, attempt 3 PASS) + a Fable deep investigation that established the DAC reads volume LIVE (volcntrld = counter phase-reset, not a value latch — so mid-playback envelopes track ≤64 CCK and ADR-0029's arc table stays unamended, no re-ratification); host verify 28,636/0 (28,608 + 28, every ADR-0029 audio observable byte-identical); ADR-0029 annotated; no HAL/no Pi 4 device (D5); FROZEN 2026-09-05 |
| **R0436** | DISPLAY FRAMEBUFFER (Platform Output, release 1): discharges ADR-0008's deferred abstract HAL interface for VIDEO — a per-completed-line display sink (`am_display_sink.h`), a NULL-guarded per-CCK hook on `am_bus_t` called from `enter_one_cck` at `hpos == 0` (the R0396 trace-hook shape; `on_line` before `on_frame` at the field wrap; startup line guarded), wired via a machine-layer helper at `am_machine_init` (E3); a host mock proving per-line delivery, the C-DN8 copy window and off-by-default bit-identity; a greppable discipline guard (`am_chipset_display_line(` in `src/machine/*.c` only in `am_bus.c`, check 5); a Pi 4 VideoCore-mailbox framebuffer (single-buffered, free-running, pacing DEFERRED per Exec §4.4) built but NOT hardware-validated; ADR-0044 ratified ("ratifico") after two blind Opus Gate 2 reviews (attempt 1 FAIL: B1 call-site/layer, B2 false mailbox provenance → remediated; attempt 2 PASS WITH CONDITIONS), four rule-14 Gate 3 deviations audited; host verify 28,608/0 (28,567 bit-identical +41); cross build green; ADR-0008 annotated; the bring-up + framebuffer cost measurement handed off to Francesco (§34.5); FROZEN 2026-09-05 |
| **R0434** | SERIAL QUIESCENCE GATE (RTF-3, third release): `ser_quiet`, two bits — TX at rest (`ser_tsr == $0001`, `ser_dat == 0`, `ser_tx_cnt == 0`) and RX hunting on an unchanged pin (`ser_rx_cnt == 0`, `ser_rx_prev == ser_rxd`) — cleared at the SERDAT case and the RXD seam, re-derived by two `|=`-only helpers after each arc; eighteen serial-state goldens from the unmodified engine incl. R0417's two-machine determinism run (70,824 seam calls); a source-text site count inside the suite (first of its kind for an engine flag); two blind Gate 2 passes — the keyboard path found not to use the seam, ADR-0032 D7 and the code comment told apart, a remediation applied from headlines caught and redone from the enumerated sites; Gate 3 found three equivalent mutants among the predicate terms (kept, pinned by G9); ADR-0043 ratified and frozen 2026-09-04; verify 28,567/0; host proxy −3.3%; zero bytes added; target figure owed |

## 6. Input surface — keyboard (ADR-0034, DRAFT rev 1)

**OPENED 2026-09-01 by Francesco's explicit instruction** ("<istruzione,
es. 'apriamo la superficie di input tastiera, soluzione B'>").
The keyboard is the one CIA-A serial surface still unmodelled — ADR-0022
named it a driver for "its own milestone", and its pins have read idle
until now. This thread discharges that debt AND adds the external
USB-keyboard path decided in ADR-0034: **Solution B** — an RP2040 decodes
USB HID and streams fixed-format *events* to the Pi, which feeds the
Virtual CIA-A keyboard model through the Deterministic Event Boundary. The
physical KCLK/KDAT wire is deliberately NOT modelled: indistinguishability
lives at the CIA-A registers the guest sees, not on the wire (ADR-0034
accuracy classification).

**Read for this thread:**
`docs/adr/0034-keyboard-serial-input-and-external-input-offload.md`
(rev 1, DRAFT — decision + boundaries); `release_plan_input.md` (Gate 0
checklist §1 + briefs R-a…R-e); `packet_contract_rp2040_pi.md` (the frozen
RP2040↔Pi packet); and the host-oracle kit (`spec_am_kbd_model.md`,
`am_kbd_model.h`, `am_kbd_model_ref.c`, `test_am_kbd_model.c`).

**Decomposition (Smallest Correct Change), in order:**
- **R-a** CIA-A serial shift (SDR/CNT/SP) — discharges ADR-0022's deferred
  SDR shifting. Host oracle. *Prerequisite of the rest.*
- **R-b** keyboard receive model (power-up `$FD/$FE`, `$F9`, `$FA`,
  serialization, `/KBRST`) behind the event boundary. Host oracle
  (`test_am_kbd_model.c`).
- **R-c** HAL platform driver + event-boundary wiring (RPi4) — first
  hardware-touching step.
- **R-d** RP2040 firmware (USB HID → keymap → packet); owns Caps Lock +
  reset combo; reuses `am_keymap.*`.
- **R-e** integration + end-to-end.
R-a→R-b are the fidelity core and fully host-verifiable; R-c ∥ R-d proceed
behind the frozen packet contract; R-e integrates.

**Reserved to Francesco (no exceptions):** ratifying **ADR-0034**
(Architectural-Authority, §6.3) — presented as DRAFT rev 1, taken to its
Gate 2 as ADR-0022 was at R0405; and **all bare-metal validation** on real
RPi4 (R-c, R-d, R-e).

### R-a EXECUTED — **R0419 — CIA-A Serial Shift** (2026-08-29)

Gate 0, Gate 1, Gate 3 and Gate 4 are complete; **Gate 2 is owed**
(see below). Folder: `releases/R0419_CIA_A_Serial_Shift/`.

- **Gate 0 record:** `docs/research_keyboard_serial_ground_truth.md`.
  Appendix G's ten keyboard nodes, chapter 8's keyboard section and
  the Appendix F serial/ICR/control leaves, every one opened;
  findings **F-KB1…F-KB11**; the `[G0]` discharge table maps every
  tag in ADR-0034 and `am_kbd_model.h` to a finding. A-iv-quater
  satisfied by extracting the outbound links of every USED node and
  showing no figure node is reachable — verified, not asserted.
- **`am_kbd_wire_encode` — CONFIRMED UNCHANGED (F-KB2)** before any
  SDR value was relied on, which was the standing instruction.
  `SDR = ~rol(code,1)`: rotation transcribed (node0173's
  6-5-4-3-2-1-0-7), framing transcribed (node0140's MSB-first for
  input too), polarity **derived** with its chain written out
  (node0173 active-low + node0197 KDAT→SP + node013F), and
  corroborated by DiagROM's independent `~ror(SDR,1)`. The oracle now
  asserts the **absolute** values, not only the round trip; the
  strengthening was mutation-tested against a rotation-direction
  change that the round-trip assertions pass and the absolute ones
  catch.
- **ADR-0034 rev 2** carries the record. Changes worth naming: the
  special codes DO share the rotation (F-KB5); the keyboard buffer is
  **ten** keycodes, not the oracle's sixteen (F-KB11 — R-b must
  adopt ten); the handshake mechanism is now sourced rather than
  assumed (F-KB6); Caps Lock's keyboard-side placement is confirmed
  by node0175 (F-KB9).
- **D3.6 amended, and this one matters (F-KB10).** The AHRM
  **documents no A500 reset path**: node0178 restricts Reset Warning
  to "some A1000 and A2000 keyboards", and node0179 says Hard Reset
  is "Valid for all keyboards except the Amiga 500". Since the A500
  is this project's only in-scope machine, nothing about `$78` or the
  KCLK-low sequence may be modelled for it. RESET stays an
  out-of-band event with no SDR encoding — the shape that survives
  the gap. **Owner: Francesco. Trigger: an A500 schematic or primary
  source, or an explicit decision to adopt the A1000/A2000 sequence
  as a recorded divergence.**
- **Code:** `am_cia.c`/`.h` only — five new fields, one seam
  (`am_cia_serial_input`) and two pin accessors. SDR *output* mode
  stays deferred.
- **Instruments:** `verify` green at **27,183 checks** (27,136 at
  R0417's freeze). Two suites added and registered:
  `test_cia_serial` (R-a's own acceptance) and `test_am_kbd_model`
  (ADR-0034 D6's oracle, now locked into `verify` so the R-b contract
  cannot drift while R-b is built against it).
- **CC-37 rowed:** SP's level in output mode with no transmission
  started is unsourced; the model drives low on SPMODE=1 because both
  sources agree on the observable. Owner: the milestone release flow.
  Trigger: a source or measurement for the idle output level.
- **Gate 2 (2026-08-29): PASS WITH CONDITIONS, all nine applied.**
  The reviewer re-derived every load-bearing claim itself and found
  the model correct throughout; the encoding knob it judged **better
  sourced than the record claimed**. No finding overturned a modelled
  behaviour. What it did catch was real and mine: the `am_cia_e_tick`
  comment still asserting "no CNT driver exists" that R0419 itself
  falsified (F-1); a Gate 0 sweep that returned 35 nodes while the
  record said 34, leaving four undispositioned (F-2); an
  A-iv-quater discharge stated more broadly than verified, with
  Figure 8-10 reachable one hop out and unopened (F-3); a CC-37
  silence premise that node0140 contradicts (F-4); a header
  contradicting ADR-0034 D2 and hardcoding the buffer depth Gate 0
  had already corrected (F-5); and an MSB-first assertion using a
  palindromic byte that could not test the property (F-7).
  All applied; ADR-0022 amended in place (SDR shifting and the SP
  interrupt source **discharged for input**; CNT edge input
  **restated** as an active divergence); ADR-0034 → rev 3; the Gate 0
  record → rev 2, which gained node0174's **worked example** and
  three further sources.
- **Residual rowed (F-1):** CNT edges now arrive at CIA-A and are
  deliberately not routed into Timer A, so a guest setting CRA5
  INMODE=1 while the keyboard clocks sees a timer that should count
  and does not. Before R0419 this was true by absence; it is now an
  active divergence. Owner: the milestone release flow. Trigger: a
  consumer that needs CNT-clocked timers, or software found to count
  keyboard CNT edges.
- **CC-38 (from F-4's narrowing), owner Francesco:** node0140 states
  SP's level only for a COMPLETED transmission ("the level of the
  last data bit transmitted"). The model drives SP low on SPMODE=1
  independently of SDR. Trigger: a source for the level when no
  transmission has run.
- **R0418 remains stalled at Gate 2 attempt 4** — its two reviewers
  terminated on the same weekly limit before R0419 opened.

### RATIFICATIONS, 2026-08-29 (Francesco, in writing)

- **ADR-0034 D1 — variant B — RATIFIED.** The transport is fixed: the
  RP2040 decodes HID and emits an event stream; the Pi consumes
  events, never a bit-level wire. No later release may reintroduce
  wire sampling on the Pi without reopening ADR-0034. Still open and
  NOT closed by this: the A500 `/KBRST` source gap (D3.6, owner
  Francesco), the overflow drop policy, and the oracle's reset
  conventions.
- **R0418 — RATIFIED**, with ADR-0033 rev 4 and the ADR-0028 C-13
  amendment. **Gate 2 is closed by the final authority.** R0418 may
  proceed to Gate 3.
  **Recorded plainly, because it is the one thing the ratification
  does not supply:** rev 4 has never been reviewed by anyone. Attempt
  4's reviewers both died on an account limit before running, and rev
  4's central repair — the quadrature step moving out of the tick and
  into the seam — is a design change no reviewer has seen. Each of the
  three prior repairs introduced a new defect the next review caught.
  An attempt-4 review is therefore being run **as an implementation
  check, not as a gate**: it cannot block a ratified release, and a
  defect found now costs less than one found at Gate 4.

**R0420 is FROZEN**; R0418 before it (Gate 5, 2026-08-29, Francesco's approval —
which also confirmed the START carry-forward amendment to spec §3
and ADR D2). Per §11.2 its artifacts are never edited again.
**With it the PAULA PHASE CLOSES.**

### R-b EXECUTED — **R0420 — Keyboard Receive Model** (2026-08-29)

Gates 0, 1, 3 and 4 complete; **Gate 2 PASSED WITH CONDITIONS at
attempt 7** (2026-09-02), after six failures each catching a repair
verified only on the harness path — the last of them a repair that had
been silently reverted by a `git checkout` before commit and shipped as
a dangling declaration over a live deadlock. Attempt 7's reviewer
verified against the compiled binaries; both conditions (an ADR rev-4
history entry, and disclosure of an equivalent mutant) are discharged.
**R0420 awaits Francesco's ratification of D9.7 (the handshake pulse
latch, PROPOSED) and his Gate 5 freeze**, each failure catching a repair verified only on the path
the harness walks. The series: (1) transmitted before synchronizing →
permanent deadlock on the ordinary boot path; **ADR-0034 D9 drafted
and ratified from it**. (2) The deadlock still reproducible — the
sync entry was conditional on a binding D9.1 makes NULL at init;
RESYNC terminal unbound. (3) The sync phase clocked bits but never
established BYTE ALIGNMENT — any boot beyond 1.144 s left the CIA
mid-byte and every keystroke permanently torn; **Francesco closed the
question 2026-09-02, option (a): the phase's completion obligation IS
alignment (D9.4 amended)**. (4) The first alignment mechanism was a
MIRROR of the receiver's phase (§15.6 — two owners), and it drifted
through unbound time and through reset ordering; repaired by ASKING
THE OWNER (`am_cia_serial_phase`). (5) The alignment repair held
~40,000 reviewer scenarios unchanged, but the HANDSHAKE was sampled,
not latched — any pulse narrower than a tick was lost and adjacent
CRA writes deadlocked the keyboard, while three artifacts claimed
node0173's hardware latch; repaired in the owner (`sp_pulse`,
`am_cia_sp_pulse_take`) — **D9.7 PROPOSED, Francesco's to ratify**.
(6) That latch repair had been silently REVERTED before commit by a
`git checkout` during mutation testing, and shipped as a dangling
declaration over a live deadlock; now actually implemented and
committed, with a regression that fails 39 assertions without it.
All rounds recorded in the Release Document. Folder:
`releases/R0420_Keyboard_Receive_Model/`.

- **Gate 0 is a DELTA, not a re-sweep** (`docs/research_delta.md`).
  R0419's record already swept the corpus for the milestone as a
  whole, so R-b records what it consumes from F-KB1…F-KB11 and closes
  only the two questions R0419 handed forward, each with its silence
  verified and pasted. *Whether a delta is legitimate here rather than
  a fresh sweep is an explicit question to R0420's Gate 2.*
- **The supplied spec** (`specs/spec_am_kbd_model.md`, Francesco's)
  is **annotated in place**: written pre-Gate-0, and three statements
  are now settled or superseded — the knob is confirmed rather than
  provisional, `AM_KBD_EV_SPECIAL` contradicts ratified D2 and is
  gone, and the A500 `/KBRST` `[G0]` does not close. §11.1 ranks
  specs above tests, so a stale one is a hazard.
- **The real model** is `src/machine/am_kbd_model.c`, inside
  `aminds_machine`. The golden reference was RETIRED at attempt 2/3
  and is preserved as-supplied under the release's `tests/host/`.
- **Acceptance** — `test_am_kbd_real` (the oracle against the real
  model) and `test_kbd_cia_integration` (the bound path, a guest that
  reads the way DiagROM reads, node0174's worked example end to end).
  The supplied reference was RETIRED at Gate 2 attempt 2/3: it
  predates three ratified D9 clauses and keeping it green had made it
  a mirror; preserved as-supplied under the release.
- **Three defects the oracle could not have found**, all in the
  wiring: init preserving the CIA binding across its memset (garbage
  pointer on a fresh struct); the keyboard never releasing SP after
  transmitting, which made the handshake invisible whenever the last
  data bit was 0 — and `$FD` encodes to `$04`, so the machine wedged
  on the first byte of the power-up stream; and the keyboard
  transmitting the next byte while the guest still held the line low.
  All three fixes are sourced to node0173.
- **A divergence rowed, not modelled away:** under solution B a
  handshake timeout cannot leave the guest mid-byte, so it receives
  the original code whole where node0176 says hardware delivers a
  garbage character. A bound guest collects three codes, not two.
  Owner: the milestone release flow.
- **CC-39** (overflow drop policy — `$FA` ahead of the queue, the
  arriving event dropped; owner: the milestone release flow) and
  **CC-40** (what `/KBRST` does to work in flight; **owner:
  Francesco**, because a departure from the only
adjacent Family-A evidence (node0178's "syncing up any pending transmit
operations") is an Architectural-Authority call under §6.3, not a
convention the release flow may set for itself) rowed. *The model CLEARS the
  queue, the in-flight byte and the pending interrupt — which is a
  stated DEPARTURE from node0178's queue-handling sentence, which DOES
  apply; the ground is conservatism — a code surviving a
  user-requested reset would be a stale keystroke in the reborn
  machine.*
- **Instruments:** `verify` green at **27,336**.

**Both R0419 and R0420 sit at Gate 5 awaiting Francesco's approval**
— R0419 with its Gate 2 conditions all applied, R0420 once its Gate 2
returns. Neither is frozen.

**Next action:** two things, in this order.
1. **R0419 (R-a) — FROZEN Gate 5, 2026-09-02, Francesco's approval**,
   together with R0420 and with the two accessors R0420 added to its
   `am_cia` surface present in its spec §4. R0420 stays the headline
   last-frozen line (higher number, the forward edge); R0419 is frozen
   history alongside it. **The R-a/R-b fidelity core of the Input work
   is complete and frozen.** ✅
2. **The vAmigaTS evaluation release** — Francesco asked for it after
   R0420 completes. R0415's only blocker (licence ABSENT) is cleared:
   Hoffmann added a licence, and on-the-spot verification found it is
   **AGPL-3.0**, not the GPL-3.0 his email stated (the §13 network
   clause and GitHub's own SPDX both confirm AGPL). Adoption is
   recommended in the fetch-not-committed shape; the extraction path
   is the only AGPL-sensitive part and is kept out of the repo. A
   small CIA/TOD pilot with COLOR00-sequence verdicts is the proposed
   first step. This opens as its own release (R0415 is frozen; its V1
   finding is superseded, recorded there, not edited — §11.2).
### FROZEN — **R0422 — Input HAL Bridge** (R-c, 2026-09-02, frozen 2026-09-03)

Host-verified, Gate 2 CONDITION PASS, and **on-hardware UART ingest
validated by Francesco 2026-09-03 — all six checks PASS**.
- The Pi packet decoder (`src/hal/am_input_bridge.c`, platform-neutral):
  byte-wise resync on the `0xA1` anchor, SEQ-gap and detach release-all
  (ascending order, deterministic), version handling — all host-tested
  against the contract's own reference codec (`am_pkt_encode`).
- The shared `include/aminds/am_packet.h` (contract §6 verbatim, for
  R-c and R-d both); the RPi4 driver `kbd_input.c` + non-blocking UART
  RX; the sinks bind to the R-b model.
- **The Deterministic Event Boundary queue (Exec v1.4 §10) is still
  PROPOSED, so NOT built (§6.3)** — the two sinks are its future seam.
- verify **27,358/0**. The bare-metal COMPILE was not run here (no
  cross toolchain; hardware domain) - but the driver COMPILABILITY is
  now guarded: Gate 2 (CONDITION PASS) found kbd_input.c broken (missing
  <stddef.h>, it was in no build at all), and verify now freestanding-
  syntax-checks both driver files host-side. The image link is the first
  line of the validation report, Francesco's.

**Gate 2: CONDITION PASS** (2026-09-02) - one blocking (the driver did
not compile) + four non-blocking, all applied. **Gate 5: FROZEN
2026-09-03**, after the on-hardware ingest table was completed by
Francesco (see the hold-lifted note under R0424 below). *(This entry
used to end in a "Next action: R0422's Gate 2, then R-d" line; R-d
shipped as R0424 and both are frozen, so the pointer is retired rather
than left to disagree with the ledger.)*

### FROZEN — **R0424 — RP2040 Firmware** (R-d, 2026-09-02, frozen 2026-09-03)
Host-verified core, Gate 2 approved, and **on-device USB validation
complete 2026-09-03 — all seven checks PASS**. The second codebase, a separate
tree (firmware/rp2040/). The state machine (Caps Lock LOCKING owned
keyboard-side per node0175; Ctrl-Amiga-Amiga -> a distinct RESET packet,
D3.6) and the packetizer (the contract am_pkt_encode, running SEQ),
proven through the FULL R-d -> R-c LOOP on the host: state machine ->
packetizer -> bytes -> the Pi decoder. The proposal reentrancy bug
(tuh_task in the reset path) is NOT carried - the reset path emits an
event and calls no USB routine. verify **139/139 ctest suites, 0
failed** *(the prior hand-summed 27,369 assertion figure is not
script-reproducible; the release now anchors Gate 4 to the ctest
metric — No Magic §7.2)*.

**KEYMAP LANDED (2026-09-02).** Francesco supplied `am_keymap.h/.c` +
`test_am_keymap.c`; landed, cross-checked, host-green (+1 suite, 28
checks). The supplied file exposes `am_keymap_build`/`am_keymap_modifier`
/`am_keymap_validate`, NOT the seam R-d guessed (`am_keymap_hid_to_amiga`
is gone); `main.c` builds the 256-entry table once and routes modifiers
through the bit mapper (ISO default form factor). As-supplied copies in
`tests/host/`.

**Gate 2 (2026-09-02): PASS WITH CONDITIONS (2)** — independent Opus
review, recommended for Francesco's approval (authority boundary; not a
self-completed gate). Both applied and verified:
- **C1 (medium-high):** the ~100-entry keymap needed its own Gate 0, not
  the spot-check; two boundary issues. *Applied:* full Gate 0
  cross-check recorded (`docs/keymap_gate0_crosscheck.md`) — every AHRM
  text-reachable code matches (40–5F node019B, 60–67 node019C, F0–FF
  specials correctly absent, ISO $2B/$30 node017A). Duplicate qualifier
  codes reconciled (`am_kbd_state.h` aliases `am_keymap.h`, §16.3);
  `am_keymap.c` added to the freestanding check.
- **C2 (medium):** anti-storm test was vacuous — it used a non-qualifier
  key (0x20) that never touches the reset latch, so mutation M3 (remove
  the one-RESET latch) survived. *Applied & reproduced:* a duplicate
  qualifier down-edge guard added — passes correct, catches M3; the
  overstated comment corrected.

**RESIDUAL R0424-KM-1 — owner: Francesco.** The keymap's 0x00–0x3F block
(letters/digits/base punctuation/base numpad) is figure-only in the AHRM
(node019A, rule A-iv-quater) and unverified against a text ground truth;
it stands on its cited RKRM source + the suite's structural invariants.
**Trigger:** verify against the AHRM figure node019A or the RKRM Keymap
Library table at review or during on-device validation (a wrong entry
shows as one wrong key).

**FRANCESCO'S DECISIONS (2026-09-02):** (1) **Gate 2 APPROVED** — the
keymap rides in R0424 as the explicitly-gated scope expansion (not a
separate release). (2) **R0424-KM-1** (the 0x00–0x3F figure-only block)
**to be verified by Francesco in review** — the residual stands, owner
Francesco, that is its resolution path. (3) **R-e POSTPONED** — no
RP2040 (Pico) hardware in hand yet; Francesco will provide a prompt to
run the verifications once he has everything.

**ON-DEVICE VALIDATION, 2026-09-03 (Francesco, at the hardware).** He
ran the R0422/R0424 on-device checks: **6 of 7 PASS** (build, enumerate,
a keypress, the Caps Lock lock, unplug/detach, and the Pi decoding the
whole session with `bad_sync`/`bad_frame`/`seq_gaps` all 0). **The reset
combo was KO: no RESET packet was ever emitted.**

Diagnosis: not the logic — the whole chain re-run host-side emits
exactly one RESET in every ordering — but the **keymap's reachability
assumption**. Right Amiga (0x67) was produced only from HID modifier
bit 7 (Right GUI), and the validation keyboard has no right Windows key
(bottom-right block: AltGr, Fn, Menu, Ctrl). Ctrl and Left Amiga
reached the Pi; the third qualifier could not exist, so the combo never
completed.

**Why the host suite missed it, and the lesson it repeats.**
`test_reset_combo` injected `AM_KEY_RIGHT_AMIGA` straight into the
state machine — an event that hardware cannot produce — so it proved
the latch while assuming the input. This is the **second** defect of
that shape in R0424 (the first: the HID report-diff logic living as
comments inside the untestable `main.c`). Recorded as a standing
lesson: *a seam the host suite reaches only by injecting its input is a
seam the device can still fail at, and the suite's greenness says
nothing about it.*

**Repair (2026-09-03).** `am_keymap.c` gives the Application/Menu key
(HID usage 0x65) the Right Amiga position — the only key in that block
with no Amiga equivalent (AltGr *is* Right Alt 0x65; Fn never reaches
the host) — while Right GUI keeps its mapping, so full-size keyboards
are unaffected. Declared for what it is: an **adapter accommodation for
a PC form factor**, not Amiga ground truth. `test_rp2040_firmware` now
links `am_hid_report.c` + `am_keymap.c` and drives the combo from HID
boot reports through the full chain to the Pi decoder, with Right Amiga
arriving from a key slot; `test_am_keymap` and `test_am_hid_report`
gained their own cases; all three fail on the mutation that removes the
mapping. verify **143/143 ctest, 0 failed**.

**RESIDUAL R0424-KM-2 — owner: Francesco.** The Right Amiga alias is
NOT folded: HID modifier bit 7 and the Menu key both produce 0x67, and
`am_hid_report.c` diffs the modifier byte and the key slots
independently, so on a keyboard that has *both* keys, holding both and
releasing one emits a Right Amiga BREAK while the other is still down.
Left unfolded deliberately — the fold crosses the modifier/key-slot
boundary and would disturb the qualifier-before-key edge ordering the
chord depends on, to repair a case the reference keyboard cannot
produce. **Trigger:** reopen if validation moves to a keyboard with
both keys and a stray Right Amiga BREAK is observed, or if the fold is
wanted on its own merits.

**RE-TESTED AND PASS (2026-09-03).** Francesco re-flashed the repaired
image and confirmed the row: Ctrl + left Windows + Menu produces
exactly one RESET packet, no key storm
(`releases/R0424_RP2040_Firmware/host/validation_report.md`, all seven
checks PASS).

**HOLD LIFTED — BOTH FROZEN (Gate 5) 2026-09-03.** Francesco re-flashed
the repaired firmware and reported the validation reports OK for both
releases. Acceptance is therefore complete on both sides of the wire:
R0424's seven on-device checks and R0422's six on-hardware ingest
checks all PASS, `verify` green at the freeze (**143/143 ctest, 0
failures**). R0419, R0420, R0422 and R0424 are now the frozen Input
releases — the whole keyboard path from a USB keypress to the CIA-A
model exists and is validated on real hardware.

**What the hardware step actually bought.** It found two defects no
host suite had any way to reach, both in R0424: the HID report-diff
logic left as comments inside the untestable `main.c` (the device could
enumerate but never send a key), and the reset combo's unreachable
qualifier. Neither was a fidelity error; both were seams the suite
covered only by injecting their input. This is the standing lesson of
the Input work and it is recorded above under R0424.

### FROZEN — **R0430 — Keymap Reachability Corrective** (opened + frozen 2026-09-03)

Opened the same day both Input releases froze, from Francesco's
question "dove hai mappato il tasto help?". HELP was on HID usage
`0x75` — named "Keyboard Help" in the usage page, present on no PC
keyboard — so it was unreachable exactly as Right Amiga had been hours
earlier. The audit that followed found the numpad `(` and `)` with no
HID source at all (the PC numpad's top row is NumLock `/ * -` where the
Amiga's is `( ) / *`).

**The lesson, third occurrence in two days:** the keymap was verified
exhaustively against the AHRM for *correctness of values* and never
once for *reachability*. A HID usage that matches an Amiga key by NAME
passes every value check and is still untypable. R0424's Right Amiga,
R0430's HELP and the two parens are one defect family, and only the
device found the first one.

**The deliverable is the invariant, not the three entries.**
`test_am_keymap` now requires every A500 raw code to be producible by a
key a PC keyboard actually has — key-slot usages `0x04`–`0x65`, and
modifier bits **0–6 only**. Excluding bit 7 (Right GUI) is the load-
bearing clause: a large class of PC keyboards, the validation keyboard
included, has no right Windows key, so an Amiga key reachable only
through that bit is not reachable at all. With the clause, the
invariant fails on R0424's original defect; without it, it would have
passed it.

Assignments, **Francesco's** (adapter positions, declared as such —
there is no ground truth for which PC key should carry an Amiga key the
PC does not have): HELP → **End**, KP `(` → **Insert**, KP `)` →
**Home**. HELP *moves* rather than gaining an alias, because
`am_keymap_validate` forbids two HID positions on one Amiga code.

Four mutations, each caught (restore `0x75`; remove Insert; remove
Home; remove the Menu→Right-Amiga entry). Files:
`releases/R0430_Keymap_Reachability/`.

**FROZEN (Gate 5) 2026-09-03.** Francesco flashed the rebuilt image and
confirmed all three keys on the board — End → HELP `0x5F`, Insert →
numpad `(` `0x5A`, Home → numpad `)` `0x5B` (`host/validation_report.md`).
`verify` re-run green at the freeze on a **clean checkout of `main` in
a separate worktree** (fresh configure and build, not the incremental
tree the work was done in): **143/143 ctest, 0 failures**.

**A process note worth keeping.** This release was written while
another session held the shared working tree on
`release/r0428-denise-sprites`, so its commit landed on that branch;
it was carried to `main` by cherry-pick from a separate worktree, and
this freeze was done entirely in that worktree so the other session's
tree was never touched. When the R0428 branch merges, the
`releases/R0430_*` files exist on both sides — resolve them in favour
of `main`, which carries the frozen versions.

**REMAINING Input item — R-e (integration + bare-metal validation),
not yet opened.** R0422's driver exists and R0424's firmware feeds it,
but the keyboard is bound into a STANDALONE SMOKE HARNESS on the Pi
(`src/hal/rpi4/main.c`), not into a running Amiga. R-e's scope is the
poll site inside the machine loop and the delivery of Ordered Input
Events at the event boundary; its bare-metal step is Francesco's alone.
It is NOT a blocker for the chipset component order, which continues on
the Denise work.

**CORRECTION 2026-09-03 — R-e is NOT waiting on a ratification, and
this file said it was.** The paragraph above previously read that "the
Deterministic Event Boundary queue (Exec v1.4 §10, still PROPOSED —
§6.3 forbids building it unilaterally)" was in R-e's scope, i.e. that
R-e was architecturally blocked. Francesco asked why a ratification
would be needed, and the authority chain does not support the claim:

1. **The event boundary's architecture is already ratified.**
   **ADR-0034 D2** fixes the whole path, the invariant ("no physical
   input driver directly changes CIA state"), the Ordered Input Event
   kinds {MAKE, BREAK, RESET, STATUS} and the **scanline-boundary
   visibility rule** (reusing ADR-0033's seam discipline). ADR-0034 is
   RATIFIED (rev 4); R0422's own header already cites "ADR-0034 D2
   (ratified)". There is nothing left to ratify for R-e to deliver
   events at the boundary.
2. **Exec v1.4 is advisory, not binding.** Its own Status section says
   it is "an *advisory* input to other Gates, never a binding one" and
   has "no place in the authority hierarchy until an ADR adopts its
   content" (§11.1). "Still PROPOSED in Exec §10" therefore blocks
   nothing by itself.
3. **The cross-core queue is not needed at all yet.** Exec §10's queue
   exists to carry events *from a secondary core*; `boot.S` parks cores
   1-3 in `wfe` and the machine runs entirely on core 0. Building a
   cross-core delivery mechanism now would be architecture nobody
   asked for.

What WOULD require a ratification is moving input onto a secondary core
— new core architecture under §6.3 — and that is not R-e's scope.
**The real reason to sequence R-e after the R0428 branch merges is
mundane: R-e edits `src/hal/rpi4/main.c`, which that branch currently
has uncommitted changes in.** A file collision, not an authority
question — recorded so the next session does not re-derive the false
blocker from the old wording.

### FROZEN — **R0425 — CPU Prefetch Queue (DS-1)** (opened + frozen 2026-09-02)

Francesco's green light ("possiamo proseguire con le altre release?")
with the Input work hardware-held. Next in the component order (before
the Blitter, per his 2026-08-26 standing decision), and NOT
hardware-gated. **The most load-bearing CPU change to date:** it builds
the MC68000 two-word prefetch queue and thereby discharges **S-1** (the
root disclosed simplification — no fetch-ahead) and its dependent
family **X-P1, X-P2–X-P6, X-P8–X-P11, X-P13, X-P15, X-P16, X-C1**
(corrected 2026-09-02 at R0425 Gate 2 C1 — the earlier list was
incomplete and wrongly included DS-3/DS-4; **DS-3 = X-P12 and DS-4 =
X-P14 are non-prefetch and do NOT discharge with DS-1**). Most carry
the standing trigger "bus-trace evidence" — this release is that
trigger arriving as a MODEL; X-P6/X-P16 discharge only partially. The
Blitter needs it because its bus contention depends on *when* the CPU
actually fetches.

- **New CPU state → ADR required** (§6.3, never unilateral); Gate 2 and
  Gate 3 escalate to **Opus** (decided once at Gate 0, per the Gate
  Model Policy). ADR proposed at Gate 2, ratified by Francesco before
  any implementation.
- **Gate 0 IN PROGRESS.** Deviation inventory complete (from our own
  artifacts). The prefetch *bus* behaviour is NOT in the programmer-
  facing PRM (§4.3.1) — it must be sourced from the MC68000 User's
  Manual bus chapters (Family B); that sourcing is the substantial next
  work, deliberately not yet asserted (No Fabricated Knowledge §6.4).
- Files: `releases/R0425_CPU_Prefetch_Queue/` (Release Document PLANNED;
  `docs/research_gate0.md` begun).

**Next action:** R0425 Gate 2 attempt 1 FAILED (bounded remediation — thesis endorsed, family inventory incomplete: B1 blast-radius sweep, B2 SR-refill trigger, B3 X-P16 overclaim, + M1/M2/M3/m1-m4). All conditions applied 2026-09-02; three independent Opus Gate 2 reviews (2026-09-02) ENDORSED the ADR-0035 architecture each time; all conditions across the three (B1-B3, C1-C5, M/m) applied. The recurring miss was the blast-radius sweep (incomplete three times — enumerated a list, then missed the campaign register, then missed the hyphenated 'prefetch-class' in the ledger/covering note); now closed with an exhaustive clean-sweep RECEIPT (research_gate0.md). Zero live false-premise claims remain; the frozen-history hits are dispositioned not edited. **ADR-0035 RATIFIED by Francesco 2026-09-02** ("Ratifico, vai al Gate 3"). **FROZEN (Gate 5) 2026-09-02.** Implemented on a branch, merged to main
at full-green. **Final level-1 model: fresh-consume** — the opcode VALUE
is read at execute via `am_memory_prefetch_read16` (timed resolver,
overlay-honoured, NO bus cycle, always current); the fetch-ahead is a
pure PLACEMENT bus cycle at the instruction tail (value discarded) — the
shift the Blitter needs. Stateless (no new `am_cpu_t` fields). A first
stored one-word lookahead was REPLACED after the **MCL68 real-program
suite** exposed an overlay-dismissal staleness (lookahead read overlay-up
ROM at the tail, next consume overlay-down chip RAM). **X-C1 (STOP)
discharged** to EXACT 4(0/0). **Amends ADR-0015 D13(i)** for the opcode
consume (`check_bus_discipline.sh` updated). **Scope — Francesco's
2026-09-02 decision: level-1 only**; the 2-word-prefetch family
(X-P1/8/9/11/15/16) is an explicit **level-2 residual** (extension-from-
queue / Visual68000), because discharging it at level-1 would double-
count the bus trace and defeat the Blitter goal. Full `verify` green:
139/139 ctest + the MCL68 suite (1,082 assertions, 58 opcode families) +
all structural checks. 11 bus/timing suites re-derived (the declared
churn). Host-side only, no bare-metal step.

**Next action:** the **BLITTER** — next in the component order now that
DS-1 prefetch is done (the placement shift lets the Blitter's bus
contention be modelled against a CPU that fetches where the hardware
does). Inherits the odd free slots $35/$37, the slot-request scalar
question, BLTDDAT's ER class membership, BFD/I-7. New architecture → ADR
→ Gate 2 → Francesco's ratification before implementation.

**R0429 (Denise collisions) OPENED 2026-09-03 — Gate 0 COMPLETE 2026-09-03
(45-node sweep, F-CX1–F-CX6, C-CX1–C-CX5; no figure exists; Opus for
Gates 2–3), Gate 1 (ADR-0039) DRAFTED 2026-09-03, Gate 2 IN PROGRESS
(attempt 1 FAIL with bounded remediation — B1 the D5 site list
enumerated not swept (two live assertions in `test_denise_playfield.c`
and `test_denise_sprites.c`, `am_memory.c` absent from the bounds); B2
the reset window is OPEN so an unprogrammed machine reads CLXDAT =
$0001 from reset, and the two scalars must sit after `den_hist`;
C1 ADR-0031 D6 not D9; C2 C-CX1 is a convention over a silence; C3
attachment × ENSP → C-CX7; C4 the BPU-mask consequence → C-CX6; C5 the
Copper is stopped by the below-$040 offset gate, not the class; C6 the
period's locals, not the buffers, are the inputs; C7 the ADR
annotation targets named and `docs/adr/` swept; C8 the record's
figure sentence; C9 growth vs the compiler's figure; C10 the register
rows closed/opened named — all applied 2026-09-03; attempt 2 FAIL with
bounded remediation: B1 the sweep still incomplete (a phantom pre-R0427
quote; the real second decode-table site; `test_ports.c`'s scoped
READ_EFFECT check; ADR-0028's C-13 rule text; ADR-0032/0033 clauses;
the 168-hit CPU/dispatch "collision" false-positive family now named);
B2 the $0001 reset fact not propagated — the R0428 suite's collision
check goes RED (timed bus cycles tick Denise before the read), the
R0427 suite needs two assertions edited, obligations 1/2/3/7 get
clearing reads and "any in-window period"; C1 the Alternatives' node015B
over-reading; C2 DENISEID is node0060's one read row above $040; C3
C-DS4 re-rowed, not closed; C4 owners/triggers for the two standing
facts; C5 the release document's stale "D8"; C6 three guard comments;
C7 the bound-guard clause — all applied 2026-09-03; attempt 3 PASS
WITH CONDITIONS, zero blockers, eleven text conditions applied: C1
obligations 4/8 need CLXCON programmed / bracketing clearing reads; C2
C-CX3 restated as the colour-clock granularity of read-vs-collision
ordering (the "same-clock race" cannot occur); C3 the sweep's terms
widened (DSKBYTR, read-and-clear, side-effect) and a standing rule —
every edited function's header re-read — plus the read-effect header,
the R0428 suite's header entry and the R0427 suite's header; C4/C5 the
true DSKBYTR "first"/"only class" claims kept as written; C6 the
record's A-iv-ter method shown; C7 residual hits and ADR-0026's F-BP6
DMA-slot "collision" family named; C8 "exhaustive" dropped; C9 the
release document's "displayed pixel" → "in-window period"; C10 the
per-playfield vacuous case labelled a derivation, C-CX8; C11 C-CX1 vs
Annex A.1's rectangle test distinguished) — ADR-0039 RATIFIED by
Francesco 2026-09-04 ("continua", in reply to the ratification summary,
recorded verbatim); Gate 3 COMPLETE 2026-09-04 (Opus, branch
`release/r0429-denise-collisions`, merged 32efb6b); Gate 4 COMPLETE
2026-09-04 (independent verify 28,096/0;
`releases/R0429_Denise_Collisions/tests/host/validation_report.md`);
**FROZEN (Gate 5) 2026-09-04.** Gate 3: the re-run sweep returned 872
hits under the widened command against the 378 recorded (D-1), a third
false-positive family named — the addressing-mode "side effect" (D-2),
eight residual hits left as written (D-3); R-5 untimed bracketing reads
through `am_chipset_custom_read_effect` for the position oracles; R-6
`am_machine_init` vs `am_machine_reset` for the $0001 fact; sixteen
mutations caught. **The Denise phase is complete and with it the chipset
component order; ADR-0028's F-SP11 list is closed; Exec §18.3's one
machine-visible effect lives in the authoritative domain.** The Denise phase's last element:
CLXCON ($098) and CLXDAT ($00E, the window's second READ_EFFECT register)
computed per hires period inside `den_tick` from R0427's planar codes and
R0428's per-channel presence — the machine-visible effect Exec §18.3
placed in the authoritative domain. Release document
`releases/R0429_Denise_Collisions/R0429_Denise_Collisions.md`; record
`docs/research_gate0.md`.

**R0428 (Denise sprites) OPENED 2026-09-03 — Gate 0 COMPLETE 2026-09-03 (156-node sweep, F-DS1–F-DS14, C-DS1–C-DS8, Figure 6-9 opened and its "five clocks" box recorded against C-DN10, the sprite/DIW coordinate relation derived (+65 at Gate 0, corrected to offset 0 at Gate 2 attempt 2), the attached-sprite rule shown to need no overlap test, node0159's cyclic priority case resolved from its own text; Opus for Gates 2–3), Gate 1 (ADR-0038) DRAFTED 2026-09-03, Gate 2 IN
REVIEW COMPLETE 2026-09-03 (attempts 1 and 2 FAIL with bounded
remediation, both remediated; attempt 3 PASS WITH CONDITIONS, conditions
applied) — ADR-0038 RATIFIED by Francesco 2026-09-03 ("Continua", in
reply to the ratification summary); Gate 3 COMPLETE 2026-09-03 (Opus,
branch `release/r0428-denise-sprites`, merged e9f6bcf); Gate 4 COMPLETE
2026-09-03 (independent verify 27,997/0;
`releases/R0428_Denise_Sprites/tests/host/validation_report.md`);
**FROZEN (Gate 5) 2026-09-03.** Gate 3 departure D-1 (a sixth swept
comment site — the Denise block header's reads/writes sentences, which
carry no release number), renderings R-1–R-7, seventeen mutation tests
all caught; a concurrent session had committed R0430 work onto the
release branch (the shared tree's HEAD) — rebased cleanly, recorded.** ADR-0038 (`docs/adr/0038-denise-sprites.md`):
D1 eight converter pairs + a held two-bit latch + a per-period presence
buffer; D3 the sprite phase inside `den_tick` between R0427's steps 5
and 6 (equality match at lores position HSTART — one axis with the
window, offset 0, after attempt 2's B1 — load,
shift once per lores pixel, attach as one four-bit object per pair);
D4 the priority resolver from Table 7-2 and node0159's worked cyclic
case (sprite in front of PFn iff group < PFnP; the playfields not beaten
by the sprite decide, PF2PRI between two; single playfield uses PF2P);
the HAM hold follows the playfield path (C-DS9, ADR-0037 C-DN2 to be
annotated); D5 `den_spr` and the accessor's third pointer; D6 `spr_tick`
< `den_tick` a constraint; D8 bounds and thirteen Gate 4 obligations
(sprite_display.asm as a program, attachment, Figure 7-3, clipping, the
vertical bar, manual mode, C-DS1); C-DS1–C-DS9. **Gate 2 attempt 1
(blind Opus, `gate2_review_attempt1.md`): FAIL with bounded remediation —
architecture endorsed (the attach rule, D4's reproduction of node0159's
cyclic case, the HAM hold on the playfield path); B1 the D8 bounds were
enumerated not swept — eight falsified in-code claims plus
`test_sprite_dma.c`'s header and message added as a witness site, two
dated sites dispositioned; B2 the D1 growth is 1,872 bytes, not 1,864
(`spr_out` omitted), the compiler's figure named the authority; C1 the
step-6 `den_hold` change listed; C2 `den_colour` returns pf1/pf2 — one
spelling; C3 C-DS1's row carries the offset-0/±1 readings and node00B2's
"0 to 447" against it; C4 C-DS9 names node008F's literal counter-reading
and its discriminator; C5 node00C8's "Y value" comparator bullet added
to the Family-B table; C6 sixteen determinism suites, the TU row at
7,090 lines; C7 F-DS11's justification corrected (C-DN10 stands over a
conflict; second trigger added); C8 three obligations added (even-ATT
inert, `den_spr` layout under attach, mid-line BPLCON2); C9 the
`sprites` pointer's reader named (the host harness); C10 the structural
check already asserts the order, the merge is after step 5; C11 the
four-element F-SP11 accounting; O2 the Figure 6-9 halves' paths stated;
O5–O7 folded. All applied 2026-09-03. **Attempt 2 (blind Opus,
`gate2_review_attempt2.md`): FAIL with bounded remediation — attempt 1's
B1/B2 and ten of eleven conditions verified closed (the growth compiled:
1,318,984); B1 the sprite/window offset is 0, not +65: node00B1/node006F
declare one (0,0) axis, node02D2's "Horizontal start * 2 in low byte"
shows chapter 4's 64 is the halved register value, and sprite_move.asm's
bounce limits (POS bytes 64…215) touch the 129…448 window's edges under
0 and run off the line under +65 — F-DS4 re-adjudicated, D3's match is
`p == HSTART`, C-DS1 keeps the ±1 residual, obligations 1 and 8
corrected (positions 192–207; node02D3's limits as a second oracle); B2
C-DS7 had no mechanism — the converters keep shifting across the line
boundary (no clamp, no source for one), obligation 9b added; C1
node006F's disposition → USED, four inherited citations named; C2 three
more claim sites dispositioned; C3 pf1/pf2 = 0 outside dual mode; C4
this paragraph's "steps 4 and 6" → 5 and 6; C5/C6 folded. The model now
adds NO constant. Attempt 3 (blind Opus, `gate2_review_attempt3.md`):
PASS WITH CONDITIONS — zero blockers, attempt 2's items closed on the
merits (offset 0 re-derived independently), the sweep reproduced
exactly; eight text conditions applied 2026-09-03: C1 the outlier's
mechanism corrected (chapter 4 adds a HALVED window offset to the true
sprite axis — the spaceship's POS byte $60 is HSTART 192 = the chapter's
own X; the record's "POS byte halved" explanation withdrawn); C2 the
record's stale "p − 65"; C3 two more claim sites (the `den_colour` "no
sprites in this release" comment; the accessor doc block); C4 ADR-0037
C-DN8's definition gains "+ sprite presence" (annotated; row below); C5
a CTL write mid-shift lets the current sixteen bits finish — Figure
4-13's latch gates only the load; node00C8's "or to the screen" the
recorded outlier — C-DS10; C6 node0071 named among the inherited
citations, node004C removed; C7 obligation 8's numbers explicit (445 vs
448; the vertical 44…243 case as the strongest axis evidence); C8 the
release document's "V = 65, H = 128" qualified.** **ADR-0038 RATIFIED
2026-09-03 ("Continua", his reply to the summary whose only pending
decision was this ratification — recorded verbatim).** Next: **R0429**
(collisions — CLXCON/CLXDAT from `den_spr` and `den_code`), the Denise
phase's last element; then the interlace-timing release. The
Denise phase's second release, opened autonomously after R0427 froze
(the standing rule): sprite serializers and comparators, attach, colours
16–31, fixed sprite priority, the BPLCON2 placements, the merge into the
Display Representation, the DMA-off vertical bar, per-period sprite
presence for R0429. Release document written at kickoff
(`releases/R0428_Denise_Sprites/R0428_Denise_Sprites.md`); kickoff record
`docs/research_gate0.md`. Its Gate 0 must open Figure 6-9 (R0427's
deviation row).

**R0427 (Denise playfield) OPENED 2026-09-03 — Gate 0 COMPLETE 2026-09-03,
Gate 1 (ADR-0037) DRAFTED 2026-09-03, Gate 2 REVIEW COMPLETE 2026-09-03
(attempts 1–3 FAIL with bounded remediation, all remediated; attempt 4
PASS WITH CONDITIONS, conditions applied) — ADR-0037 RATIFIED by
Francesco 2026-09-03 ("Continua", in reply to the ratification summary);
Gate 3 COMPLETE 2026-09-03 (Opus, branch `release/r0427-denise-playfield`,
merged edda771); Gate 4 COMPLETE 2026-09-03 (independent verify
27,801/0; `releases/R0427_Denise_Playfield/tests/host/validation_report.md`);
**FROZEN (Gate 5) 2026-09-03.** Gate 3 departure D-1: a sixth witness
site (`test_timing_master_clock.c`'s whole-chipset "no-op" memcmp —
false from R0427 for every machine, split into the pre-R0427 prefix plus
`den_units` == 880), accepted at Gate 4 and annotated in ADR-0037 D8
with the general fact rowed below; renderings R-1–R-4 annotated; the
three chapter-3 listings ran as real 68000 programs with no missing
instruction; eight test-authoring bugs recorded in the notes.**
Francesco: "continua con Denise" (2026-09-03) after R0426 froze. The
Denise phase is several releases under R0412's F-SP11 partial order;
the kickoff cut: **R0427** the playfield serializer + colour + the
machine's Display Representation (no sprite merge), **R0428** sprite
serializers/priority/merge, **R0429** collisions, interlace timing its
own release — the cut is Gate 0's decision. Release document written
AT KICKOFF this time (`releases/R0427_Denise_Playfield/R0427_Denise_Playfield.md`,
the R0426 B5 lesson); kickoff record `docs/research_gate0.md`. Named for
Francesco: physical display output stays in the Platform Output
milestone; R0427 validates the Display Representation host-side (§34.4)
— the Roadmap's "framebuffer release inside Custom Chipset" alternative
is his call. Exec v1.4 §18.3's publication boundary is Gate 2's
decision; Gate 0 sources the facts. **Gate 0 record
(`releases/R0427_Denise_Playfield/docs/research_gate0.md`): corpus
re-mirrored (the R0414 cache was lost with /tmp); body-text sweep 271 of
745 nodes, all dispositioned (76 USED); chapter 3 read in full; the three
image-only chapter-3 figures (3-12, 3-23, 3-24) opened; seventeen
findings F-DN1–F-DN17 (roster/ECS boundary with the 8362's missing
DENISEID; BPLCON0/1/2 as Denise reads them; the colour table; BPLxDAT's
BPL1DAT-triggered parallel-to-serial load meeting F-BP12's plane-1-last
cell order; 70 ns hires pixels = 4 per CCK; the fetch-to-display 8.5/4.5
CCK offsets rendered as 1.5 CCK after the BPL1DAT landing in both modes,
a labelled inference; the display window; single/dual/HAM/EHB selection;
no-effect bits; mid-line writes; the machine-visible effects — collision
only, planar; priority NOT machine-visible, Exec §18.3 corrected; NTSC's
half clock; the no-data cases); eight Family-B outliers recorded (HAM's
"bit 10", node0068's plane-6 list, Table 3-17's typo, the DIW chip
column, "six bits", …); nine conventions C-DN1–C-DN9; release cut R0427
playfield / R0428 sprites+merge / R0429 collisions / interlace its own;
Opus for Gates 2–3. Every quote re-checked mechanically. Gate 1: ADR-0037
(`docs/adr/0037-denise-playfield.md`) — D1 state (six serializers, a
per-plane 64-bit history with the delay tap 6 + 2·d unifying F-DN7's
latency and BPLCON1 scroll, HAM hold, 32 colours, two 912-entry line
buffers of colour + planar code), D2 34 WRITE registers, D3 the
four-periods-per-CCK engine with the BPL1DAT trigger at two sites, D4
selection (dual/HAM/EHB/single), D5 the Display Representation = the
last completed line, double-buffered, and the option-(b) recommendation
to Gate 2 on Exec §18.3, D6 `den_tick` after `cop_tick`/`bpl_tick`,
before `blt_tick`, D8 exhaustive bounds incl. the static assertion and
the $DFF180 witness move, D10 C-DN1–C-DN10.** Also: ERRATUM 2026-09-03
(8c697c8) — the `blt_tick` call-site comment still stated C-BL18's
unreachable same-CCK first step; corrected, comment only. **Gate 2
attempt 1 (blind Opus, `releases/R0427_Denise_Playfield/docs/gate2_review_attempt1.md`,
committed at 1bbb061 — whose message described this remediation
prematurely; the remediation itself is the following commit): FAIL with
bounded remediation — delay tap, latency rendering, engine placement,
the four colour rules, the window derivation, the two-site trigger and
the Display Representation's shape all endorsed; **the Exec §18.3
publication boundary DECIDED by the Gate: option (b) — rasterize to
colour + planar code in the machine; option (a) rejected because HAM
makes colour depend on the previous emitted colour**, the three Annex
A.1 conditions dispositioned (1 held open for R0429, 2 by construction,
3 dissolved), Exec §18.3's "priority feeds machine state" corrected (for
Francesco to note). Blockers, all applied 2026-09-03: B1 an
A-iv-quater miss — Figure 7-2 exists as node02E2 and the Hard_Pics
inventory is nineteen nodes, not twelve (a `head -12` truncation read
as the corpus; the figure fetched, opened, dispositioned; R0428 told to
open 4-11/4-13); B2 the $180 blast radius swept — four test sites
(agnus_skeleton, sprite_dma's CLASS_NONE probe = a hard FAIL,
machine_interrupts' REG_UNCLAIMED_W and copper's OFF_COLOR00 = silent
rot) plus two stale comments added to D8's bounds, all moving to the
$DFF1F6 reserved-block witness; B3 D3 step 1 rewritten as two cases
with a held output latch `den_out` (the literal reading dropped the
sixteenth lores pixel's second period); B4 the lores listing's window is
NTSC $F4C1 → lines 44–243 (not 44–299), the hires listing's oracle
derived (LOF = 0 branch, BPL1MOD 80 ⇒ odd glyph rows every 4 lines).
Conditions C1 (hires planes 5/6 emergent from the fetch pattern, not a
Denise rule), C2 (line length counted, vpos latched at line start — NTSC
and frame wrap), C3 (accessor lifetime: borrowed until the next line
boundary; the work-item queue is Platform Output's), C4 (D5 rewritten as
the decision; C-DN8 gets a measurement trigger owned by the Platform
Output ADR), C5 (`check_denise_structure.sh` asserts `den_tick`'s place
by name; the blitter check's coverage narrowing recorded), C6 (sweep
invocation with `-i`), C7 ("each display field" restored in F-DN3), C8
(release document status). Observations folded: COLOR mask rationale,
HIRES read at emit, node007A's "PLANE 0" slip, the `den_units` bound,
the HAM listing's 33rd colour write.** **Gate 2 attempt 2 (blind Opus,
`gate2_review_attempt2.md`): FAIL with bounded remediation — attempt
1's B1–B4/C1–C8 verified closed, option (b) CONFIRMED; B1 the hires
oracle had been derived from node02CD's COMMENTS while its DBRA code
writes 401 blocks of 84 bytes → the oracle is now a formula over the
code's layout (a Family-B code-vs-comment outlier added to the
record); B2 the $102/$104 family was unswept — test_bitplane_dma.c's
"NOT claimed … store nothing" assertion becomes the fifth witness site
(turned positive), four false in-code register claims and three scope
statements dispositioned in D8; C1 the reserved block is $1E6–$1FC with
$1FE listed as NO-OP(NULL) (attempt 1's own "$1F0–$1FE" was wrong); C2
R0427 discharges no F-SP11 element — ADR-0028 is not amended or
annotated; C3 D5's argument re-grounded on §19.3/§14.3/§7.2 and the
cross-line HAM hold, the misread Annex A.1 criterion withdrawn; C4
Figures 4-11 and 4-13 fetched and opened (R0428 inherits them), 6-9 a
recorded rule-14 deviation (the viewer's size limit); C5 the first
published line after reset is partial (828 periods) — stated, obligation
11 excludes it. Observations folded: `bpl_tick → den_load` argued as the
first direct cross-engine call (an event, not a fact); the COLOR mask's
determinism argument; `den_hold`'s reset wording; "seven assertion
sites"; F-DN9 annotated; the release document's "DMA-off bar" removed
from the cut; "body text" includes `<title>`. The reviewer also flagged
`CLAUDE.md`'s claim that `~/.claude/settings.json` forces
`effortLevel: max` — the file carries no such key: Francesco's to fix.**
**Gate 2 attempt 3 (blind Opus, `gate2_review_attempt3.md`; the first
launch was cut off by an API session limit before writing anything and
relaunched on the same model after the reset — no fallback model used):
FAIL with bounded remediation — both prior attempts' items verified
closed, option (b) CONFIRMED a second time; B1 the partial first line is
904 periods, not 828: `enter_one_cck` ticks the timing before the
chipset, so hpos 0 of line 0 is the one colour clock no engine observes,
`den_tick` runs from hpos 1 including reset's twenty ticks, `den_units`
is 80 after reset — the false `4·hpos + q` identity withdrawn; B2 the
third claim family (BPLCON0's HOMOD/DBLPF becoming consumed) swept —
the header's BPLCON0 field comment above the macros Gate 3 adds, the
BPLCON0 and DIWSTRT write-case comments, two dated test messages
dispositioned; C1 the hires oracle's boundary moves RIGHT (lines 0–2
tabulated); C2 the Consequences sentence about F-SP11 removed; C3
DIWSTRT/DIWSTOP added to the mid-line-effective set; C4 fifteen
determinism suites; C5 C-DN3 names plane 6's drop in the fall-through
and BPU = 7 → all planes masked (CC-14's mirror); C6 the "until Denise"
sentence is `spr_armed`'s; C7 the release document's status block.
Observations folded: node0060's terminal rows are bit patterns; the
"route plane 1 through the custom write path" alternative rejected;
the PAL buffer tail stale-but-unread; `bpl_vertical_open` already
exists. The reviewer could not open images this session (its image
hook timed out) and verified A-iv-quater structurally; the 6-9
deviation stays recorded.** **Gate 2 attempt 4 (blind Opus,
`gate2_review_attempt4.md`): PASS WITH CONDITIONS — zero blockers; the
904 / `den_units` 80 / hpos-0 facts re-derived independently, all three
claim-family sweeps reproduced site for site, the Gate 0 sweep reproduced
exactly (271/265/257, 76 USED, nineteen Hard_Pics), option (b) confirmed
a third time; six text conditions applied 2026-09-03: C1 the stale
"eleven" suites; C2 DIWSTRT/DIWSTOP in the record's mid-line set and
C-DN1's row; C3 a hires unit is 16 periods; C4 the NTSC 912/908 phase
(vpos 1 long) and the accessor's pre-first-boundary state pinned; C5
node0072's "4.5" prose vs its own 8.5/4.5 arithmetic recorded as a
Family-B outlier; C6 the `am_chipset.c` growth residual carried in the
TU-split row with owner and trigger. Two items the reviewers hand to
Francesco: the amendment to Exec v1.4 §18.3 that the "priority is not
machine-visible" correction implies, and `CLAUDE.md`'s `effortLevel:
max` claim, untrue of `~/.claude/settings.json` (recorded by four
consecutive reviews). The image-read path failed for attempts 3 and 4;
A-iv-quater was verified structurally; the 6-9 deviation stands.**
**ADR-0037 RATIFIED 2026-09-03 ("Continua", his reply to the summary
whose only pending decision was this ratification — recorded verbatim;
the reading follows his two previous ratifications' form).** Next in the
Denise phase: **R0428** — sprite serializers, comparators, ATTACH, the
BPLCON2 placements and the merge into the Display Representation
(F-SP11's first element; its Gate 0 must open Figures 4-11/4-13 — done
at R0427, in the mirror — and 6-9).

**R0426 (Blitter) OPENED 2026-09-02 — Gate 0 COMPLETE 2026-09-02, Gate 1
(ADR-0036) DRAFTED 2026-09-02, Gate 2 REVIEW COMPLETE 2026-09-02 (attempt
1 FAIL with bounded remediation, remediated; attempt 2 PASS WITH
CONDITIONS, conditions applied) — ADR-0036 RATIFIED by Francesco
2026-09-02 ("ok procedi con il Gate3"); Gate 3 COMPLETE 2026-09-03 (Opus,
branch `release/r0426-blitter`, merged 803839a); Gate 4 COMPLETE
2026-09-03 (independent verify 27,613/0, 141/141,
`releases/R0426_Blitter/tests/host/validation_report.md`); **FROZEN
(Gate 5) 2026-09-03.** Gate 3 finding F-1: ADR-0036's C-BL18 Copper
clause ("first step in the MOVE's own CCK") was unreachable — `cop_tick`
claims the slot before dispatching the MOVE and D6 rule 3 forbids the
blitter a Copper-claimed slot; D6 governs, the ADR is annotated in place
(rule 14), the convention's trigger is unchanged. Renderings R-1–R-6 and
bounds departures D-1–D-3 (the `sizeof(am_machine_t)` assertion moved
1,311,416 → 1,311,496; the audio/sprite `dma_slot_taken` write sites)
recorded in the ADR and in `docs/gate3_implementation_notes.md`; five
test-authoring bugs recorded there. D11.1's listings run as register-write
sequences where the CPU does not decode a listing instruction (bounded
substitution, recorded). Francesco's three RP2040 input commits made on
the checked-out branch by his parallel session (c2a1a3d, 6cecb7e,
0b42b38) reached main with the merge — his work, not this release's.** The research record
(`releases/R0426_Blitter/docs/research_gate0.md`) is written under the
Gate 0 protocol: the full-corpus sweep (101 of 745 AHRM nodes hit, every
one dispositioned; 22 chapter nodes read in full; all 13 chapter figures
inventoried, the two image nodes — Figure 6-9 grid, Figure 6-13 block
diagram — decoded and read; RKRM ch. 27 probed, no hardware fact taken
from it; every verbatim quote re-checked mechanically against the
flattened corpus before commit). Thirteen findings F-BL1–F-BL13
(register roster and legend, BLTCON0/1 in both modes, LINE mode with a
derived-and-checked SUD/SUL/AUL decoding, BLTSIZE, pointers/modulos,
shifts/masks/DESC, fill, Table 6-2 + node012A's tick rule shown
consistent, status/enable/interrupt/BFD, priority and the nasty-off
rule, the open-slot rule (blitter takes ANY open slot, odd or even), the
ECS exclusions, Figure 6-13's datapath). Four Family-B conflicts
resolved with the register summary or the executable listing (FCI bit 2
not 3; "x1 modulo 15" is modulo 16; node0128's "AB + ~A" is a typo for
AB + ~AC; node0020's "(2Y-X)" is half-scale). BBUSY sets at the BLTSIZE
write (Fat Agnus, sourced for the A500 from node0005). Ten conventions
C-BL1–C-BL10 declared with owner (R0426/ADR-0036) and trigger. The
inherited items are positioned: $35/$37 are ordinary open slots; the
request scalar becomes one per-CCK "slot taken" scalar written by every
fixed-channel engine + the Copper, read by a `blt_tick` after `spr_tick`,
with a third arbiter predicate; **BLTDDAT does NOT join CC-27** (node001C
says outright "cannot be read by the micro", a sentence DSKDATR's node
never had — CC-27 stays single-member, row annotated below); BFD/I-7
become live. Gate 2/3 escalate to Opus (decided at Gate 0). **Gate 1
draft written 2026-09-02: `docs/adr/0036-blitter.md` (Proposed) — D1
state, D2 decode, D3 AREA datapath (fill verified bit-exactly on
node0122's four words), D4 LINE datapath (Bresenham from the setup
coefficients; A bit as the moving position; texture bit (BSH − k) mod
16, replicated), D5 cycle engine (Table 6-2's template, every step
holds a slot — C-BL1 reversed on node002F/node012B, the record annotated
in place), D6 third arbiter predicate + `dma_slot_taken`, D7 nasty-off,
D8 BBUSY/BZERO/BLIT/BFD, D10 conventions C-BL1–C-BL18 with triggers,
D11 Gate 3 bounds and Gate 4 obligations. One design correction before
Gate 2: the first draft shifted immediate data at use time, against
node012D/node011F ("as soon as it is loaded") — rewritten as a load-time
rotation into presented values `blt_val[3]` (C-BL13). Every quote
re-checked mechanically.** **Gate 2 attempt 1 (blind Opus,
`releases/R0426_Blitter/docs/gate2_review_attempt1.md`): FAIL with
bounded remediation — the slot model, arbiter predicate, priority order,
fill, Bresenham stepper, texture index, template and the C-BL1 reversal
all endorsed; nine blockers B1–B9, ten conditions c1–c10. All applied
2026-09-02: B1 the BLIT interrupt would never have been presented in its
CCK (`blt_tick` last, the derive block before the fetch engines) → the
in-tick `if (changed) derive_ipl` block moves to the TAIL of
`am_chipset_tick`, ADR-0023 D3 unamended (still one call, still after
the CIA streams; annotated); B2 the load-time rotation of immediate A
made Figure 6-4's own alternative wrong → per-channel model: data
registers `blt_adat/bdat/cdat` + hold registers `blt_a_hold/b_hold`, A
re-derived per word with masks and old-word chain whether or not USEA
(node011F "all other operations are still performed", Figure 6-4's
alternative verified on every row), B presented as loaded (the warning's
"1<<4" example), C-BL13 re-cut; B3 rotatebits oracle is bit (15 − d1),
START derivation from simpleline stated; B4 Table 6-2 overclaim
withdrawn — six exact rows, three "- D" flush outliers, six truncated
last words (new C-BL19), the flush's "what the formula prices"
justification was false → smallest departure; F-BL8 "C: 2" → 3; B5 the
Release Definition Document did not exist → written
(`releases/R0426_Blitter/R0426_Blitter.md`, the gap recorded in it); B6
C-BL18 split by writer (CPU next CCK, Copper MOVE same CCK); B7
`dma_slot_taken` owner = the tick, single-writer-per-CCK by slot-class
disjointness, writer set asserted at Gate 4; the denial setter argued as
an inversion of ADR-0015's arrow; B8 CC-24 carried into the ADR (one
extra open odd slot per line to a blit, bounded D11.2); B9 clearmem.asm's
annotated `d1` bug — corrected form run, printed form's effect stated;
c1 BFD gates SKIP as WAIT; c2 pointer citations node011B/node012D, the
19-bit mask from "most significant 13 bits are ignored"; c3 masks on
disabled A = finding; c4 20 registers; c5 btst idiom = compatibility
check, white-box read = probe; c6 `steal_wait` widening is ADR-0027's;
c7 BLTEN/BLTPRI macros; c8 cost sentence; c9 exhaustive Gate 3 bounds;
c10 DESC direction in C-BL13. Corpus re-fetched to the scratchpad (the
session's /tmp was wiped); every ADR quote re-verified against it.**
**Gate 2 attempt 2 (blind Opus,
`releases/R0426_Blitter/docs/gate2_review_attempt2.md`): PASS WITH
CONDITIONS — zero blockers; all nineteen attempt-1 items verified closed
against the artifacts (the reviewer recomputed Figure 6-4's four
candidate rules and all sixteen Table 6-2 rows independently); seven
conditions C1–C7, applied 2026-09-02: C1 simpleline's START sequence is
`ror.l #4` + `swap` (no `and.w #$000f` exists — the ADR had invented
one); C2 clearmem as printed issues a 1024 × 64-word blit (d0's low word
is zero after the two subtractions), not a "(d0 − d1) rows" overrun, and
the footnote is quoted verbatim ("Othwerwise" [sic]); C3 a word's
datapath evaluates after its D-slot consumed the pending value; C4
`blt_cpu_denied` is set after the refused CCK's tick and consumed at the
next CPU-eligible CCK — read/cleared only at eligible CCKs; C5 the stale
sprite slot-map prose ($19 + 4n / $35,$37) added to D11's bounds as a
comment-only fix; C6 the record's node02E0 row said SUD for $F049's bit
3 — SUL; C7 Figure 6-9's footnote marker glyph not asserted (two readers
saw two glyphs), and the accumulator-parity claim scoped to the
documented setup.** **ADR-0036 RATIFIED 2026-09-02 ("ok procedi con il Gate3").** Next:
Gate 3 on Opus
(`gate-new-mechanism-implementation`) within D11's bounds, Gate 4, Gate
5 freeze, push, C-BL1–C-BL19 owners/triggers into this register. *(Prior next-action:)* source the prefetch mechanism
from the MC68000 User's Manual under the two-family discipline, then
draft the ADR for Francesco's ratification. *(Superseded next-action
line follows.)*

**Superseded:** **R-b —
Keyboard Receive Model**,
whose acceptance is `test_am_kbd_model.c` green against the real
model rather than the reference. R-b inherits four things from this
record: the ten-keycode buffer depth (now enforced in the header), the
unsourced **drop policy** to row as a convention, the oracle's **reset
conventions** (node0179 sources the power-up replay; clearing the
queue is a modelling choice), and D3.6's **A500 gap** — which is
Francesco's, not R-b's, to close. R0419's Gate 2 recommends R-b's own
Gate 3 escalate to **Opus** under rule 13, and that R-b's Gate 0 make
that call explicitly rather than inherit it.