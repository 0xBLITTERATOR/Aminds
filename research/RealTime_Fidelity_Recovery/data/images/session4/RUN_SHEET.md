# Session 4 — the busy machine (one capture, ~3 minutes; Francesco's alone)

Built from `research/rt-fidelity` (main + R0432/R0433/R0434, all three
gates). **BUSY_GATED** embeds the busy-machine guest (`busy68k.bin`,
sha256 da85ec84…): a live one-bitplane display, a Copper colour list and
audio channel 0, so the gates are DISENGAGED and the run measures the
machine while it is doing something — the workload the criterion's
"sustained" needs and that no target capture has yet exercised.

| image | sha256 (16) | measures | proof of life |
|---|---|---|---|
| **BUSY_GATED** | 164e0198a191af59… | the busy machine on the reference target | R0374 banner, then twenty `Amind Busy!!` lines with cck readings; `*** R0375 PASS ***`; `RESEARCH VARIANT: BUSY_GATED` |

Capture: `picocom --baud 115200 --logfile rtf-s4-01-BUSY_GATED.log
/dev/ttyUSB0`; wait for `*** R0375 PASS ***` or a failure line; then

```sh
tr -d '\r\000' < rtf-s4-01-BUSY_GATED.log | sed -n '/^  line  1 /,/of Amiga time$/p' > rtf-s4-01-BUSY_GATED.observed
diff tests/execution/frozen/busy68k.golden rtf-s4-01-BUSY_GATED.observed && echo IDENTICAL
```

The diff is against the BUSY golden (`busy68k.golden`), not rulez's; the
only line that may differ is the totals line's colour-clock count if the
target's X-C1 applies (as it does for rulez: 134,784,170 → 134,784,168).
The wall-clock line is the measurement. Expected, from the host busy/idle
ratio (1.66×) and the idle target 22.4 s: **~35–40 s, ~1.0×** — near real
time, the number that says whether the busy machine holds and whether
Platform Output can be approached with a net.

Logs to `data/images/target/`.
