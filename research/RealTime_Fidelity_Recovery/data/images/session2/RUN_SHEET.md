# Session 2 — run sheet (seven images, about fifteen minutes; Francesco's alone)

Built from `research/rt-fidelity` rebased on main cef4388 (R0432 and
R0433 merged): the engine is the frozen gated one; the research guards
are inert; the PMU and boot-marker code exist only in the images that
name them. Every capture: `picocom --baud 115200 --logfile
rtf2-<NN>-<IMAGE>.log /dev/ttyUSB0`; wait for `*** R0375 PASS ***` or a
failure line; then

```sh
tr -d '\r\000' < rtf2-<NN>-<IMAGE>.log | sed -n '/^  line  1 /,/of Amiga time$/p' > rtf2-<NN>-<IMAGE>.observed
diff tests/execution/frozen/rulez68k.golden rtf2-<NN>-<IMAGE>.observed
```

(the expected diff is the one line `134782605` vs `134782603` — R0425's
recorded X-C1; anything else is a defect). Precondition per capture:
`26916013 steps, 134782603 colour clocks`. Record clock time and idle
gap between captures.

| order | image | what it answers | proof of life |
|---|---|---|---|
| 1 | **BASE_GATED** | the figure R0432 and R0433 owe (RTF-3's campaign); how much of the 140.4 s the two gates recover on the target | R0374 banner, twenty lines, `RESEARCH VARIANT: BASE_GATED` |
| 2 | **PMU_GATED_SET1** | the cost class, overflow-safe (wraps counted); **the ARM clock and throttle state, at start and end** (`CLOCK at start: ARM rate … Hz, max … Hz, throttled …`) | the `PMU:` header, the two `CLOCK` lines; `no reply` on a CLOCK line means the mailbox call did not work — record and continue |
| 3 | **PMU_GATED_SET2** | the memory/TLB side of the same | ditto |
| 4 | **BOOTMARK_BASE** | control: proves the marker itself works on this board — the ACT LED should light at power-on and go OFF as the banner appears | LED on then off; the banner |
| 5 | **BOOTMARK_MCPU** | the `-mcpu=cortex-a72` no-boot: LED stays ON and no text → hangs in C entry / `uart0_init`; LED never lights → the image does not run at all; LED off, no text → UART misconfigured; text → the session-1 failure was not the flags | watch the LED |
| 6 | **BOOTMARK_MCPU_STRICT** | the alignment hypothesis: if this boots and 5 does not, the cause is an unaligned access on Device memory | as 5 |
| 7 | **BOOTMARK_O3_STRICT** | the same for `-O3` | as 5 |
| 8 | BASE_GATED again | drift bound | as 1 |

Write down, per boot-marker image: LED never lit / lit and stayed / lit
then off; any text. Logs to `data/images/target2/`.
