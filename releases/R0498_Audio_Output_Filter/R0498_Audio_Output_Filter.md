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
and node00EE describe as part of the system**, whose response Figure 5-5
gives. Rendered over the same 72 s: as shipped **11,272** steps above 4,000
and a largest step of **11,652**; at Figure 5-5's shape (five poles, 5 kHz)
**0** and **2,748**; at one pole/4.4 kHz, 68 and 4,631.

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
  error with no source); the /LED switch read through
  `am_cia_port_a_pin`; the filter RUNS while bypassed, so the switch
  itself makes no step.
- `src/machine/am_bus.c`: the 64-colour-clock cadence now runs the mix and
  the filter **unconditionally** and keeps the sink call behind its NULL
  guard — so the machine's state no longer depends on whether anyone is
  listening, which is what ADR-0046 D2's "an unattached run is
  bit-identical" was protecting. The accessor stays `const` and pure and
  keeps its single `src/machine` caller.
- `tests/machine/single_tu_link_stubs.c`: the two Denise single-TU
  harnesses gain the `am_cia_port_a_pin` trap, as that file's own rule
  says ("any future release that adds another cross-module reference
  extends this file").
- The four `sizeof(am_machine_t)` assertions re-measured to **1,333,128**
  (ADR-0054 D5), exactly the 80 bytes of filter state.
- `releases/R0498_Audio_Output_Filter/tests/host/test_audio_output_filter.c`
  and its CMake wiring.

## Evidence

| criterion | result |
|---|---|
| the filter's own suite | `test_audio_output_filter`: **15 checks, 0 failures** — the exact step and impulse responses, unity DC, decay to exactly zero, the switch both ways, the network charged across a bypass, cross-instance determinism, a silent machine's state untouched |
| host `verify` (fresh Release build) | **rc 0, 29,662 `[PASS]`, 0 `[FAIL]`** |
| the demo, filter FORCED engaged | steps > 4,000: **R 0 (max 2,716), L 0 (max 3,236)** — against 11,272/11,652 and 2,965/10,944 unfiltered |
| the demo, A1 as ratified (the guest drives /LED) | **unchanged from unfiltered** — the guest dims the LED at t ≈ 11.1 s and the music starts at t ≈ 19 s (A1.6) |
| cross build `r0498-bench` | rc 0, `kernel8.img` **872,332 B**; boot-image check **40 PASS, 0 FAIL** |
| listening | `/home/francesco/Aminds_listen/demo_intro_R0498_filter_on.wav` is the SHIPPED filter, forced engaged, over the same 72 s |

## Gate 4 / Gate 5

Blocked on the two questions below, not on work: A1.D2's shape rests on a
reading of Figure 5-5 that the blind Gate 2 refuted and the session
confirmed, and C-AU1 may not apply to the reference machine at all.

## What Francesco is asked (after the ratification, because the review
changed two of its premises)

1. **The shape is his ear's, not the manual's.** The blind Gate 2 refuted
   A1.D2's derivation and the session confirmed it at source: Figure 5-5
   states a knee at 4–5 kHz and a floor by ≈ 7 kHz, and **no order at
   all** — the "30 dB/octave" the draft read off it is an artifact of the
   ASCII grid. The order must become a convention chosen by listening:
   `demo_intro_R0498_filter_on.wav` (five poles, what is implemented),
   `demo_intro_rc4400.wav` (one pole), `demo_intro_host_r0496.wav` (none).
2. **Which Amiga 500 is the reference machine?** node00EE: the bypass bit
   exists only *"In A2000's with 2 layer motherboards and later A500
   models"*. The ratified machine configuration names no board revision.
   **If it is an early A500 there is no bypass, the filter is always in
   circuit, and B-1 dissolves** — the demo's LED write dims the lamp and
   nothing else, which is also what his own A500 and Amiberry sound like.
   If it is a later one, C-AU1 stands and this demo is faithfully
   unfiltered.
3. Everything else the review raised is the session's to carry into the
   redraft.
