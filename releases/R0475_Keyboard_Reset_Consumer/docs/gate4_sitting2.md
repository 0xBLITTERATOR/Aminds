# R0475 — Gate 4, second sitting: ratio holds at 100 across the reset

**2026-09-21.** Image `r0480-session` (banner confirmed, `disk=Wb13_1.adf`),
run by Francesco.

**Outcome: ALL FOUR CRITERIA PASS. The release is accepted.**

## The four, read off the capture

| # | expected | measured |
|---|---|---|
| **A1** | a `MACHINE TIME REWOUND (reset)` line | **present**, immediately after `t=15s` |
| **A2** | the next `t=` line within seconds | **`t=5s frame=250` immediately**, where sitting 1 had **75 s of total silence** |
| **A3** | **`ratio=` back to 100 and staying** | **`ratio=100` at every one of the twenty status lines from `t=5s` to `t=105s`** |
| **A4** | the keyboard still works | `kbd_packets` 7 → 15 → 33 → 41, and Francesco's own words: *"Dopo il reset la tastiera funziona perfettamente"* |

**A3 is the release.** Sitting 1 read 126, then 115–124 for a full minute,
because the governor had stopped pacing: `gov_deadline` anchors
`(cck_now - cck0)` against a wall stamp, and the rewind left every deadline in
the past. `ks_field` now calls `gov_prime()` at the reset, and the number does
not move.

**A2 is the second fix, and it is equally visible.** `next_status` is a
machine-time threshold; left stale it swallowed 75 seconds of lines and then
printed `t=80s` for a machine 80 seconds past its *reset*. Re-based, the labels
restart from the reset — which is what machine time itself did.

**And the reset is again byte-identical to the first boot**: `LED: CIA-A PA1
pin 1->0 at frame 16 cck 1179727`, the same colour clock as the cold start. The
ROM re-ran and reproduced its own power-LED pulse to the cycle.

## Three readings that are NOT findings, each checked rather than waved past

**`lead_min5_us = -28946`**, a new worst for a Kickstart run (sitting 1 read
−23,942). **Not a finding**, on two counts. The arithmetic: the reset's own
burst of UART — the `MACHINE TIME REWOUND` line plus four LED lines, roughly
390 bytes — is about **34 ms at 115200 8N1**, and the machine stands still while
the UART sends it (`guest.c` says so in its own comment). And a full-repository
sweep already holds **−57,770, −54,151, −19,694, −12,206, −10,242, −8,535**, so
it is **mid-range**. `q_dl_dmax5 = 54` is likewise far below the confirmed 258
on the over-full paced-start row that owns it.

**`uart_rx_overruns = 0`**, where sitting 1 read 2 — and this **confirms
R-RS6's diagnosis rather than contradicting it**. That row says the two
overruns happen during the ~821 ms SD-card load, and only when something is
transmitting through it. This sitting had **nothing attached at boot**
(`kbd_packets=0` until `t=55s`), so nothing was transmitting, and the counter
stayed at zero. The prediction held.

**RTF-3 = 3.12×** (against ≥ 1.15×), with `br_mis_pct` **0.95 %** and a boot
temperature of **36.9 °C**. R0460's known populations were 3.33× at 0.26 % and
3.19× at 0.71 %; this is a third point on the same line — **more branch misses,
slower** — not a regression. It also sharpens **R-PERF1**: 3.12× belongs to the
R0375 micro-workload and is still not the machine's speed on real software.

## What this closes

R0475's Gate 4 is discharged: **F10 and F11 at sitting 1**, the `ratio`
criterion here. Nothing in this release is outstanding.
