# ADR-0049 — The Pi 4 framebuffer goes 16-bit (RGB565): halve the store bandwidth the display cost is bound by

- **Status:** **RATIFIED by Francesco, 2026-09-07** ("ratifico"),
  D1–D8 as they stand after the blind Gate 2 (Opus, PASS WITH CONDITIONS
  — 0 blocking, 3 conditions, 5 minor, all applied;
  `releases/R0441_Display_16bpp/docs/gate2_review_attempt1.md`): the
  RGB565 mapping re-derived lossless, every mailbox citation carried, the
  model untouched, amendment discipline as ADR-0047/0048. Real-time
  execution is Historical Fidelity (Manifest §4.5.1) and the authority
  over it is his (§6.3; Preface). **R0441's Gate 3 opens; Lever B's
  representative-guest charge (D6) opens in parallel.** At Gate 5 the
  review history moves to `docs/adr_history.md` and this header is
  cleaned.
- **GATE 5 CLOSED — R0441 NOT SHIPPED (Francesco's decision 2026-09-08, "non
  spediamo R0441").** The release is IMPLEMENTED, MEASURED, NOT SHIPPED (as
  R0439/R0440): the branch `release/r0441-display-16bpp` is kept, not merged;
  the shipped sink stays 32-bpp XRGB8888. The D4 failure branch fired robustly
  (1.13× vs the ≥1.20× gate — a 7-point miss, far larger than the 2-point
  validity-floor shift, so it fails at any honest baseline; the floor
  technicality is moot). The **validity-floor mis-anchoring** (my error: an
  absolute floor pinned to the 32-bpp image's 125, when it should be a
  same-session relative floor) is **RESOLVED going forward** — ADR-0050 D4
  (R0442) adopted the corrected form (a relative floor + throttled=0x0 gate, no
  cross-image absolute), which target-validated cleanly. R0441's lasting value
  is its NEGATIVE result: it refuted byte-proportionality and triangulated the
  per-pixel-work cost, which led to R0442 (the colour LUT, SHIPPED, +1.19×).
- **TARGET RESULT (2026-09-08) — D4 failure branch FIRED (see the Gate 5 close
  above).** The board granted depth 16 cleanly
  (`pitch=1824 order=RGB`, bands correct, no swap); the R-PO stage read
  `none`=123 (flat, cool, throttled=0), `+fbeff`=114, **`+fbeff+audio`=113
  (1.13×)**. The ship gate (D4, `≥ 120`) MISSES by 7 points → **R0441 not
  shipped**; the shipped sink stays 32-bpp XRGB8888. **The byte-
  proportionality hypothesis is REFUTED** (D4's failure branch and this
  ADR's own "Future implications", exactly as pre-declared): 16-bpp display
  erosion (+7.7%) ≥ 32-bpp's (+6.8%) — halving the bytes did not reduce the
  cost, so the cost is per-pixel WORK on Core 0, not byte bandwidth. Two
  items are Francesco's, carried to him now (they are why this stays
  RATIFIED-not-yet-closed): **(a)** the D4 validity floor is technically
  VOID because `none`=123 < 124 — but 123 is R0441's own benign code-layout
  shift (cool, flat, not thermal), so the floor was mis-anchored to the
  32-bpp image's 125 and should have been relative; **I own this error and
  do not reinterpret the floor after the fact to escape the void**; the
  formal close and the floor-definition fix are his. **(b)** the D5 rule
  reads on a void/failed measurement, so it is not applied unilaterally.
  Capture: `releases/R0441_Display_16bpp/tests/target/01-R0441_target.log`;
  synthesis: `research/Platform_Output_Cost/findings.md` (the colour-LUT
  redirect the triangulation points to).
- **Date:** 2026-09-07.
- **Release:** R0441 (Platform Output — the 16-bpp framebuffer). Gate 0
  record: `releases/R0441_Display_16bpp/docs/research_gate0.md` —
  F-16-1…F-16-5.
