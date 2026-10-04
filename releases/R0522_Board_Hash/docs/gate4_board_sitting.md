# R0522 — Gate 4 on the board: Francesco's sitting (ADR-0070 D7), 2026-10-04

Bare-Metal Target Validation performed by Francesco on the Raspberry Pi 4;
the captures are his, the analysis the orchestrator's (Claude Opus 5.5).
Images built from the clean commit `96a8c61b`: `r0522-bench`
(`0f80d9a2c7698acd…`) and `r0522-hash` (`d2db3f58d3fb8446…`, banner
`board-hash=on id=96a8c61be3a5f1c6d9be34e9c01fd5e0fd97498b`). Disk: Bubble
Bobble as `joy.adf`, sha256 `782971fe0598be3e…`, `medium_id`
`19ccdbd06cf7339f` — equal to `oracle fnv` of the host's
`~/Amiga_Floppy/Bubble Bobble.adf`. The comparison's exporter and oracle are
the ones built at `96a8c61b`, kept in `build-r0522-cmp/`.

## 1. The comparison (D7 step 3) — R-0068-BOARD's criterion met

Capture `logs/r0522_Kernel_H_confronto.log` (1,593,134 B, sha256
`7f183b0bbc9b9fca…`; `logs/` is not versioned): power-on, keyboard (1 to start),
joystick play, Ctrl-Amiga-Amiga, keyboard, joystick play again.

| | |
|---|---|
| `[BH]` lines, all valid | **17,702** (fields 0–17,701, ≈ 5 min 54 s) |
| `[BI]` events | 1,613: 1,592 `joy sw`, 5 `key make`, 5 `key break`, 3 `key status`, 7 `pad status`, 1 `key reset` (at 9942:137, the /KBRST) |
| `[BK]` | 0 |
| NUL bytes | 2, at power-on, before the banner |
| `in_refused`, `bh_waits`, `bh_max`, `bh_drops`, `tx_stalls`, `uart_rx_overruns` | 0 on every status line |
| `gen` | 0 throughout |
| **`tools/board_compare.sh`** | **`PASS over 17702 fields (script 1613 events, host 17704 fields)`**, exit 0, 1 min 30 s on the host (`logs/r0522_gate4_compare_confronto.log`) |

Every field the board closed, from power-on through the keyboard, the
joystick, the /KBRST and the reboot that followed, hashed equal to the host
run's at its barriers' fold, with every event applied on the host at the
board's boundary key (the tool's E-line check). The criterion of ADR-0070's
Register (≥ 3,000 equal fields before any `[BK]`, including keyboard,
joystick and one /KBRST) is met, with the note it requires: **the disk-change
path and the mouse were not compared** (D1, D7; R-0070-SWAP, R-0070-MOUSE).

## 2. The stated cost (D7 step 1)

Two runs from power-on to the title, no input, the same card; `gen=0` in
both. Abridged captures in `docs/gate4/`.

| `ratio` at | t=10 s | t=15 s | t=20 s | title (t ≥ 60 s) |
|---|---|---|---|---|
| B `r0522-bench` | 95 | 89 | 95 | 96–97 |
| H `r0522-hash` | 93 | 84 | 90 | 92 |

The hash image costs **about 4 %** of real time (2–5 points in the disk-load
window, 4 points at the title), stated with R0460's 6.3 % image-level
variance, of the same size. Neither image holds 100 % at the title on this
board (R-DN6, already registered). `bh_waits`, `bh_max`, `bh_drops`: 0.
`[BM] insert_us=3605` (ADR-0069's delegated measurement of the power-on
insert's `medium_id`: 3.6 ms, once, before the loop).

## 3. Cost run H compared too (no input)

`logs/r0522_Kernel_H.log`: `PASS over 7336 fields`, then **DAMAGED** — a
receiver burst inserted four NULs into `[BH]` 7333–7335 and lost about three
lines; the board's counters show nothing lost (`bh_drops=0`, `tx_stalls=0`).
Damage, not divergence, as D6 classes it. The NULs led to R19 (the tool drops
NUL like CR; T3 case (c2)); the lost lines stay damage.

## 4. Register

- **R-0068-BOARD: CLOSED** by §1.
- **R-0070-TX**: not triggered (all counters 0 in the compared window).
- **R-0070-KV**: not triggered (no `[BK]`; the /KBRST did not rewind the key).
- R-0070-SWAP, R-0070-MOUSE, R-0070-LOC: open, owners and triggers unchanged.
