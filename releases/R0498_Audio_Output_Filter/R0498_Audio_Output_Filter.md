# R0498 — The audio output's low-pass filter: the residual crackle, traced and specified

**OPENED 2026-09-24** under Manifest §28.3, out of register row **R-AUD1**'s
fifth reading (Francesco, 2026-09-24: the gaps are gone, *"sento comunque
ancora piccoli scoppiettii audio, specialmente nella parte iniziale"*, and
the host rendering of the machine's own samples crackles the same way, while
Amiberry's is softer). Owner: Custom Chipset. **An investigation +
architecture release: it measures and proposes; it changes nothing in
`src/` until A1 is ratified.**

## Gate 0

`docs/gate0_research.md`. In one paragraph: the crackle survives in a
stream that never touches the HAL, so the two HAL suspects are excluded by
his own evidence; the stream is a zero-order-hold staircase of the demo's
own 8-bit data (plateaus of 2–6 taps, large steps at whole multiples of the
plateau, **none** coinciding with a DMACON/volume/period write), which is
what Paula's DAC emits and what ADR-0029's and ADR-0045's transcribed arcs
produce; what is missing is the **anti-aliasing low-pass filter node00ED
and node00EE describe as part of the system**. The corpus gives its knee
(4–5 kHz) and its cut-off (7 kHz) and **no order** — Figure 5-5 is ASCII
and states none, which the blind Gate 2 refuted the first draft over and
the session confirmed at source (§3b). Rendered over the same 72 s: as
shipped **11,272** steps above 4,000 and a largest step of **11,652**; at
five poles / 5 kHz **0** and **2,748** (offline float; the shipped fixed
point gives 2,716 and 3,236); at one pole / 4.4 kHz, 68 and 4,631.

**New architecture** (§6.3): a stage that did not exist, with its own
state, in the machine's audio output path — and its *placement* is itself
an architectural question, because Francesco's brief proposed Platform
Output and the amendment argues for the machine. So: **ADR-0045 Amendment
A1 PROPOSED**, blind Gate 2, his ratification. Gate Model Policy:
escalated — the amendment's Gate 2 on the named `gate-architecture-review`
subagent. *(Model in force: Opus 5 (1M context); rule 14.)*

## Gate 1 — what this release produces

- `docs/gate0_research.md` and the three listening renderings in
  `/home/francesco/Aminds_listen/` (outside the repository: they are
  content).
- **ADR-0045 Amendment A1 (PROPOSED)** in `docs/adr/0045-paula-audio-output.md`.
- `docs/gate2_blind_review.md` when the review returns.

## Gate 3 — implementation (A1 RATIFIED 2026-09-24, "Ratifico ADR-0045 A1")

- `include/aminds/am_chipset.h`: `aud_flt_bq[2][2][4]` and
  `aud_flt_op[2][2]`, **declared LAST in `am_chipset_t`** — every earlier
  field's offset is asserted somewhere (`main.c` pins `dsk_pt` at 364 and
  `dsk_fifo` at 384), so a field placed beside the audio scalars where it
  belongs by subject would move them all; the comment says why.
- `src/machine/am_chipset.c`: the state zeroed at reset;
  `am_chipset_audio_filter()` — two Butterworth biquads and the real pole,
  Q30 coefficients, Q12 state, int64 accumulator, **the numerators derived
  from the rounded denominators so the DC gain is exactly one** (rounding
  each coefficient on its own settles a 16,384 step at 16,398, a 14-LSB
  error with no source). **No switch: the reference machine is an early
  A500 and node00EE's bypass bit does not exist on it, so the network is
  always in circuit and nothing in this path reads the CIA** (A1.D3 as
  re-decided; C-AU1 withdrawn, residual R-AU1 opened for a later-A500 or
  A2000 profile).
- `src/machine/am_bus.c`: the 64-colour-clock cadence now runs the mix and
  the filter **unconditionally** and keeps the sink call behind its NULL
  guard — so the machine's state no longer depends on whether anyone is
  listening, which is what ADR-0046 D2's "an unattached run is
  bit-identical" was protecting. The accessor stays `const` and pure and
  keeps its single `src/machine` caller.
- `tests/machine/test_audio_sink.c`: ADR-0046 D2/C3's three assertions
  amended **where they live** — the sink now receives the mix through the
  output stage, so the mock (a) runs a **scratch chipset's own output
  stage** in parallel and requires the delivered pair to equal the
  accessor's sum through it **at every tap**, moving or not, and (b) keeps
  the raw equality as a DC cross-check at a settled tap, for which both
  tests gain a tail that stops audio DMA and elapses 300 taps (a full-scale
  step is permanently exact at tap 60; 256 is the margin). C3's subject —
  no channel dropped, no side mis-assigned — is untouched. ADR-0046's
  Status and D2 carry the note.