- **Discharges:** the first presentation-side lever ADR-0047 D5 named
  for Q-DN-COST ("16-bpp evaluated first, presentation side, before the
  model side is touched"), and Francesco's decision of 2026-09-07 to
  take **Lever A first** for the three reasons in
  `research/Platform_Output_Cost/lever_comparison.md` (§7.3 fidelity
  first; it is the lever D5 already names first; it buys the real number
  cheaply).
- **Amends, in place and dated:** **ADR-0044 D4** (the chosen depth:
  32-bit XRGB8888 → 16-bit RGB565, and its VERIFY list gains D2's items)
  and **ADR-0044 D5** (the colour mapping: the 4→8 `c|c<<4` expansion →
  the 4→5 / 4→6 bit-replication expansion of D1). D5's geometry
  (units→columns, vpos→rows, progressive — *woven under LACE since R0488,
  ADR-0058 A2, 2026-09-23*), the host mock as the Gate 4
  boundary instrument, and single-buffering + the deferrals (ADR-0044 D3)
  are **unchanged**. The board-agnostic boundary `am_display_sink.h` is
  **untouched** — this changes the Pi 4 framebuffer's own pixel format,
  nothing the model sees.
- **Ground truth:** the firmware mailbox property interface (Set depth
  0x48005, Set pixel order 0x48006 — BGR/RGB; stored under R0440's
  `docs/sources/`), and arithmetic; the measured display cost
  (`findings.md`) and the lever comparison.

## Context

RTF-3's target is busy + output ≥ 1.25×. Measured on the reference
config: busy `none` 1.25×, busy + output 1.16× — a ~6-7% erosion, and
the R-PO measurement showed it is **memory-bandwidth-bound** (the
efficient batchable fill cost the same as the naive per-pixel one). Two
ratified recovery levers were spent as regressions: R0439 (D2, Denise
fast path) and R0440 (D3, the DMA line copy — routing the bytes through
a DRAM-backed staging buffer made it *worse*, the traffic crossing DRAM
twice). E1 was closed. The two remaining levers were compared
(`lever_comparison.md`): **Lever A**, 16-bpp — halve the framebuffer
bytes on the direct draw, zero fidelity exposure, projected ~1.20×; and
**Lever B**, Denise's in-window per-CCK cost (Q-DN-COST) — the largest
item but the riskiest work in the project, and its measured target sits
on a degenerate (uniform-playfield) guest. Francesco chose A first.

## Decisions

### D1 — The colour mapping: 12-bit 4:4:4 → RGB565 by bit replication

The Display Representation's 12-bit colour (4 bits per channel) expands
to RGB565 (R:5, G:6, B:5) by replicating the high bits into the vacated
low bits — the 4→8 `c|c<<4` expansion of ADR-0044 D5 generalised to 5
and 6 bits, the exact expansion stated so it is not magic (§7.2):

```
r5 = (r4 << 1) | (r4 >> 3);
g6 = (g4 << 2) | (g4 >> 2);
b5 = (b4 << 1) | (b4 >> 3);
pixel16 = (uint16_t)((r5 << 11) | (g6 << 5) | b5);
```

`0x0 → 0`, `0xF → all-ones` in every channel; monotonic and injective
(not perfectly even — the 4→5 output set is {0,2,…,14,17,19,…,31}, a
step of 3 at the midpoint and 2 elsewhere — but even spacing is not the
property that matters; m-3). **Lossless for OCS (F-16-2):** the
per-channel expansions are injective and pack into disjoint bit fields
(R 15:11, G 10:5, B 4:0), so the 4096 OCS colours map to 4096 distinct
RGB565 values — no colour is lost or merged, and the panel never showed
more than OCS anyway. This is why Lever A carries no §7.3 fidelity cost.
A new function `expand_12_to_rgb565` is added; the draw path selects it
and a **2-byte store at stride `x*2`** when the granted depth is 16, and
keeps `expand_12_to_xrgb8888` and the **4-byte store at `x*4`** for the
fall-back-to-32bpp path (D2) — both expansions and both store widths
remain, chosen on the granted depth, never one hard-coded. The
arithmetic is asserted host-side (D3).

### D2 — Depth 16 requested; the granted format re-verified on the board (ADR-0044 D4's list, extended)

The sink requests **depth 16** (Set depth 0x48005) and pixel order (Set
pixel order 0x48006). Three things the firmware DECIDES are a bring-up
VERIFY (Francesco's, §34.5), exactly as R0436's 32-bit depth and
byte order were:

1. **The granted depth**, read back — Set-depth "may be the previous
   depth or 0 for unsupported". Gate 3 must **capture the granted depth
   word from the mailbox response into `am_fb_rpi4_t`**, not echo the
   request constant (today `fb->depth` is set from the request,
   `am_fb_rpi4.c:307`; only the pitch is genuinely read back — and D3's
   "the format is a struct fact" needs the depth to be one too). If the
   granted depth is not 16, the sink **selects the 32-bit XRGB8888
   expansion and the 4-byte store** (the shipped behaviour today),
   records it on the UART, and the R-PO measurement for R0441 is void (a
   new session).
2. **The granted pitch.** The natural pitch at 912×16bpp is **1,824
   bytes** (912×2). The draw path uses the *granted* pitch, never
   `width×2`; the whole-framebuffer flush is over `height × pitch`, so a
   pitch that is 16-aligned but not 64-aligned is harmless for the
   direct draw (no per-row cache-line dependency; the DMA path that
   would have cared is not shipped). Printed and confirmed.
3. **The in-memory byte/bit order.** R0436 found the firmware laid R in
   the LOW byte at 32-bpp despite a request for pixel order RGB; the
   analogous 16-bit question — RGB565 vs BGR565, R in bits 15:11 or 4:0
   — is settled ONLY by the eight-band capture (a red band showing blue
   is the R/B swap, R0436's own tell). The sink ships the D1 packing and
   a one-line `#define` selects the swap if the board demands it, as
   R0436's byte order was a one-line fact.

### D3 — The Pi 4 framebuffer's format contract is updated; the boundary and the host mock are not

`am_fb_rpi4.h`'s documented format contract changes:
`AM_FB_RPI4_REQ_DEPTH 32u /* XRGB8888 */` → `16u /* RGB565 */`, and the
header states the new pixel layout. **A host test of `expand_12_to_rgb565`
is added** (the mapping is arithmetic and host-testable — R0440's
precedent), asserting the four sample colours and the injectivity of
each channel's expansion. **The board-agnostic boundary
`am_display_sink.h` is unchanged** (12-bit lines in), and **the host
mock `tests/machine/test_display_sink.c` is unchanged** — it byte-checks
the LINES reaching the sink against `am_chipset_display_line`, which is
the boundary, not the board's pixel format. Future consumers (the pacing
release, any DMA revival) read the format from the granted geometry
(the depth/pitch fields of `am_fb_rpi4_t`), never a hardcode — so the
format contract is a struct fact, not a scattered constant.

### D4 — Pre-declared target acceptance (Francesco's), and the failure branch

**Acceptance for R0441's target session (Francesco's threshold,
2026-09-07):** on the reference config, busy guest, frozen R0375 method,
the R-PO stage — **`+fb16+audio ≥ 120`**. The basis, stated precisely
(the reviewer's C-3; the threshold value 120 is Francesco's, unchanged):
16-bpp halves the DISPLAY store cost and leaves the audio tap untouched.
The measured 32-bpp figures are `none = 125`, `+fb32` display efficient
= 117 (an 8-point display erosion), `+fb32+audio` = 116 (the audio tap ≈
1 point). Halving the display erosion recovers ~4 points → `+fb16`
display ≈ 121, and with the unchanged audio tap `+fb16+audio` ≈ 120. So
`≥ 120` reads "16-bpp recovers about half the display store cost, audio
unchanged"; the earlier shorthand ("half the fb erosion" against a
`+fb32+audio = 117` term) was arithmetically loose — the measured
display+audio is 116, 117 is display-only — and is corrected here, the
go/no-go number unchanged. Validity first (the standing discipline): the
`none` controls must be flat within ±1 and none below 124, or the block
is void and re-run in a new session.

**Failure branch:** `+fb16+audio < 120` → **not shipped** (R0439/R0440's
discipline: the release recorded as implemented, measured, not shipped;
the shipped sink stays 32-bpp XRGB8888), and the **byte-proportionality
hypothesis is reopened** — the R0441 finding would then be that halving
the bytes did NOT halve the display cost, which is itself a datum about
where the cost lives (a fixed per-pixel term, or the read side, or the
scan-out), recorded for Q-DN-COST and the pacing release.

### D5 — The final rule reading after R0441's session (Francesco's, unchanged)

After the acceptance above passes, read the RTF-3 rule on `+fb16+audio`:

- **≥ 1.25×** → RTF-3 closes; R0441 freezes.
- **1.24-1.25× (at the line)** → **Francesco's own open, recorded margin
  decision**, taken first; this release freezes as the shipped output
  path either way.
- **below the 1.24× margin band** (the projected ~1.20×, and any result
  in [1.20, 1.24)) → **Q-DN-COST opens** — with **the representative
  busy guest (D6)** and Lever B's own ADR; a *smaller* den_tick cut than
  the ~25% projected on the degenerate guest then has to close a smaller
  gap. A result in [1.20, 1.24) both SHIPS (it clears D4's ≥ 1.20 gate)
  AND opens Q-DN-COST: R0441 is the shipped output path and B closes the
  rest. No margin revisitation; the busy guest is the referent.

### D6 — Lever B's pre-code prerequisite: the representative busy guest, authored in parallel

While R0441 (Lever A) is implemented (its Gate 3), and **not gating it**,
a Research activity authors a **representative busy guest** — real
bitplane data across a full frame (BPL1MOD −40, or a per-frame BPL1PT
reload, so the playfield is NON-uniform, unlike the current guest whose
BPL1MOD 0 leaves it uniform from the fifth open line, F-2) — with its own
committed golden under the frozen `am68k_timed_check` harness, and its
own Research record (it is a parallel research charge, outside R0441's D8
change bounds and not gating R0441's Gate 3 — it improves every future
RTF measurement, not only B's). **Lever B (Q-DN-COST) stays CLOSED TO
CODE** until its pre-code re-measure of
`den_tick`'s in-window cost on THIS guest exists: the current 194
cyc/CCK was measured with Denise's colour shortcut active on a uniform
playfield and understates a real bitmap. B's ADR is drafted only after
that number is in hand.

### D7 — §4.5.1 fallbacks: recorded, NOT opened

If A + B together still leave busy + output below 1.25× (and the margin
is not Francesco's to accept), the levers that remain are all Manifest
§4.5.1 decisions — his, not the engineering flow's — and are recorded
here as options so the ladder is legible, **none opened now**: revising
the 1.25× criterion; giving up strict real-time execution; `arm_freq`
above 1.5 GHz (buys margin at the cost of reproducibility, §30.11, and
of thermals); or a faster reference board (Roadmap §12's platform
boundary). They live in the live register with Francesco as owner and
"A + B measured and still short" as the trigger.

[Amended by ADR-0049 A1 (R0587), RATIFIED by Francesco 2026-12-13 ("a: emendamento di ADR-0049 (Recommended)"); placed 2026-12-13: the clock rung is opened as
`arm_boost=1`, not as `arm_freq`, by his decision and not by this paragraph's trigger. See Amendment A1 below. The text above is not rewritten.]

### D8 — Bounds

`src/hal/rpi4/am_fb_rpi4.c/.h` (the `expand_12_to_rgb565` function
replacing `expand_12_to_xrgb8888` in the draw path; `AM_FB_RPI4_REQ_DEPTH`
and the format-contract comment; the depth/pitch/byte-order VERIFY
diagnostics; the fall-back-to-32bpp path), `src/hal/rpi4/main.c` (the
bands stage and the R-PO stage print the granted depth/pitch/order and
BOTH thresholds — D4's ship gate `+fb16+audio ≥ 120` AND D5's RTF-3 rule
≥ 1.25×, not conflated, replacing the current ≥125/E1 stage text), a new host test under the release's
`tests/host/`, `tools/check_rpi4_driver_syntax.sh` (the host test in
`verify`, if it enumerates), ADR-0044 (D4/D5 annotations), the release
folder, the state file. **No change to `src/machine/`,
`include/aminds/`, the host mock, `mmu.c`, the audio device, or the sink
boundary.** `sizeof(am_machine_t)` unchanged by construction.

## Alternatives considered and rejected

- **(A) 16-bpp via the R0440 DMA path** (halve the bytes the *engine*
  moves): R0440 measured the DMA staging path as a regression; halving
  its bytes still crosses DRAM twice and still pays the synchronous
  drain. The whole point of Lever A is to write half as many bytes *on
  the direct draw*. Rejected.
- **(B) A palette / CLUT (8-bpp)**: quarter the bytes, but OCS COLOR00
  changes per period (the Copper rewrites it mid-frame), so a fixed
  palette cannot represent the Display Representation without per-line
  palette swaps — machinery the VideoCore path does not cheaply offer,
  and a fidelity risk (colour quantisation) 16-bpp does not have.
  Rejected; 16-bpp is lossless and simpler.
- **(C) RGB555 / a 15-bit format**: one fewer green bit for no bandwidth
  gain over 16-bit (both are 2 bytes/pixel). RGB565 uses the spare bit
  for green, the channel the eye is most sensitive to. Rejected.
- **(D) Do Lever B (Q-DN-COST) first**: the riskiest work in the
  project, on a degenerate measured target; §7.3 and the cheap-
  information argument both put A first (`lever_comparison.md`).
  Deferred behind A, not rejected.

## Consequences

- The Pi 4 framebuffer becomes RGB565; the direct draw writes half the
  bytes; the projection (a range, the target session is the arbiter) is
  busy + output ~1.20× — half the gap, at zero fidelity cost.
- ADR-0044 D4/D5 are amended in place and dated; the pacing release
  inherits a 16-bpp framebuffer as its starting format (its double-
  buffering and swap decisions are unaffected — still deferred).
- The representative busy guest (D6) is authored in parallel; it also
  improves every future RTF measurement, not only B's.
- The §4.5.1 ladder (D7) is legible and owned, opened by nobody until
  A + B are measured and short.

## Future implications

- If the target shows halving the bytes did NOT halve the cost (D4's
  failure branch), the display cost is not purely write-bandwidth — a
  finding that redirects both Q-DN-COST and the pacing release, and is
  worth the one session regardless of the ship/no-ship outcome.
- A Pi 5 (Cortex-A76, RP1) framebuffer path is a different platform
  (Roadmap §12); the RGB565 mapping is board-agnostic arithmetic and
  carries over, the mailbox/format specifics do not.

---

## Amendment A1 (R0587) — the section 4.5.1 ladder's clock rung is opened as `arm_boost=1`

- **Status:** **FROZEN 2026-12-13 (R0587)** (his "a: congela e unisci (Recommended)"); previously **RATIFIED by Francesco, 2026-12-13** ("a: emendamento di ADR-0049 (Recommended)" for the placement, Q1; "a: sì, tre righe di rischio (Recommended)" for the register rows, Q2;
  "a: vale la prova già fatta (Recommended)" for the sitting, Q3; "a: ratifico (Recommended)" for the specification, Q4). Placed at R0587's Gate 3, 2026-12-13. D7 above is annotated, not rewritten.
  Specification: `releases/R0587_ARM_Boost/specs/spec.md` revision 3. ADR-0049 is the ADR of R0441, which was not shipped ("non spediamo R0441", 2026-09-08); D7 survives as the ladder's record (cited by
  ADR-0051 and two closed state files' registers), and this amendment sits beside it because the decision, its owner and its cost list live there; a new ADR would repeat D7's context.

**A1.1 Context (facts only).** The R0586 sitting (2026-12-12) failed rule L at 1.5 GHz; the research lead-20ms (2026-12-13, `docs/research/lead_20ms/`, branch `research-lead-20ms`) found that
`config.txt` carries no boost line and measured it: his Pi 4B Rev. 1.5 with `arm_boost=1`, the same kernel bytes as R0585's sat F image (`kernel8-r0585-f-spooky.img`, sha256 `d4d2844f...0b9d`), Spooky Town:
pmu cyc 8,962,846,143-9,009,278,730 a 5 s window (7,473,620,313-7,507,148,319 without), throttled 0x00000000 in all 77 windows, temperature 34.5 C at the first window (the run started warm), peak 48.7 C at t=345,
44.8 C at the last window t=385 (the demo ends about t=370; the tail is idle; no steady state under sustained load is shown). Without boost, the same image: 24.8 C at the first window, 40.4 C at most in 905 s
(+13.1 C by t=340, +15.6 C by t=895), rule L 77/77, lead_min_us higher in 77 of 77 windows (median +2,401 us; worst window t=325 from +7 to +3,105 us), picture and sound "a: Sì, normali" [measured; his words].
The documentation, quoted from its source at a pin (raspberrypi/documentation, commit 20d5b6f5, `documentation/asciidoc/computers/config_txt/common.adoc:45,49,51`; `overclocking.adoc:9` and `:60`; verified byte for byte
2026-12-13, `releases/R0587_ARM_Boost/docs/gate0_research.txt` note N9): "This option applies only to later Raspberry Pi 4B revisions, which include two-phase power delivery, and all revisions of Raspberry Pi 400."
"Some Raspberry Pi devices have a second switch-mode power supply for the SoC voltage rail. When enabled, increases the default turbo-mode clock from 1.5 GHz to 1.8 GHz." "To disable, set `arm_boost=0`."
"The overclock bit sets when `force_turbo` is set to `1` and any of the `over_voltage_*` options are set to a value of more than `0`." And the force_turbo entry: "Forces turbo mode frequencies even when the Arm
cores are not busy. Enabling this might set the warranty bit if `over_voltage_*` is also set."

**A1.2 Decision.** It was his decision of 2026-12-13, on the evidence of the R0586 sitting and the lead research, that opened this rung; D7's own trigger ("A + B measured and still short") is NOT what opened it
(A and B were not the cause), and the lever opened is `arm_boost`, which D7 does not name (D7 names `arm_freq` above 1.5 GHz). `src/hal/rpi4/config.txt` carries `arm_boost=1` after `force_turbo=1`
(spec AB-1). Nothing else of D7 is opened: `arm_freq`, `over_voltage*`, a faster board and the other levers stay recorded and unopened. The reading under Manifest section 4.5.1: real-time execution is
Historical Fidelity; the boost gives the machine more margin to keep the colour clock's pace; it does not change Amiga time, which is the generic timer's (Manifest 17.2).

**A1.3 What it costs, and who bears it (D7's own list).**
(a) Thermals: with boost 34.5 C at the first window, peak 48.7 C at t=345, 44.8 C at t=385; without, the same image: 24.8 C at the first window, 40.4 C maximum in 905 s. The rise from the first window is similar
(+14.1 C boosted by t=345, +13.1 C unboosted by t=340-345), so these captures cannot separate the boost's own heat from the board's starting state (the boosted run started 9.7 C warmer; why is not on record; the
readings step by about 0.49 C). 85 C is the file's own concern line; a longer run, a steady state or a warm room is not on record (register row R-ARM-BOOST-THERM).
(b) Reproducibility (section 30.11): the artifact is not determined by the image and config alone: a board that does not honour the line runs at 1.5 GHz. Rule L (microseconds) and the Oracle (epsilon = 0) do not
depend on the clock; a margin does (register row R-ARM-BOOST-REV).
(c) Records: cycle counts and conversions at 1.5 GHz are history (the PMU counters' wrap period 1.33 s to 1.11 s, still about 65 times the polling gap of ADR-0072; ADR-0072, ADR-0058 and ADR-0086 figures)
(register row R-BOOST-CYC).
(d) The count-timed PWM waits (`pwm_delay`, `pwm_space`, 300 iterations of a short loop) shorten by 1.2: at least 4.5 times the 74 ns required on a pessimistic bound, about 14 times realistically [inferred,
`docs/gate0_research.txt` note N3].

**A1.4 What it does not change.** The machine, the Frozen Reference, the Oracle, rule L's threshold, every golden; the kernel images' bytes (the shipped image's kernel stays sha256 `685a583b...c1a2`, R0585's);
the support of boards that ignore the line.

**A1.5 Tests.** `releases/R0587_ARM_Boost/specs/spec.md` section 4: T-AB1 (`check_config_r0587.sh`, its selftest and fourteen mutants), T-AB2 (the twenty-sixth layer, `check_layer_r0587.sh`, the amended
`check_config_r0581.sh`, the two mutation runners), T-AB3 (`build_r0587_images.sh`, `cmp` with R0585's images), T-AB4 (the reader flag `--expect-boost`, invoked by R0586's Gate 4).

**A1.6 Rollback.** Delete the line or write `arm_boost=0` (no rebuild); or the card folder `kernel8-r0585-shipped` as it stands (the same kernel bytes, 1.5 GHz).

**A1.6b Not covered by the evidence (Q3, option a).** The shipped Workbench 1.3 image at 1.8 GHz (no run of it is planned anywhere), USB input events (the devices were enumerated and the pad polled, 47,058
reports, err 0 lost 0, at 1.8 GHz; no keyboard or pointer report, no pad state change: nothing was used), a session longer than 385 s, the delivered file on a card (the Gate 4 script compares its option lines with
the sitting's).

**A1.7 Register.** R-ARM-BOOST-REV (open; owner Francesco; trigger: a board result at 1.5 GHz that fails a rule L the boosted board passes, or his Pi 4B of an earlier revision); R-ARM-BOOST-THERM (open; owner:
the sitting's reader; trigger: throttled != 0 or temp_mC above 70,000 on any capture); R-BOOST-CYC (open; owner: the next release that prints or records a PMU-derived time; trigger: any record that converts cycles
to time after R0587, stating the clock, the status line's `pmu cyc=` being the witness). Their text is in `SIMD_PATHS_MILESTONE_STATE.md` and in `releases/R0587_ARM_Boost/docs/gate1/register_row.txt`.
