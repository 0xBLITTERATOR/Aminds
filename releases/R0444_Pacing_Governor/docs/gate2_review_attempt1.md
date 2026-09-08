# R0444 (Real-Time Governor) — Gate 2 Architecture Review, attempt 1 (blind, Opus)

**Verdict: FAIL** — 1 BLOCKING (B1), 5 CONDITIONS (C1-C5), 3 MINOR. The
architecture (D1 own-the-scan-out, D2 zero-copy flip, D3 elastic audio) is sound
and every cited constant verified clean; the blocker is in the pre-declared
acceptance METRIC (D5) — the instrument the release exists to spend. All applied
2026-09-08. Full review archived at Gate 5 in `docs/adr_history.md`.

## Findings and disposition (all APPLIED)

- **B1 (BLOCKING) — the acceptance/cost metric was incoherent.** "Nx real time"
  = guest/wall, so a governor that correctly throttles to real time reads
  **1.0×** (< 1.15× → fails acceptance) and the cost `(busy+output) − 1.0` =
  0.18× (≫ 0.03× → fails the mandate). A perfect governor failed both. The only
  coherent reading (and Francesco's evident intent): measure the governor's
  OVERHEAD with the intentional real-time throttle-wait EXCLUDED — i.e. run the
  full governor code path (wait-target compute, flip, elastic resampler) at max
  speed with the throttle removed, and read the residual throughput CAPACITY.
  Then acceptance "capacity ≥ 1.15×" ⇔ cost "governor overhead ≤ 0.03×" is one
  coherent statement (≥15% headroom over real time after the governor's own
  cost). **APPLIED:** D5 rewritten to define the measurement explicitly (throttle
  wait excluded; a running paced machine reads ≈1.0× BY DESIGN = success).
- **C1 — baseline pinned, zero slack named.** busy+output is recorded as both
  1.16× (pre-R0442) and 1.18× (R0442 shipped). **APPLIED:** pinned to the
  authoritative dated figure — **1.18× (R0442 shipped, target Boot 1
  2026-09-08)** — and D5 states the slack is effectively zero (1.18 − 0.03 =
  1.15), so the go/no-go is tight.
- **C2 — the flip cost is a MEASUREMENT, not an assumption.** A per-field
  mailbox round-trip (write+poll) is O(1) in message count but not free.
  **APPLIED:** D4 VERIFY + D5 cost now include the per-field flip round-trip in
  the governor-overhead measurement (F-PG3 / R0440 discipline).
- **C3 — worst-case per-field budget.** Average ≥1.15× headroom does not
  guarantee every field fits its ~20 ms budget (a late field = underrun or a
  dropped/repeated field); the uniform busy guest cannot exercise worst case.
  **APPLIED:** recorded as a residual with owner + trigger (real software /
  Historical Boot); D5 notes average headroom is necessary, not sufficient.
- **C4 — the interlace-field-to-rows hand-off (ADR-0044 D1/D5) was unaddressed.**
  **APPLIED:** explicitly RE-DEFERRED to Historical Boot with a reason (pacing is
  about time, not interlace geometry; the row mapping is best decided with real
  interlaced software), so D6's "no sink-boundary change" holds.
- **C5 — discharge list.** **APPLIED:** ADR-0046 D3 (elastic-audio deferral)
  named in the header discharge line beside ADR-0044 D3.
- **M1** (50/60 judder named), **M2** (R0438's 5% mismatch measured under
  PWM-pacing, not generic-timer pacing — disclosure), **M3** (audio produced at
  the K=64 tap ~55.4 kHz, real-time-paced) — APPLIED.

## Confirmed clean (reviewer, explicitly)

Every citation (mailbox tag 0x00048009 "Set virtual offset" + 0x00048004 virtual
W/H → the documented page-flip; generic timer 54 MHz; PAL colour clock
3,546,895 Hz; 912×313@32bpp pitch 3648; R0438 82422/78328/0; 134,784,170 CCK =
38.001 s guest; ADR-0044 D3 wording). The 57 MB/s CPU-copy arithmetic. D1's
rejection of lock-to-display (§7.3 fidelity-first). D3 leaving ADR-0046 R1
unchanged. Architectural boundaries (§14/§15/§16), no-heap (ADR-0016 C10 — the
2× buffer is a VideoCore mailbox allocation, not ARM heap), sizeof unchanged,
1.15× used (not 1.25×).
