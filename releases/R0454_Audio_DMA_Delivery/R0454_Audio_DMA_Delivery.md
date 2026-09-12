# R0454 — Audio DMA delivery: the PWM FIFO fed by the DMA engine, paced by its DREQ

**Status: FROZEN 2026-09-12.** Every pre-declared acceptance item —
instrumented and by ear — is discharged.

| gate | outcome |
|---|---|
| 0–2 | ADR-0056 and three amendments, **fourteen Gate 2 passes** (`docs/adr_history.md`) |
| ratification | Francesco: the base and A1, A2 on 2026-09-11; A3 on 2026-09-12 |
| 3 | implemented on `release/r0454-audio-dma-delivery`; `verify` 29,013 PASS / 0 FAIL on the tree merged with `main` |
| 4 | **every instrumented item PASSES** across four sittings (`docs/gate4_result_a3.md`). A3's binding `rs_step_end` inside 65,508–65,561 on **six readings of six**; capacity **126** ≥ 115 on the DMA path; the DMA re-fetch premise and R-AD3's 64-word FIFO **discharged on silicon**; no fallback, error, stall or watchdog false trip on any boot |
| 4, by ear | **both discharged by Francesco, 2026-09-12.** D8.1, clean: *"ti confermo i toni puliti"*. **D8.7, the sides: "La risposta è SI"** — R0438's ~3 s tone and the scale both on the LEFT channel of the jack, AUD0's documented side. D8.7 had read "not reported" on every boot since 2026-09-11 and is not inferable from a log; it is the last thing this release was waiting for |
| 5 | the ADR cleaned and its fourteen-pass history moved to `docs/adr_history.md`; the superseded "16 words / 144 µs" FIFO statement corrected in the last of its four files; **FROZEN** |

**The one finding worth carrying forward** is A3.1's lead mechanism,
confirmed quantitatively on the last boot: the Kickstart stage read the
first **negative** lead in the project (−8,535 µs), the step dipped
where 35.5 units per millisecond says it should, and the
**lead-corrected** queue `q_dl_dmax5` moved by only **10** pairs against
a bound of 46. The excursion is host timing and not the controller —
measured, no longer modelled.

*(Historical status:)* OPENED 2026-09-11, the day ADR-0024 A1 (R0451) was ratified.
This follows Francesco's standing instruction to open the next release in
the pipeline after a ratification, including a planned release whose
recorded trigger has fired. **Gate 0 COMPLETE 2026-09-11**
(`docs/research_gate0.md`, F-AD1–F-AD15, run on Sonnet per the Gate
Model Policy default; sources stored in `docs/sources/`):
- PWM1 drives the jack through GPIO 40/41 ALT0, and DREQ 1 is muxed to
  PWM1 at reset (PACTL_CS bit 23 = 1).
- A control-block chain that loops back never clears ACTIVE, so the
  channel free-runs a circular buffer.
- `CONBLK_AD` gives the engine's position.
- DMA-Lite channels (7–10) are "intended for low bandwidth peripheral
  servicing".
- The underrun phenomenology changes under DMA (Gate 1 decision, for
  ratification).
- The carried "16-word FIFO" has no datasheet source; the datasheet says
  64 words (R-AD3).