- `tests/check_bus_discipline.sh`: **check (8)** — `am_chipset_audio_filter`
  is called from `am_bus.c` exactly once and from nowhere else in
  `src/machine/`. The accessor's guard exists for a leak; this one exists
  for a double step.
- The **three** `sizeof(am_machine_t)` assertions (`main.c`,
  `test_disk_drive.c` ×2) and `mmu.h`'s prose figure re-measured to
  **1,333,128** (ADR-0054 D5), exactly the 80 bytes of filter state.
- `releases/R0498_Audio_Output_Filter/tests/host/test_audio_output_filter.c`
  and its CMake wiring.

## Evidence

| criterion | result |
|---|---|
| the filter's own suite | `test_audio_output_filter`: **17 checks, 0 failures** — the exact step and impulse responses, unity DC, decay to exactly zero, **that /LED reaches neither the output nor the state**, cross-instance determinism, a silent machine's state untouched |
| host `verify` (fresh Release build) | **rc 0, 29,666 `[PASS]`, 0 `[FAIL]`** |
| **the demo on the SHIPPED code** | steps > 4,000: **R 0 (max 2,716), L 0 (max 3,236)** — against 11,272/11,652 and 2,965/10,944 before the filter |
| cross build `r0498-bench` | rc 0, `kernel8.img` **872,108 B**; boot-image check **40 PASS, 0 FAIL** |
| listening | `/home/francesco/Aminds_listen/demo_intro_R0498_shipped.wav` — the shipped code's own 72 s |

## Gate 4 — the board

Francesco boots `r0498-bench` and listens to the demo: **the crackle gone,
and nothing else changed** (the pictures still still, `ratio`, the `aw:`
block). The host says 0 steps above 4,000 where there were 11,272.
Also owed once, since the filter is unconditional per-tap work on the
machine path: the R-PO stage's ladder, against ADR-0052's **busy+output
≥ 1.15×** bar — measured, not asserted.

## Gate 5

After that boot: freeze, and move A1's Gate 2 history to
`docs/adr_history.md` with one line per attempt.

## What Francesco settled (2026-09-24)

*"Ratifico ADR-0045 A1"*, then *"filtro a 5 poli, amiga early, filtro
sempre attivo"* — which answers both questions the blind Gate 2 sent back:

1. **The order is his ear's**, recorded as convention **C-AU2** (five
   poles, Butterworth, 5 kHz) rather than as a reading of Figure 5-5,
   which states no order.
2. **The reference machine is an early A500**, so node00EE's bypass bit
   does not exist, the filter is always in circuit, **C-AU1 is withdrawn**
   and residual **R-AU1** carries the later-A500/A2000 profile.

That also reconciles the record without inventing a second filter stage —
which node00EE's own closing sentence and node00F2 both argue against.

**The reference machine configuration gains a line:** *early Amiga 500, no
audio-filter bypass*, beside the 512 KB chip + 512 KB A501 trapdoor and
Kickstart 1.3 he ratified on 2026-08-24.

---

## Gate 5 — FROZEN 2026-09-24 *(block written by R0502 on 2026-09-29, the Frozen Reference disposition sweep; the freeze is dated to its evidence)*

Declared frozen in the register and in commit `d077e3a4` on 2026-09-24; this block was owed to the document. §32.1 functional: ADR-0045 Amendment A1 — the five-pole output filter, always in circuit on the early Amiga 500 Francesco fixed as the reference machine (*"amiga early, filtro sempre attivo"*) — implemented (commit `6cabbf5f`). §32.3 validation: host — the filtered rendering of the machine's own sample stream (Gate 3); bare-metal 2026-09-24 — `r0498-bench`: the gaps stay gone and the remaining crackle is the demo's own material; `r0498-stage`, **the ladder A1.5 owed**: `busy+output` 133, `+pacing(capacity)` **131 ≥ 115** (margin +16), paced 100, `none` control flat ×4 with `throttled=0x0` — **RTF-3 closes**; the filter's cost located by step count (≈ 268 ns per invocation). Evidence: `docs/board_sitting_2026-09-24/{reading.md,rpo_ladder.md,stage_capture.txt}`. **ADR-0045 A1 RATIFIED 2026-09-24**; its blind Gate 2 history is `docs/gate2_blind_review.md` here, pointed to by the ratified text (clean-ADR rule met by the pointer). §32.4: **C-AU2**, **R-AU1**, **R-AU2**, **R-AU3** in the register.
