# The F1 research boot of 2026-11-15 - reading

One boot from `run_sheet_f1_it.md`: `kernel8-t10b-f1-spooky.img` (`872e33ac`) on *Spooky Town*. Capture `t10b_f1_spooky.log`, as received. His word on completion: "fatto". His ear and eye, as received after the first version of this reading: "Non ho notato nessun rallentamento e nessun crepitio".

## Validity

Banner `t10b-f1-bench-f`, `smp-cores=on flip-core=on flip-cut=on`. No `FATAL`, `WARNING` or `flip: refused/torn` lines. `throttled` = 0 in every window. 75 windows (t = 5..375). The capture is valid.

## The declared test: t = 10

`lead_min_us` = **-1,810 us** (46 late fields). That is above -5,000 us, so by the reading declared before the sitting **the hypothesis is confirmed**: the loop split was the cost.

| image | t = 10 lead_min_us | late | fill_min | inst |
|---|---:|---:|---:|---:|
| R0557 F | -1,350 | 22 | 1,836 | 10,862,335,551 |
| R0559 + P1 + R0562 A F | -33,025 | 76 | 572 | 10,300,565,943 |
| **+ F1** | **-1,810** | 46 | 1,787 | 10,535,623,147 |

## Rule L over the whole capture (`rule_l_t10b_f1.txt`, R0558's reader unchanged)

**0 of 75 windows fail. RULE L HOLDS.** The worst windows are t = 315 (-2,546 us), t = 165 (-2,534), t = 340 (-2,533), t = 120 (-2,204, 56 late) and t = 10 (-1,810). Strict late > 0 in 14 windows, 116 fields in all.

## Caveat

This is a research image: verify and the Oracle on four titles were not run on it. F1 must go into R0559 with its full proofs before any freeze.
