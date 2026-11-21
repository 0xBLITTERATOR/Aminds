# R0563 A3: the board sitting of 2026-11-21

Boots 1, 5, 6, 7 (his "2-4: salta"). His words, as received: **"run 1 5 6 e 7 completati"**. His words on Spooky Town (asked for boots 1 and x1 together), as received: **"nessun rallentamento né crepitio"**.

| boot | log | banner | reading | verdict |
|---|---|---|---|---|
| 1 | `r0563_c1_f_spooky.log` | `r0563a3-f`, disk-menu=on, Spooky Town | `rule_l_reader.py`: 76 windows, **2 fail**: t=10 `lead_min_us` -39,498 (late 79), t=120 -10,525 (late 78); `throttled` 0 | **RULE L DOES NOT HOLD** |
| 5 | `r0563_c5_h_sota.log` | `r0563a3-h id=baa3af27...` | `board_compare_exit.sh`: PASS over 6,121 fields (>= 3,100), then DAMAGED at [BH] 6121 (lost UART lines); exit 3 | PASS (criterion met before the damage) |
| 6 | `r0563_c6_h_capricorn.log` | `r0563a3-h id=baa3af27...` | PASS over 11,769 fields (>= 4,700), power-off tail; exit 0 | PASS |
| 7 | `r0563_c7_h_wb13.log` | `r0563a3-h id=baa3af27...` | PASS over 9,523 fields (>= 3,100), then DAMAGED at [BH] 9523 (lost UART lines); exit 3 | PASS (criterion met before the damage) |

## Boot 1 against the earlier Spooky Town F boots (same reader)

| image | t=10 lead_min_us / late | t=120 lead_min_us / late | core-0 PMU inst t=10 / t=120 | brmis t=10 / t=120 |
|---|---|---|---|---|
| R0559 F1 (`t10b_f1_spooky.log`) | -1,810 / 46 | -2,204 / 56 | – | 22.27M / 25.32M |
| R0564 shipped (`r0564_c1_f_spooky.log`) | -2,258 / 46 | -2,860 / 69 | 10,521.7M / 10,261.6M | 22.81M / 25.32M |
| A2 stack (`stack_c2_f_spooky.log`) | -46,940 / 79 | -8,872 / 77 | 10,659.2M / 10,418.2M | 22.87M / 25.67M |
| **A3** (`r0563_c1_f_spooky.log`) | **-39,498 / 79** | **-10,525 / 78** | **10,489.2M / 10,239.7M** | 23.27M / 26.23M |

**Reading.** A3 removed the per-step instruction cost that Gate 1 rev3 blamed for A2's failure: core 0 executes *fewer* instructions than the base in both windows. The failure remains almost unchanged. So that attribution was wrong or incomplete, and the cause is elsewhere: either the emulated workload itself under CC-41 (identical between A2 and A3 on the PC), or an effect on the board that the host cannot see. A deep investigation is running (`board_investigation.md`). A3 is **not freezable** as it stands; no further board row until the cause is known.

## The research boot x1 (V2a), 2026-11-21

His words, as received: **"avvio x1 completato"**. Image `kernel8-r0563-x1-f-spooky-v2a.img` (sha256 `3eb38e99...`, branch `research-r0563-v2a` `f03f8b28`), banner `r0563v2a-f`, disk Spooky Town, log `r0563_x1_f_spooky_v2a.log`; no `FATAL`/`WARNING`; `throttled=0x00000000` in all 76 status lines.

`rule_l_reader.py`: 76 windows, **0 fail; RULE L (restated) HOLDS**. t=10 `lead_min_us` -2,545 (late 47); t=120 -4,388 (late 71); 132 late fields in all.

| image | t=10 | t=120 |
|---|---|---|
| R0564 shipped | -2,258 | -2,860 |
| A3 as sat | -39,498 | -10,525 |
| **V2a (research)** | **-2,545** | **-4,388** |

**Reading, against the rule declared before the boot (`run_sheet_v2a.md`): CONFIRMS.** The cause of A3's failure was the shape the compiler gave the per-colour-clock function after A2's split of `derive_ipl` (why that shape costs time on the board's processor is not established; one boot). At t=120 V2a is 1,528 us later than the shipped machine (612 us inside the limit; the same shipped image booted twice differed by 246 us there). Its cause is not established: A3's step loop (poll and stamps) still differs from the shipped one and is a candidate, but the investigation did not separate it (`board_investigation.md` section 8). *(2026-11-21, after the blind Gate 2 review of D-A3.8, C-3: this sentence attributed the t=120 residual to A3's step loop, which the investigation does not establish. Fixed, not worked around.)* His words for boots 1 and x1: **"nessun rallentamento né crepitio"**.
