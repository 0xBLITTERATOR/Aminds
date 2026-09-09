# R0444 — ADR-0052 history: the Real-Time Governor, proposed, reviewed, ratified, target-validated, shipped

**2026-09-08.** ADR-0052 decided the pacing of the free-running model to real
Amiga time: D1 own-the-scan-out (the generic timer at 54 MHz, the PAL colour-
clock rate), D2 double-buffering with a zero-copy page flip (mailbox tag
0x00048009, 2× virtual height), D3 an elastic audio controller (slow tracking,
not a per-sample resample; target fill and gain "tuned as the D4(d) VERIFY"),
D5 the acceptance metric — the governor's OVERHEAD with every real-time sync
wait excluded, read as residual capacity: capacity ≥ 1.15× ⇔ overhead ≤ 0.03×.

## Gate 2 — two blind Opus reviews

- **Attempt 1 — FAIL** (1 BLOCKING, 5 conditions, 3 minor): the acceptance
  metric as drafted was incoherent — a governor that correctly throttles to
  real time reads 1.0×, below 1.15×, so a perfect governor failed both
  criteria and the cost metric charged it 0.18× for the intentional slowdown.
  Fixed by measuring capacity with every real-time-sync idle wait excluded.
- **Attempt 2 — PASS WITH CONDITIONS** (B1 confirmed resolved; C1–C5/M1
  resolved; N1 exclude ALL sync-waits, not just the throttle; N2 annotate
  ADR-0044 D1/D5 in place; N3/N4 minors — all applied). Architecture sound,
  citations clean.

## Ratification

**RATIFIED by Francesco 2026-09-08 — "ratifico"**, with the pre-declared
target acceptance from his directive of the same day: busy+output+pacing
≥ 1.15×, governor cost ≤ 0.03×; failure branch = not shipped, optimise the
governor first.

## Gates 3–5

Gate 3 by `gate-new-mechanism-implementation` (Opus); Gate 4 host green
(129 suites, `sizeof` unchanged, HAL-only diff), cross builds green; image
521,320 b sha `8a8b4c2c`, handed off 2026-09-08. **Target boot 2026-09-09
(`docs/gate5_reading.md`):** valid (`none` 123×4 flat, `throttled = 0x0`);
capacity 117, overhead 0.01×, paced 1.00×, underruns 0, flip accepted —
**SHIPPED, RTF-3 CLOSED, Historical Boot opens.** D4(d)'s gain half not
discharged (ring saturates at a ~5.2 % mismatch with a one-sample-per-field
correction) → R0447.