**Model policy (Gate 0's decision, rule 10):** Gates 2–3 on Opus, a new
HAL bus-master mechanism, as R0440 was. *[The revision-1 decisions listed
below are SUPERSEDED by revisions 2 and 3; the ADR is authoritative.]*
**Gate 1: ADR-0056 PROPOSED 2026-09-11**
(`docs/adr/0056-audio-dma-delivery.md`; it amends ADR-0046 D4 and D5's
144 µs rule). It decides:
- a DMA-Lite channel paced by PWM1's DREQ 1;
- 8 segments × 256 pairs, one CB each, with the fresh depth of 36.9 ms
  declared as latency (C-AD1), covering a 32.3 ms wait against G3-F1's
  19.24 ms;
- appends patched in memory, or in the NEXTCONBK register only while
  paused;
- **a self-looping hold CB, so an underrun sounds exactly like ADR-0046
  R1's hold**, with R1 kept;
- the counters and a pre-declared Gate 4 reading;
- the polled path kept as the disclosed fallback.

**Gate 2 attempt 1 (`docs/gate2_review_attempt1.md`): FAIL.** Three
blocking findings: the append protocol in hold recovery, the shared hold
against R1, and four citations. Eight conditions and eleven minors; the
architecture was endorsed.

**ADR-0056 revision 2 (2026-09-11)** re-specifies the protocol:
- per-segment holds;
- publish-then-link in memory, with no pause and no register write;
- the controller observing the whole output queue (an ADR-0052 D3
  amendment, `TARGET_FILL` 2,304, ≈ 41.6 ms latency);
- an arming self-test and runtime fallback;
- the re-init order;
- the mask passed in by `main.c`;
- complete instruments and a pre-declared reading pinned to R0449 boot 2.

The record-side repairs are committed. **Gate 2 attempt 2 (`docs/gate2_review_attempt2.md`): FAIL** on two
citation locators, with nine conditions. The D4/D5 protocol was endorsed,
including by an executable model.

**ADR-0056 revision 3 (2026-09-11)** applies it:
- the prefill at each stage start;
- a two-stage self-test (pacing, then the re-fetch premise) and a stall
  watchdog;
- the recovery bound corrected to ≤ 0.58 ms and counted
  (`dma_late_links`);
- the controller's scale-error argument corrected, and its read protocol;
- the fallback sequence (ENAB, outstanding writes, reset, CLRF), a sticky
  fallback, and the driver recording status for `main.c` to print;
- counter windows after the prime, `fifo_full_seen`, and the `rs_step`
  range;
- the R-PO validity rule (`none` ≥ 136, identical workload) with
  Francesco's capacity-only bar;
- residual owners and triggers.

**Gate 2 attempt 3 (`docs/gate2_review_attempt3.md`): PASS WITH
CONDITIONS**, with no blocking finding. The protocol model was re-run
(450 runs) and the prefill modelled. **Revision 4** applies N-1…N-6 and
n-1…n-7:
- the watchdog's margins;
- the counter window [prime, run end];
- D8.6's validity;
- the prefill to `TARGET_FILL`;
- Kickstart's `rs_step` band reported only;
- the self-test placement;
- the fallback race;
- R-AD3's procedure;
- the register rows written.

**RATIFIED by Francesco 2026-09-11** ("ratifico R0454"), with D9's five
decisions as recommended. Gate 3 on Opus is next. It rebases on R0456's
merge before integrating.

**Gate 3 and host Gate 4 DONE 2026-09-11** (Opus). See
`docs/gate3_notes.md` and `docs/gate4_host_result.md`.
- Host `verify` is green: 172 commands, including the adversarial unit.
- Two target images are staged: R-PO, and Kickstart (R0449 + R0456 +
  R0454).
- **One reported conflict in the ratified text:** D7 watchdog rule 1's
  origin false-trips on D4's legitimate late-entry path (F2).
  - The code keeps rule 1 as ratified.
  - A one-line amendment is proposed, with evidence.
  - Francesco decides it before Gate 5.
- R0456 has not merged. The integration resolutions are in the Gate 3
  notes.

**Why now: the trigger fired twice.** This release is the owner named in the
live register (`HISTORICAL_BOOT_MILESTONE_STATE.md`, "Polled audio
delivery"): "a Platform Output follow-up release with its own ADR — DMA
(DREQ-paced) delivery from the ring to the PWM FIFO, the durable form that
frees the core entirely".
- **2026-09-10, R0453:** the UART TX wait became one more wait the HAL
  feeds by hand.
- **2026-09-11, G3-F1 (R0449 host Gate 4):** a single model step can hold
  the core for ~19 ms. During Kickstart 1.3's boot the Copper holds the
  chip bus for up to 68,241 CCK inside one CPU step. No polled drain can
  run inside a step, so the 16-word PWM FIFO (144 µs at 55,441 pairs/s) *[2026-09-11, Gate 2 attempt 1 C-6: the FIFO is 64 words, ≈ 577 µs (Figure 14 and R0447 boot 2's own data), so 144 µs was 4× conservative; see `docs/research_gate0.md` F-AD4]*
  empties by construction. This is a wait the HAL does not own, and R0449's
  acceptance 7 had to be amended around it.

**Milestone:** Historical Boot. This is a Platform Output behaviour, under
Francesco's ADR-0046 classification rule: presentation choices are
recorded as Platform Output conventions, never as machine behaviour.

**Design owners:**
- ADR-0046 (the HAL audio sink: D3 free-running delivery; D4 the ring and
  the polled drain; C-AO-R1 and its companion rule "every core wait feeds
  the FIFO");
- ADR-0052 (the real-time governor and the ring-fill control loop);
- R0447 (the rate match and the resampler inside the drain).

**Precedent:** ADR-0048 / R0440. A BCM2711 DMA line-copy driver was built
and measured on the target: coherency VERIFY passed, with 0 stalls, timeouts
and errors. It was NOT shipped, because it slowed the display. Its Gate 0
record (F-DM1–F-DM15, the datasheet chapter 4 extract and the firmware
channel mask in `releases/R0440_Display_DMA_Line_Copy/docs/`) and its
unmerged branch (head `e6d3fec6`) are the starting point, not the answer:
a PWM DREQ-paced stream is a different use of the engine from a memory
copy.

## Objective

The PWM FIFO is fed by a DMA channel paced by the PWM's DREQ, from a
memory buffer deep enough that no core-blocking wait of the sizes measured
(up to ~19 ms) empties it. Core 0 then fills that buffer ahead of the
engine at its own pace, instead of every 144 µs. The audible result: the
R0447 scale and Kickstart 1.3's boot play without a gap while the model
holds the core, and `fifo_empty_drains`, or its DMA-era successor, stays
at 0 on paced runs. The machine model does not change.

## Scope

**IN (to be confirmed by Gate 0):** *[2026-09-11, C-8(b): also IN, stated under §28.3 as inseparable from the objective, is ADR-0056 D6's amendment of ADR-0052 D3's observable (the whole output queue, `TARGET_FILL` 2,304). The "stays" below means the control law and its gain, not the observable. Francesco decides it at ratification.]*
- a DMA channel driving the PWM FIFO under its DREQ;
- the output buffer between the drain and the engine: its depth as a
  declared latency, its layout, its cache-coherency discipline, and how
  the producer knows the engine's position;
- the drain's new job: resample from the ring (R0447) into the DMA buffer
  ahead of the engine;
- the underrun policy under DMA (today: hold the last sample);
- the instruments that replace `fifo_empty_drains` and `max_drain_gap_us`;
- the ADR (new, or an amendment to ADR-0046 D4);
- host checks, the target validation, and the R-PO measurement cadence
  (RTF-3: busy + output ≥ 1.15×).

**OUT:**
- any machine-model change;
- the elastic-audio resampler's algorithm (R0447's, unchanged);
- multicore: the DMA engine is a peripheral bus master, and Core 0 stays
  the only core running (the ADR-0048 ratification note);
- the display path.

## What Gate 0 must establish

1. **The sources, under the protocol** (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`;
   the platform's ground truth is the BCM2711 datasheet and the firmware
   interface). Specifically:
   - the PWM's DMA interface (the DMA-control register, its DREQ and PANIC
     thresholds and its enable);
   - the DREQ peripheral number for the PWM instance that drives the
     3.5 mm jack on the Pi 4;
   - the DMA engine's control-block format, the per-transfer DREQ pacing
     (PERMAP, SRC/DEST increment, DEST_DREQ) and a looping control-block
     chain for a circular buffer;
   - how the ARM reads the engine's position;
   - which channels the firmware leaves usable (R0440's channel mask);
   - the physical and bus address rules (R0440's §1.2.3 and §1.2.4
     findings).
2. **The buffer depth,** derived from the measured waits: G3-F1's 19 ms,
   R0447's 3 ms UART line and 1.85 ms mailbox round-trip, and the governor's
   pacing. The depth is stated as a latency, a Platform Output convention.
3. **The underrun behaviour under DMA,** and the instrument that detects an
   underrun.
4. **The coherency discipline** for a buffer the core writes and the engine
   reads (R0440's D4, which VERIFY passed).
5. **The blast radius:** what changes in `am_audio_rpi4.c/.h`, `main.c` and
   `guest.c`; what stays (the ring, the resampler, the ADR-0052 control
   loop, C-AO-R1); what R0453's hook and the mailbox hook become once the
   engine feeds the FIFO.
6. **The dependency analysis and the model policy** (rule 10). Precedent:
   R0440 escalated Gates 2–3 to Opus under rule 13 (a new HAL bus-master
   mechanism).

## Gate plan

- **Gate 0:** `docs/research_gate0.md`.
- **Gate 1:** the ADR, plus this document's acceptance.
- **Gate 2:** blind review.
- **Gate 3:** per Gate 0's decision.
- **Gate 4:**
  - host checks;
  - **target validation by Francesco** in one batched session (the R0447
    scale, Kickstart 1.3's boot with audio live, the R-PO readings);
  - scrutiny of the captures before any claim.
- **Gate 5:** merge, ADR history, register.

**Integration order** *[2026-09-11: R0451 has shipped; R0454 now follows R0449 and **R0456**, which also touches `am_fb_rpi4.c` and ADR-0052, so R0454's Gate 3 rebases on R0456's merge]*: after R0449 and R0451 unless Gate 0 finds no
overlap; R0449's `main.c` and `guest.c` stages are the nearest shared
code.
