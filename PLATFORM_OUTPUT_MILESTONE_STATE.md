# PLATFORM OUTPUT MILESTONE — Persistent State

**Read this file first.** It is the resumption point for the active
milestone. Non-normative: where this file and the Manifest, the Roadmap
or an ADR disagree, **they win** (§11.1) — fix this file.

**OPENED 2026-09-12 by Francesco's instruction** ("apriamo la milestone
successiva"), immediately after the Historical Boot milestone closed with
its objective met. Predecessor: `HISTORICAL_BOOT_MILESTONE_STATE.md`
(closed history, and the carrier of every register row this file does not
take over).

## The objective, from the Roadmap

Roadmap v1.4, §Platform Output: **"Make the reconstructed machine seen and
heard."**

## What this milestone is NOT starting from zero

Stated first, because it changes what the milestone is for. The Roadmap
wrote this section in August, when `src/hal/rpi4/` held "boot, MMU, UART0
and the guest loader" and nothing else. Since then **most of its items
shipped inside the two milestones that ran in the meantime**:

- **display**: R0436 (the VideoCore framebuffer bring-up), R0440 (the DMA
  line copy), R0442 (the colour LUT), R0444/R0456 (the real-time governor
  and presentation coherency, ADR-0052 and its A1);
- **audio**: R0437/R0438 (the HAL audio sink and the PWM device), R0447
  (the rate match), R0453 (the drain in the UART's wait);
- **input**: R0419–R0424 (the keyboard path, ADR-0034);
- **measurement**: R0460 (the PMU instrument and the declared layout
  policy).

The machine is already seen and heard, on the board, in Francesco's own
sittings. **What remains is the part the Roadmap named and nobody has
done, plus the debts those releases left behind.**

## The remaining scope, as it actually stands

1. **The display fidelity ADR the Roadmap named and did not decide.**
   Roadmap §Platform Output: *"Mapping 320×256 PAL onto a modern HDMI
   output is a **preservation decision**, not only a technical one …
   Integer scaling, aspect ratio, scanline treatment and frame pacing are
   all choices about what is being preserved. **Named here, not decided
   here.** It needs an ADR of its own, owned by the first display
   release."* Frame pacing was settled by ADR-0052; **scaling, aspect ratio
   and scanline treatment are still undecided**, and today's output is the
   raw 912×313 field. This is Francesco's preservation call, not a
   technical default.
2. **R0454 — the audio DMA delivery. Its parking trigger has FIRED with
   this opening.** The release is ready: ADR-0056 A1/A2/A3 ratified, Gate 3
   done and green on `release/r0454-audio-dma-delivery` (`ef8a79de`). It
   needs **two target boots** and its Gate 5. The known risk is recorded
   below: D8.6 binds at capacity ≥ 115 with a 6 % margin, against a 6.3 %
   image-level variance that R0460 measured and did not remove.
3. **The debts below**, each already carrying an owner and a trigger.

**Nothing else is scheduled.** Per Francesco's instruction of 2026-09-12,
work that serves no objective is not produced: the rows below are
triggers, not a queue.

## Release ledger

| release | scope | state |
|---|---|---|
| **R0454** | Audio DMA delivery — the PWM FIFO fed by a DREQ-paced DMA-Lite channel (ADR-0056) | **INHERITED, PARKED → its trigger FIRED 2026-09-12.** Ratified and implemented; awaiting two target boots and Gate 5 |
| **R0461** | The display fidelity mapping — what is presented, and in what shape (ADR-0058) | **OPENED 2026-09-12.** Gate 0 revision 3; **ADR-0058 revision 3 PROPOSED**. The decision, after a deep investigation overturned the first draft: present only the normally visible window (640 periods × 256 lines), at **1:1 — square — which is the pixel aspect Commodore published for PAL lores (44/44)**, in a **640 × 512** framebuffer where horizontal is 1:1 and vertical ×2, so the platform layer neither invents nor discards a pixel inside the window; no scanline simulation. 1.0667 is refuted by the AHRM's own border sentence; ≈ 1.040 is recorded as the physical alternative. Cost 1.16×, read as a **bar check** on the existing R-PO stage in **one extra boot** of the sitting R0454 already needs. Gate 2: attempt 1 FAIL, attempt 2 FAIL (both documentary; the decision endorsed), attempt 3 PASS WITH CONDITIONS — all applied. **ADR-0058 RATIFIED by Francesco 2026-09-12 ("ratifico")**; **Gate 3 COMPLETE 2026-09-12** — the four window constants authored once on the machine side, the 640 × 512 request derived from them, the crop in the shipped sink and in BOTH replica sinks, the bands stage's new appearance (seven stripes, not eight) written down before the sitting, `test_display_window` (13 checks) against the model's own gate and `check_display_window_spelling.sh` (mutation-tested) both inside `verify`; `verify` 29,012 PASS / 0 FAIL, cross build 0 errors, boot-image check all PASS; six ratified passages annotated in place. **AWAITING its one extra boot** inside the sitting R0454 already needs, then Gate 4 and Gate 5 |

## Register — the rows this milestone owns

Carried verbatim from the Historical Boot register at closure, with their
owners and triggers unchanged. Rows owned by other tracks stay in that
file until the milestone that owns them opens.

| item | class | disposition |
|---|---|---|
| **The R-PO measurement stage re-implements the shipped display sink** (`src/hal/rpi4/main.c:238-265` and `:275-308`: `efficient_on_line` and `lut_on_line` are replicas of `fb_on_line`, and `+lut+audio` — the figure ADR-0056 D8.6 binds on — runs through the replica). Every change to the shipped sink therefore has a second site that no test couples to it (§14.2, §16.3). **R0461 caught it once**: under a 640×512 grant the replicas would have drawn the wrong rectangle and read ~30 % cheaper, passing the bar on a path the release does not ship | residual, structural, 2026-09-12 | trigger: any further change to the shipped sink's draw path, or a capacity reading whose configuration cannot be shown to implement the shipped geometry. Owner: Platform Output. It is not R0461's to fix (§6.5) |
| **C-PC1 — the clear colour is black** (ADR-0052 A1.2, R0456): everything outside the model's output is black | convention, R0456 (shipped 2026-09-11) | trigger: a stage that needs a border colour instead; owner: Platform Output |
| **A1.4(b) — the Normal-NC framebuffer mapping, the alternative to the per-field clean** (ADR-0052 A1.4(b)) | deferred alternative, R0456 | trigger: A1.3's binding bar failing on a later image, or a later R-PO reading whose clean's attributed share exceeds 0.02× (R0456 boot 2 read exactly 0.02×); owner: Platform Output |
| **The scan-out reads RAM** (an inference verified on the board three times: R0436 F-TGT2, R0449 boot 3, R0456 boots 1–2; the datasheet states the uncached bus alias, not that scan-out ignores the ARM caches) | dependency, R0456 | observable: the raw allocate word printed every boot, and `am_fb_rpi4_init`'s alias check (bus>>30 = 3); trigger: that check failing, a changed allocate word, or a streak reappearing; owner: Platform Output |
| **The step-granular field boundary** (ADR-0052 A1.6): a model step can cross the frame boundary and put rows of the next field into the half about to be presented. In steady state (`max_step_cck` ≈ 93–97, under a 227-CCK line) it is at most a one-line tear; a G3-F1 Copper-held step (68,241 CCK) can carry about 300 rows | residual, pre-existing, recorded R0456 | trigger: a tear observed at the frame boundary, or G3-F1's rows changing the step length; owner: Platform Output with G3-F1's owner. **Candidate cause of the pre-hand artefacts Francesco reported at R0454 boot 3 (2026-09-11) — under investigation** **R0458 (ADR-0027 A1, FROZEN 2026-09-11): the G3-F1 300-row case dissolves for the Kickstart boot (the longest step is about 1.1 lines); the one-line steady-state case remains. The pre-hand artefacts it was a candidate for were CC-18's.** |
| **The image's layout costs up to ~7 % of R0375's speed — ANSWERED 2026-09-12** (`research/Target_Speed_Variance/reading.md`, seven boots by Francesco). The board is exonerated: the control read 11.058 s twice, to the millisecond, six boots apart, and `throttled` 0x0. The model is exonerated: identical step and CCK counts in all seven. The cause is the image: `-falign-functions=64` on identical source costs **+6.90 %** (3.410× → 3.190×), while displacing all code by 1 or 2 KiB is neutral (0.004× spread) — so it is not where the code sits but how the hot functions sit relative to each other, the A72 I-cache and branch-predictor aliasing the plan named. The day's Kickstart-image slowdown, 3.212× against 3.410× on the same source in another build configuration (+6.16 %), is the same phenomenon: a supported hypothesis, not yet attributed to a counter. CONSEQUENCE: every performance figure carries an image-level uncertainty of about 7 % until a layout policy is chosen by measurement; `-falign-functions=64` is not it, it is the worst reading of the sitting | answered observation → owner release opened, 2026-09-12 | trigger: FIRED and dispositioned. **OWNER RELEASE R0460: FROZEN 2026-09-12.** Its sitting attributed the variance to the **branch predictor** (0.23 % against 0.74 % mispredicted, the only counter of six that moves) and found no surviving candidate, so the policy is C0 declared and **the ~6.3 % image-level variance stands**. The row therefore stays OPEN as a standing uncertainty on every cross-image performance figure. Owner: Platform Output. Triggers: a binding capacity or RTF reading within 2 % of its bar; or a release whose objective actually requires the variance removed — **not** curiosity: Francesco's instruction of 2026-09-12 is that tests and images which serve no real objective are not produced |
| **R0454 — F2: ADR-0056 D7's watchdog rule 1 false-trips on D4's legitimate late-entry path** (R0454 Gate 3; the fallback is sticky, so one false trip turns a boot polled). The code keeps the ratified rule; Amendment A1 (rule 1 timed from the first sighting of the re-linked hold) PROPOSED 2026-09-11, revision 2: Gate 2 attempt 1 FAIL (B-1, one citation; the decision endorsed), attempt 2 FAIL (V-1, one locator), attempt 3 PASS WITH CONDITIONS (c-1 applied); **RATIFIED by Francesco 2026-09-11 ("Ratifico e aspetto le nuove versioni per Pi")** | conflict, blocking R0454's Gate 5 | trigger: the Gate 3 addendum (A1.3's ten items: the seven-line diff, T8(b) re-based, the late-entry and no-re-fetch stall cases, the mutation set). **On the board a `fallback=stall-rule-1-hold` line cannot tell F2 from a genuine stall:** on a pre-A1 image (the session's boots 3 and 4) it VOIDS that boot's DMA reading, which is re-taken on an A1 build (A1.3); owner: R0454 |
| **R0454 — rule 2's timer origin is read before its register reads** (ADR-0056 A1 Gate 2 m-6: `r2_since` is the caller's `now`, taken before the `CONBLK_AD`/`TXFR_LEN` reads, which are themselves read non-atomically; the order F1 corrected for the self-tests and A1 adopts for rule 1). It produced rule-2 false trips only under deliberately unphysical simulation jitter (up to 400 words of engine motion inside one register read); on the board the skew is sub-µs against the 2 ms threshold, so it is not a target defect. Aligning it is a D7 rule-2 change, Francesco's to open | residual, 2026-09-11 | trigger: any `stall-rule-2-segment` fallback on the target, or any change that puts work between the producer's timer read and the watchdog's reads; owner: R0454 while open, then the Platform Output track |
| **R0454 — the DMA re-fetch premise** (ADR-0056 D4): a self-linked hold CB is re-fetched from memory at every transfer start (sourced by the letter of the datasheet; not yet observed on silicon) | VERIFY, 2026-09-11 | trigger: R0454's Gate 4 session (reading D8.9, the self-test's recorded result); owner: R0454 |
| **R0454 — R-AD3, the PWM FIFO depth** resolved to 64 words (Figure 14, §8.1, R0447 boot 2's 34 pairs per refill) pending a direct timing | VERIFY, 2026-09-11 | trigger: R0454's Gate 4 session (D8.10: time `EMPT1` after `ENAB` = 0 with the FIFO full; expect ≈ 577 µs); owner: R0454 |
| **R0454 — the PWM DREQ/PANIC threshold semantics** (fill level or free space; §8.6 silent) and **alternative (K)** (`PANIC_PRIORITY`) | open question, 2026-09-11 | trigger: R0454's Gate 4 session (`fifo_full_seen`), or `fifo_empty_seen` > 0 on any DMA run; owner: R0454, then Platform Output |
| **R0454 — waits longer than the protected interval (27.7 ms), the polled fallback's conservative 144 µs rule, the last partial segment of a run** (ADR-0056 D9) | residuals, 2026-09-11 | triggers: `dma_hold_episodes` or `dma_late_links` > 0 after the prime, or `max_producer_gap_us` > 23 ms; any fallback observed on the target; a stage whose last 5 ms of audio matters; owner: Platform Output |
| **R0454 — a pre-declared window bound for the elastic controller is missing** (ADR-0056 A3, RATIFIED 2026-09-12): D8.5's window is reported, not bound, because its extremes measure two things the criterion never meant — the host's per-field lead jitter (35.5 `rs_step` units per ms of lead, the controller sampling the queue at the field's compute-and-flip end) and the tail of D6's settle from each stage's start state. Magnitudes seen, all from-5 s: lower (lead) scale 65,456 and 65,460, R-PO 65,408, Kickstart 65,043 (reported only); upper (settle) scale 65,528 and 65,529, R-PO 65,623 from its over-full start, Kickstart 65,522 | residual, 2026-09-12 | trigger: at the A3 re-read, zone 2 or zone 3 of `q_dl_dmax5`'s pre-declared reading (any value above the correct-run bound of 39 pairs, 46 on Kickstart) — the owner then investigates before any bound is set; zone 1 instead supplies the measured reference the bound is derived from; and the next Platform Output audio release opens with this row in scope. Owner: the next Platform Output audio release (C-AD1's owner) |
| **Branch-target alignment is the untried family** (R0460's sitting, 2026-09-12): the variance is a branch-prediction effect, and the two candidates that would test it directly — `-falign-loops` and `-falign-jumps` at larger values — were dropped at Gate 2 because Gate 0's static test found no support for an *instruction-cache* mechanism. They remain unmeasured, and they are the family the counters now point at | open question, 2026-09-12 | trigger: only a release whose objective needs the 6.3 % back — a binding bar missed by less than that, or a milestone that runs out of headroom. It is NOT scheduled: per Francesco's instruction of 2026-09-12, a sitting that serves curiosity rather than an objective is not spent. Owner: Platform Output |
| **The output's pitch carries host timing, on both delivery paths** (ADR-0056 A3.1, 2026-09-12): the elastic controller samples the whole queue after the field's compute and flip, so each field's step carries that field's lead at 35.5 units per ms. About 0.16 % for one field on R-PO, and about 0.72 % at each Kickstart status print (65,043 against 65,512); Paula is silent there today. Removing the term at source (sampling at a fixed lead, or lead-correcting the observable) changes a validated behaviour on both paths and is its own release under §28.3 (ADR-0056 A3 alternative (g)) | residual, 2026-09-12 | trigger: a tonal stage with in-run prints or a long in-compute wait; a pitch wobble heard on any stage; or zone 1 at the A3 re-read, which establishes the term on silicon. Owner: the next Platform Output audio release |
| **R-PO's paced run starts over-full** (ADR-0056 A2.1's hypothesis, quantified by A3.1): the ring is not re-primed after the capacity run, so the paced run drops pairs at its start (boot 4 `ring_dropped=280`, boot B 194) and its window's upper extreme sits above R0447's band, 65,623 against 65,561 — the clamp value 66,847 at the prime decaying by D6's law | residual, 2026-09-12 | trigger: any window bound made binding on R-PO (the row above), or a click heard at the start of R-PO's paced run. Owner: the next Platform Output audio release |
| **The 16-word / 144 µs PWM FIFO statement** survives as fact in `guest.c`, `main.c`, `am_audio_rpi4.h`, `am_fb_rpi4.h` (the FIFO is 64 words) and in `CUSTOM_CHIPSET_MILESTONE_STATE.md` (closed; left unedited) | blast radius, 2026-09-11 | trigger: R0454's Gate 3 (all four source files are in its list); owner: R0454 |
| **The elastic line's `final_fill` is read AFTER ~310 UART characters** (R0449 boot 2, 2026-09-11): since R0453 the drain runs inside every UART TX wait, so the ~27 ms of printing between the paced run's end and the read drains ~1,500 pairs: boot 2 read 424 where R0447's boots read ≈ 1,850 — a method bias, not a regression (`releases/R0449_Kickstart_Cold_Start/docs/gate4_target_boot2.md`) | instrument residual, 2026-09-11 | trigger: R0454's Gate 3 (ADR-0056 D6 redefines the audio counters), or any earlier release that reads `final_fill`; owner: R0454 — sample the fill at the run's end, before any print |
| **The interlace field-to-rows hand-off (ADR-0052 D6 C4)** — its owner was the Historical Boot milestone, which CLOSED 2026-09-12 with the item still open, so it would have had none. R0461 (ADR-0058 D3) moves it to Platform Output and narrows it: 640 × 512 is already the interlaced window's own size, so the decision becomes "write the odd field's lines to the odd rows the progressive case duplicates", not "choose a vertical scale" | deferred decision, re-owned 2026-09-12 | trigger: real interlaced software (unchanged). Owner: Platform Output |
| **`tools/check_rpi4_boot_image.sh` reports FAILs — and one VACUOUS PASS — when the cross toolchain is not on `PATH`** (found at R0461's Gate 3, 2026-09-12): `readelf`/`nm` missing gives three FAILs that look like image defects, and the floating-point/SIMD check greps EMPTY `objdump` output and passes. A vacuous pass is the dangerous half: it is the check that guards against a trap on real hardware. The script does not verify its own tools exist | instrument defect, 2026-09-12 | trigger: the next release that runs this script, or any use of it in CI. The repair is small (fail loudly if the tools are absent) but it is not R0461's, §6.5. Owner: Platform Output |
| **R0460 left `verify` failing and did not notice** (found and REPAIRED at R0461's Gate 3, 2026-09-12): `main.c` prints `AMINDS_IMAGE_NAME`/`AMINDS_IMAGE_CONFIG`, defined only inside the rpi4 CMake scope, while `tools/check_rpi4_driver_syntax.sh` compiles `main.c` outside it — so the target failed with `'AMINDS_IMAGE_NAME' undeclared` from that commit. Repaired by supplying both macros to the syntax check alone, with a value (`"syntax-check-only"`) that is visibly not an image name, so a real image built without them stays a defect | process finding, closed 2026-09-12 | trigger: FIRED and repaired. The practice it points at stands: a release that changes a source file compiled by `verify` runs `verify`. Owner: closed |
