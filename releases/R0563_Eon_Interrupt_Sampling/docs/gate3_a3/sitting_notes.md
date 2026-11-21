# R0563 A3: the board sitting of 2026-11-21

Boots 1, 5, 6, 7 (his "2-4: salta"). His words, as received: **"run 1 5 6 e 7 completati"**. He has not yet said whether he heard slowdowns or crackle on boot 1.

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

**Reading.** A3 removed the per-step instruction cost that Gate 1 rev3 blamed for A2's failure: core 0 executes *fewer* instructions than the base in both windows. The failure remains almost unchanged. So that attribution was wrong or incomplete, and the cause is elsewhere: either the emulated workload itself under CC-41 (identical between A2 and A3 on the PC), or an effect on the board that the host cannot see. A deep investigation is running (`board_investigation.txt` when it reports). A3 is **not freezable** as it stands; no further board row until the cause is known.
