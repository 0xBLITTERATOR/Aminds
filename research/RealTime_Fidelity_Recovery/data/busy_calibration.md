# busy68k — the busy-machine timed guest: calibration and host result

**What it is.** `tests/execution/busy.c`, rulez.c's sibling: it opens a
one-bitplane display (BPU=1, BPLEN, the standard $2C81/$2CC1 window and
$38/$D0 fetch), runs a Copper colour-bar list that reloads at every
vertical blank, and plays audio channel 0 on a looped sample — then
burns calibrated cycles for twenty 2-second lines exactly as rulez.c
does. With those engines live, R0432/R0433/R0434's quiescence gates
stay DISENGAGED for the whole run, so it measures the BUSY machine. It
runs under the same `am68k_timed_check` harness (its line text passed as
the harness's optional second argument, "Amind Busy!!").

**Calibration.** Bitplane DMA steals the CPU's even slots inside the
display window, so each SUBQ.L/BNE delay iteration costs more colour
clocks than the idle 10.015; `DELAY_ITERATIONS` is therefore smaller
than rulez.c's 708276. Measured on the model against the 7,093,790-CCK
line target:

| DELAY_CAL | line interval | (from 2 s) | 20-line total |
|---|---|---|---|
| 708276 (rulez's) | 7,101,774 | +7,984 | 134,802,xxx |
| 707460 | 7,093,590 | −200 | 134,782,240 |
| 707465 | 7,093,656 | −134 | 134,783,186 |
| **707470 (chosen)** | **7,093,686** | **−104** | **134,784,170** |

707470 centres the interval within 104 CCK of two seconds (the harness
tolerance is ±709) and gives a twenty-line total of 134,784,170 CCK —
1,567 CCK (0.001%) from rulez.c's 134,782,603, so the busy and idle
guests run the SAME Amiga time and their wall clocks compare
like-for-like.

**Host result (this development host, Release, all three gates in main).**

| guest | host wall clock | ×real Amiga | ns/CCK |
|---|---|---|---|
| rulez (idle) | 3.151 s | 12.06× | 23.4 |
| **busy68k** | **5.224 s** | **7.27×** | **38.8** |

**The busy machine costs 1.66× the idle machine per colour clock on the
host** — the first direct busy/idle measurement, and the evidence that
the engines are genuinely working (the gates are not engaging). The
target figure is Francesco's: a bare-metal busy image
(`BUSY_GATED`, built on `research/rt-fidelity`) joins the next session's
set; scaled by the host→target factor the gated engines carry (§9.3),
the busy target is expected around 30–35 s / ~1.1× — near or just below
real time, which is the number that decides whether Platform Output can
be approached with a net.
