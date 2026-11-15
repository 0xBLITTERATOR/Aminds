# The stacked visit of 2026-11-15 - reading

Francesco sat four boots of *Spooky Town* from `run_sheet_visita_it.md`. The images are in `aminds-target-images/` and checked against `SHA256SUMS`. The captures are in this folder as received. Each begins with one to four bytes of line noise, as R0558's did. Every reader was declared in the run sheet before the sitting.

## His words, as received

> R1: nesuun crepitio video OK; R2: nessun crepitio video OK

> completato run 3 il 4 è in corso

> completato anche il run 5

> run 4

The last message corrects the one before: the run sheet has four rows, and the fourth capture is the probe's.

## Validity

| row | capture | banner name and tokens | `FATAL`/`WARNING`/`flip:` | `throttled` | windows |
|---|---|---|---|---|---|
| 1 | `r0559_f_spooky.log` | `r0559-bench-f`, `smp-cores=on flip-core=on flip-cut=on` | 0 | 0x00000000 in 76 of 76 | 76 (t = 5..380) |
| 2 | `r0562a_f_spooky.log` | `r0562a-bench-f`, the same tokens | 0 | 0x00000000 in 77 of 77 | 77 (t = 5..385) |
| 3 | `r0559_s1_spooky.log` | `r0559-bench-s1`, `cores-k=on cores-k-allp=on cores-k-probe=on` | 0 | 0x00000000 in 76 of 76 | 76 |
| 4 | `r0562_probe_spooky.log` | `r0562-probe`, `smp-cores=on flip-core=on flip-cut=on core0-probe=on` | 0 | 0x00000000 in 88 of 88 | 88 `[C0P]` windows (t = 5..440) |

All four captures are valid.

## Rows 1 and 2: rule L (`rule_l_r0559_f.txt`, `rule_l_r0562a_f.txt`; R0558's `rule_l_reader.py`)

| image | windows failing rule L | which | strict late | his ear and eye |
|---|---|---|---|---|
| R0557 shipped (R0558's reading, for comparison) | 17 of 74 | t = 30-50 (to -462,606 us, ratio 97-105), 120, 300-350 | 33 windows | (that sitting) |
| (1) R0559 | **2 of 76** | t = 10 (-37,067 us, 77 late), t = 120 (-7,478 us, 75 late) | 15 windows, 171 fields | "nesuun crepitio video OK" |
| (2) R0559 + R0562 A | **1 of 77** | t = 10 (-28,345 us, 75 late) | 14 windows, 135 fields | "nessun crepitio video OK" |

**Rule L does not hold on either image.** ratio = 100 and throttled = 0 hold in every window of both.

**t = 10 is new.** It read -1,336 us (34 late) on R0555's F and -1,350 us (22 late) on R0557's F. It now reads -37,067 us on (1) and -28,345 us on (2), the worst window of both. The S1 map of row 3 shows the same thing at t = 10: the window's mean core-0 work fell (82,768 to 81,149 cycles a line) but its slowest line rose (`tmax` 100,817 to 106,510). That makes three boots with R0559's code that show it, against two boots without it that do not.
- **Cause: unknown.** One possibility is excluded by reading the code: R0559's payment `aud_lazy_pay` is closed-form, the same cost whatever the debt (`am_chipset.c`, R0559's `b329a372`).

## Row 3: S1 on R0559 (`s1_map_r0559.txt`, against R0558's S1 map of 2026-11-15)

- **Windows with `O_P` over B = 96,450:** 12 on R0558 (t = 35, 40, 300-345); **none** on R0559.
- **Peak:** 100,088 (103.8 %) at t = 40 on R0558; **93,234 (96.7 %)** at t = 40 on R0559.
- **Saving per window, R0558 minus R0559:** median **8,050** cycles a line, maximum 8,749, minimum -630. Gate 0's estimate was 6.5-12.5 k.
- **Slowest line (`tmax`):** at t = 120, 109,363 to 101,945; in the credits, about 110 k to 96-104 k; at t = 10, **up** from 100,817 to 106,510.

## Row 4: the core-0 probe (`r0562_map_probe.txt`; `r0562_map.py`, the thresholds ratified with ADR-0085 A4)

- **Calibration:** 49 cycles a bracket's own reading, 108 its cost to the window.
- **The instrument cost far more than estimated:** 25-47 % of the window in 81 of the 83 read windows, mostly `pres`, which is bracketed once a step. Null N6 therefore voids every column but the clean in those windows. Two windows are fully valid (t = 145 and 210).
- **The pre-declared clean-only fallback applies.** The clean is bracketed once a field, a perturbation of about 100 cycles in about 600,000. Over 83 windows it reads **median 2,083 cycles a line, p25 2,056, p75 2,090, min 1,861**.
- **The reader's decision: "B KEPT"**, at or over 2,000. The median is within 10 % of 2,000, but the quartiles do not straddle it, so the result is not CONTESTED. Because it rests on the fallback, **the decision is his** (A4.5).
- **Against Gate 0:** the clean was computed at 6.0-8.3 k cycles a line and never measured. It measures about a third of that.
- **The two fully valid windows, for the record:**

  | t | draw | `pres` excluding draw | drain |
  |---|---|---|---|
  | 145 | 5,127 | 4,318 | 1,023 |
  | 210 | 4,611 | 4,333 | 800 |

  These are not a basis for any decision.

## What this sitting does not establish

- Whether t = 10 repeats on a second boot of the same image. Three boots with R0559's code all show it, which makes chance unlikely, but nothing more.
- Which part of core 0's work grows at t = 10.
- R0561's effect: image (3) was withheld by his R0561 Q1 a.
