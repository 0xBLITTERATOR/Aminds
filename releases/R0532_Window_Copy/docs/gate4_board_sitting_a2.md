# R0532 - Gate 4: the A2 sitting (2026-10-08, evening)

**Model in force: Opus** (Opus 5.5, the session's model). Performed by Francesco on the physical Raspberry Pi 4, `NEXT_BENCH_SITTING.md` section 0000000000: four parts on *State of the Art* from power-on, hands off. The rule applied is the ratified one: ADR-0072 A2, `specs/window_copy_r3.md` §6 revision 7, with Q5 (a) and Q5b. The computation is `tests/host/a2_sitting_rule.py`, run with `python3 -I -B` from the repository root on the four captures. Steady state is t = 65 … 120 s: 12 windows, the same `t=` in every part.

## Validity (V)

- **Banners:** `r0532-ctl` (S1), `r0532-bench` (S2), `r0532-hash … board-hash=on id=16ffce03f0f80c75…` without `-dirty` (S3), and `r0528-ins` (S4).
- **Model counters:**
  - `max_step_cck` is equal in K, R and C at every steady-state `t`.
  - `late` = `fields` on every steady-state line of all three parts.
  - `throttled=0x00000000` everywhere.
- **IPC:** C 1.786, K 1.764, R 1.828. All are inside 1.5 to 2.5.
- **Cumulative deficit at t = 60 / 120:** C 9.6 / 24.0 s, K 4.8 / 14.9 s, R 9.4 / 23.5 s. That is at least 1 s at every steady-state line. K's single t = 95 window reads 99, which is the light window revision 6's C1 foresaw. It is not a validity clause any more.
- **Presentation:** `pres_inline=0` and `fifo_empty_drains=0` in every part. `fill_min` (min / mean) is C 132/169, K 111/187 and R 147/177. K's mean is higher and its minimum lower.
- **Verdict: VALID** (Parts 1, 2, 4).

## The reading (K against C)

| | C `r0532-ctl` | K `r0532-bench` | R `r0528-ins` |
|---|---|---|---|
| `ratio`, t = 65…120 | 77 76 76 75 74 74 89 73 74 74 75 75 | 85 84 83 82 81 80 99 79 80 81 82 82 | 78 77 76 75 75 74 89 74 74 75 75 76 |
| mean `ratio` | 76.00 | **83.17** | 76.50 |
| mean `inst` a window | 1.7656e10 | 1.5944e10 | 1.7985e10 |
| mean `cyc` a window | 9.8834e9 | 9.0384e9 | 9.8409e9 |
| mean `brmis` a window | 5.1041e7 | 4.8637e7 | 4.9212e7 |

- **F and `dI_s`:** F = 250.42 fields a window, so `dI_s` = 6,729,448 × F = 1.6852e9.
- **Gain:** **g = +7.17 points** read from `ratio`, and +7.11 read from `cyc`. They agree within τ.
- **Predicted interval:** IPC_C = 1.786 gives floor g_f = 4.58 and centre g_c = 8.02. With τ that is the band [4.08, 8.52].
- **P1:** dI = 1.7122e9, so **r = +2.7e7**. |r| ≤ 0.7e9 passes. r/3 = 9.0e6 cycles, below τ_cyc = 6.50e7, so r is not named.
- **Mispredicts:** M = brmis(K) − brmis(C) = −2.40e6.
- **P2 / P3:**
  - G(10) = −2.50e8 and G(20) = −2.26e8, both ≤ τ_cyc: **not a shortfall**.
  - g ≤ g_c + τ: **not a surplus**. Z = −9.8e7 against E_u(10) = 3.3e7.
  - Outcome: **INSIDE**, "the remedy works as to time".
- **Closing test (Q5b):** Gc(20) = Y_K + 20·M⁻ + r⁺/IPC_C − (Y_C − dI_s/3) = **−2.20e8 ≤ τ_cyc. Holds.** The copy alone reaches its floor, with the favourable terms given back.
- **Part R (S4), run:** K against R reads **+6.67 points** (inside R's own band [4.13, 8.41]; G(20) = −1.11e8). The image that fired R-PRES-COPY is **6.7 points slower than K**. C sits 0.5 below R. That is R0532 revision 2's window plus tiered `memcpy` without the alignment: within the layout noise, as Part A's −1.5 already suggested.
- **Second clause, kept (`specs/window_copy.md:245`):** K's 83.17 is not more than one point below `logs/r0528_P1.log`'s series from line 180 (mean 78.83, `r0530-bench`, unlike). It is 4.3 above it. **Holds.**

## Part 3, the hash part (S3): VOID by the ratified rule

- **Command:** `tools/board_compare.sh logs/r0532_S3.log <ROM> <ADF>` with the exporter built at `16ffce03`, which `refexport --version` reports. Output in `logs/r0532_S3_compare.log`.
- **Output:** `DAMAGED at field 10830: [BH] line 10830 fails its check - fields 0..10829 compared`, then **`PASS over 10830 fields`**. Exit **3**.
- **What the damage is [read]:**
  - Lines 10829 and 10830 of the capture each carry a NUL byte inside a field, and line 10831 is missing entirely.
  - The board's own counters on every status line read `tx_stalls=0`, `bh_drops=0` and `uart_rx_overruns=0`.
  - So the damage happened in transport, between the board's UART and the file [inferred: the board reports no loss].
- **The rule** (spec r3 §6 Part 3, m4, ratified) says "a `DAMAGED` line followed by a `PASS` (exit 3) voids the part **even when that `PASS` is over k ≥ 3,000 fields — deliberate**".
- **Part 3 is therefore void and is to be repeated**, unless Francesco rules otherwise. Every compared field, 0 to 10,829 (3.6 times the 3,000 required), was equal to the host.

## P4: what Francesco saw

"C ed R sono simili in termini di artefatti. K sembra invece presentare leggermente più tearing. Nessuna immagine ha mostrato miglioramenti apprezzabili."

- **Tearing is a known, declared artefact.** It comes from R0510-A's immediate flip, which is not aligned to vsync (`NEXT_BENCH_SITTING.md` §2).
- **K presents about 9 % more fields per wall second than C** (83.17 against 76.00), and every presented field can tear. "Slightly more tearing" is therefore what a faster run of the same mechanism would show [hypothesis: no instrument counts tears].
- Nothing new was reported (no new band, no audio gap).
- Whether this counts as "no artefact he does not already report" (P4) is **Francesco's reading to give**.

## State after this sitting

- **Speed (P1–P3), Part R and the closing test:** all pass.
- **R-PRES-COPY:** can close once Part 3 and P4 stand.
- **Open, both Francesco's:** Part 3 (repeat, or a ruling) and P4 (the tearing reading).
- **R0532 freezes** when both are settled.

## Francesco's decisions on the two open items (2026-10-08)

His words: *"Ripeto la parte 3 per garantire la validità assoluta del log; il tearing osservato è considerato un effetto atteso della maggiore velocità e non un nuovo artefatto."*

- **P4: holds.** The slightly greater tearing on K is an expected effect of the higher speed, not a new artefact.
- **Part 3: repeated, as the ratified rule requires.** The repeat is `NEXT_BENCH_SITTING.md` section 0000000000-b, capture `logs/r0532_S3b.log`. Its verdict decides the freeze.

## Part 3 repeated (S3b, 2026-10-08): void again — two voids, to Francesco

`tools/board_compare.sh logs/r0532_S3b.log <ROM> <ADF>` (exporter at `16ffce03`; `logs/r0532_S3b_compare.log`) printed `DAMAGED at field 11869: [BH] line 11869 fails its check - fields 0..11868 compared`, then `PASS over 11869 fields`, exit **3**.

**The damage, in both captures [read].**
- S3b holds 4 NUL bytes: two at the capture's start, as in every capture, and two inside the run at line 11,867. Line 11,869 is fused with the tail of a later line, so about 70 bytes were lost.
- S3 holds 14 NUL bytes, at a regular 63-byte spacing, plus a lost line.
- Both damages fall about 3.5 to 4 minutes after power-on: after the status line `t=215s` in S3, after `t=235s` in S3b.
- The board's counters stay clean in both: `tx_stalls=0`, `bh_drops=0`, `uart_rx_overruns=0`, `throttled=0x0`.
- **[inferred]** The bytes are lost or corrupted on the receive path: the USB-serial adapter, its driver or the host tty. The board does not drop them. The cause is not determined. Data lost in chunks of about 64 bytes is the shape of USB-packet loss, which is a [hypothesis].

**A deviation in the orchestrator's run sheet, which caused both long captures.** Spec r3 §6 Part 3 says "until the capture shows 3,000 `[BH]` lines **or five minutes, whichever is first**". 3,000 fields is about 75 seconds at this ratio. The run sheet written at Gate 4 (`NEXT_BENCH_SITTING.md` 0000000000 and 0000000000-b) said "5 minutes" only. Captures stopped by the spec's own rule would have ended at about 75 seconds, long before either damage point. Each capture's first 10,830 and 11,869 fields are valid and equal to the host.

**By the ratified rule** ("two void repeats stop the sitting and go to Francesco"), the decision is his.

## Part 3, second repeat (S3c, 2026-10-08): PASS

- **Francesco's choice, after two voids:** option (a), the repeat run as the spec states it. He powered off after 90 seconds ("90 second run was done").
- **Capture:** `logs/r0532_S3c.log`, 4,092 `[BH]` lines.
- **Comparison:** `tools/board_compare.sh logs/r0532_S3c.log <ROM> <ADF>`, with the exporter built at `16ffce03` (`logs/r0532_S3c_compare.log`), printed **`PASS over 4092 fields (script 0 events, host 4094 fields)`**, exit **0**.
- **No `DAMAGED` line.** The capture's three NUL bytes sit at offsets 539, 541 and 542, before the banner, as in every capture.
- **Result:** n = 4,092 ≥ 3,000, so **Part 3 holds**. With D1's layout, the board produces the host's state field for field.

## Verdict

| criterion | result |
|---|---|
| V | holds |
| P1 | holds (r = +2.7e7) |
| P2 / P3 | **inside**: g = +7.17 points, band [4.08, 8.52]; not a shortfall, not a surplus |
| P4 | holds (Francesco: the slightly greater tearing on K is an expected effect of the speed) |
| Part 3 | `PASS over 4092 fields` |
| Part R | +6.67 over R |
| closing test (Q5b) | Gc(20) = −2.20e8 ≤ τ_cyc |
| second clause | 83.17 against 78.83 |

**R0532 passes Gate 4 and freezes. R-PRES-COPY closes.**

Register consequences recorded at the freeze:
- **R-LAYOUT-LOTTERY** is re-homed into ADR-0057's register row 1, as A2 says.
- **R-UART-RX-DAMAGE** is new: bytes are lost on the capture's receive path about 3.5 to 4 minutes into long hash captures. Owner: the next sitting that needs a capture longer than 3 minutes. Trigger: such a sitting is planned. The spec's own stop at 3,000 fields avoids it.
