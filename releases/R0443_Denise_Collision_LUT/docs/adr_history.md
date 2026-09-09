# R0443 — ADR-0051 history: the collision LUT, proposed, reviewed, ratified, shipped

**2026-09-08.** ADR-0051 made Denise's collision detection table-driven —
`den_collide` computes `hits = f(code, present)` for a fixed `clxcon`, and
`clxcon` changes rarely, so the branchy per-pixel loop becomes a lookup
(`hits = g_clx_hits_lut[(clx_cpf_lut[code]<<4) | clx_sp_lut[present]]`,
bit-identical CLXDAT). It amends ADR-0039 in the *implementation* only, and it
carried Francesco's **one-time recorded exception to ADR-0049 D6** — proceed on
the host measurement, the target confirming the A72 magnitude (this release
only; D6 stands for any future model lever).

Blind Opus Gate 2:
- **Attempt 1 — FAIL** (1 BLOCKING, 2 conditions, 5 minor; all applied). The
  blocker: the host-oracle run mechanism as written could not execute
  (`check_rpi4_driver_syntax.sh` is syntax-only) — fixed to a `#include`-the-
  driver test enrolled in `verify`.
- **Attempt 2 — PASS WITH CONDITIONS** (0 blocking) — and it caught the real
  silent-fidelity trap: **C1**, reset also writes `clxcon` (`am_chipset.c:876`),
  so without rebuilding the tables there an unprogrammed machine would read
  CLXDAT = $0000 instead of the ratified $0001. Fixed with **eager rebuild** on
  every `clxcon` change (register write + reset + init), which also made the
  tables a pure function of `clxcon` (C3 — clean inside the determinism `memcmp`,
  struct fields after `den_hist`), removed the ordering hazard (C2), and covered
  both writers (C4). Plus M1–M4. The mechanism, the factored decomposition and
  the bit-identical guarantee were verified sound against the source.

Full reviews: `docs/gate2_review_attempt1.md`.

**Ratified** by Francesco 2026-09-08 ("Ratifico"). Gate 3 implemented the tables
+ eager rebuild + table-driven `den_collide`, with an exhaustive host oracle
(the preserved pre-R0443 computation as the reference, all 2^16 clxcon × 64 ×
256 = 1.07B cases + the reset→$0001 / write-then-use state machine). The
denise-quiescence golden caught the C1 init-init trap during Gate 3, exactly as
the review predicted. Gate 4: verify green, frozen goldens bit-identical
(rulez 134,782,603 CCK, busy 134,784,170), sizeof(am_machine_t) 1,319,336.

**Shipped** — measured on host (QEMU/M1, -O3 -flto): busy_real ~+18%
(6.12×→7.45×), uniform busy ~1% slower. The ~50% figure once cited was a
profiling artifact (the -pg/-fno-inline call+mcount overhead), retracted; the
real win is on representative content. Francesco chose to SHIP for the
real-content benefit (merged to main). Target Boots 2/3 (2026-09-08) confirmed
`den_collide` is FREE on the A72 (dncol net ~0, content-independent). Captures:
`tests/target/02,03-*.log`.
