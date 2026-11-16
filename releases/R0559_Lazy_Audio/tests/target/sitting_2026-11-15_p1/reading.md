# The P1 sitting of 2026-11-15 - reading

One boot from `run_sheet_p1_it.md`: `kernel8-r0559p1-r0562a-f-spooky.img` (`18c6e0b1`, built from `c89a304c`) on *Spooky Town*. Capture `r0559p1_r0562a_f_spooky.log`, as received. His word on completion: "fatto". His ear, as received after the first version of this reading: "io no ho sentito crepitii, l'audio per me è perfetto". He has said nothing about the picture.

## Validity

Banner `r0559p1-r0562a-bench-f`, `smp-cores=on flip-core=on flip-cut=on`. No `FATAL`, `WARNING` or `flip: refused/torn` lines. `throttled` = 0 in 76 of 76 windows (t = 5..380). The capture is valid.

## Rule L (`rule_l_r0559p1_r0562a_f.txt`, R0558's reader unchanged)

**1 of 76 windows fails: t = 10, -33,025 us, 76 late fields.** Every other window passes; t = 120 reads -2,152 us. Strict late > 0 in 14 windows, 146 fields in all. **Rule L does not hold.**

## t = 10 across the boots (the `t=10s` status line; `pmu` is core 0's counters)

| image | lead_min_us | late | inst | ipc_x100 | fill_min |
|---|---:|---:|---:|---:|---:|
| R0557 F (2026-11-14) | -1,350 | 22 | 10,862,335,551 | 144 | 1,836 |
| R0559 F | -37,067 | 77 | 10,474,390,326 | 139 | 493 |
| R0559 + R0562 A F | -28,345 | 75 | 10,457,831,944 | 139 | 725 |
| R0559 + P1 + R0562 A F | -33,025 | 76 | 10,300,565,943 | 137 | 572 |

- P1 removed about 157 M instructions from the window, against about 168 M expected (79 fields x 312 lines x 6,810).
- **The lateness did not move.** R0557 executed more instructions in the same window and was on time.
- **Conclusion:** the research's cause (R-SPOOKY-T10, `c15c7539`) is real in the instruction count, but it does not explain t = 10's lateness, or not alone.
- **Not established:** what does explain it. The counters do not separate work from waiting.
- **A hypothesis only, not a finding:** `fill_min` at t = 10 is 493-725 on every boot with R0559's code and 1,836 on R0557's.
