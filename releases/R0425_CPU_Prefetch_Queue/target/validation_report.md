# R0425 — Bare-Metal Target Validation Report

**Performed by Francesco alone, on the physical Raspberry Pi 4**, on
2026-09-02, from a serial capture at 115200 8N1. R0425 froze declaring
"Host-side only, no bare-metal step"; this is that step, supplied
after the fact. Claude did not perform it and did not simulate it —
the capture below is Francesco's, quoted as received.

## Why this run exists at all

Francesco was following R0422's on-hardware report when the RPi4 image
failed to build on an unrelated stale assertion (see the 2026-09-02
erratum in `CUSTOM_CHIPSET_MILESTONE_STATE.md` §3b). With that
repaired, the image built and he ran it. The run therefore exercises
the FIRST target execution of the model since R0425 changed the CPU.

## Result: R0374 PASS and R0375 PASS

- Firmware entry EL=2, running at EL1; markers 1 through 8 all present.
- `am_machine_init`, `am_memory_load_rom`, `am_machine_reset` → all `AM_OK`.
- SSP=00071234, PC=00FC5678, SR=2700, cck=20, hpos=20, vpos=0, frame=0 —
  every value equal to the expected line the image prints beside them.
- R0375's twenty lines, all intervals inside R0362's ±709 CCK tolerance.

## The finding: the CCK total moved, and it is correct that it moved

| run | steps | colour clocks |
|---|---|---|
| R0375 recorded golden (2026-08-25, pre-R0425) | 26,916,013 | 134,782,605 |
| host, HEAD, today | 26,916,013 | 134,782,603 |
| **target, Francesco's board, today** | **26,916,013** | **134,782,603** |

**Target and host agree exactly**, line for line and total for total.
The determinism claim R0375 was written to establish therefore still
holds, and holds for the post-prefetch model: same binary, same
machine, different platform, identical output. That is the result of
this report.

The −2 CCK against the 2026-08-25 golden is **R0425 doing what
ADR-0035 ratified**. Decision 1 discharges X-C1: STOP reads its opcode
and its immediate through the no-bus resolver and issues no tail
placement, because it halts — so STOP performs zero bus reads and is
EXACT 4(0/0). This guest terminates on STOP. One bus read removed is
4 CPU clocks; the CPU clock is exactly 2 × CCK
(`AM_TIMING_CPU_CLOCKS_PER_CCK`), so the run ends 2 CCK earlier. The
arithmetic closes exactly, with nothing left over.

Bisected rather than inferred: commit `480185e~1` (immediately before
R0425's first implementation commit) produces 134,782,605 on the same
frozen binary; HEAD produces 134,782,603. The step count is identical
in both, and all twenty printed checkpoints are byte-identical, which
is what distinguishes a terminating-instruction change from a timing
drift running through the whole program.

## What this run also exposed

`timed68k` — the target carrying R0365's bit-identity assertion — was
failing, and had been failing since R0425 froze. It is deliberately
outside `verify` (m68k cross toolchain, about a minute of wall clock),
so R0425 completed its Gates without it ever running. The assertion is
now updated to the post-R0425 value, with the reasoning recorded at the
assertion itself, and `timed68k` is green again.

This is the **second** instance in one day of a check that exists but
that nothing evaluates. See the milestone state file for both, and for
the standing rule they produced.

## The capture, as supplied

```
=== Aminds R0374 - Target Configuration ===
[BOOT] 1-2 entry reached, .bss cleared; firmware entry EL=2, running at EL1
[BOOT] 3 building translation tables, enabling MMU + D-cache + I-cache
[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping
[BOOT] 5 C environment live, machine model linked
[BOOT] 6 am_machine_init -> AM_OK
[BOOT] 7 am_memory_load_rom -> AM_OK
[BOOT] 8 am_machine_reset -> AM_OK

--- CPU state after reset ---
D0=00000000 D1=00000000 D2=00000000 D3=00000000 D4=00000000 D5=00000000 D6=00000000 D7=00000000
A0=00000000 A1=00000000 A2=00000000 A3=00000000 A4=00000000 A5=00000000 A6=00000000
USP=00000000 SSP=00071234 PC=00FC5678 SR=2700

--- Timing after reset ---
cck=20  hpos=20  vpos=0  frame=0

--- Expected ---
SSP=00071234  PC=00FC5678  cck=20  hpos=20  vpos=0  frame=0

*** R0374 PASS: the reset ran through the bus, the overlay
    and the ROM window, on the target, with MMU and caches on.

=== Aminds R0375 - R0362's timed guest, on this board ===
Same binary, same machine, different platform: any divergence
below is a porting defect, because nothing else changed.

R0362: two seconds of Amiga time is 7093790 colour clocks (tolerance +/- 709)

  line  1 at cck        625 (first line: no interval yet)
  line  2 at cck    7094413  interval 7093788 cck  (-2 from two seconds)
  line  3 at cck   14188202  interval 7093789 cck  (-1 from two seconds)
  line  4 at cck   21281988  interval 7093786 cck  (-4 from two seconds)
  line  5 at cck   28375770  interval 7093782 cck  (-8 from two seconds)
  line  6 at cck   35469556  interval 7093786 cck  (-4 from two seconds)
  line  7 at cck   42563342  interval 7093786 cck  (-4 from two seconds)
  line  8 at cck   49657128  interval 7093786 cck  (-4 from two seconds)
  line  9 at cck   56750914  interval 7093786 cck  (-4 from two seconds)
  line 10 at cck   63844699  interval 7093785 cck  (-5 from two seconds)
  line 11 at cck   70938485  interval 7093786 cck  (-4 from two seconds)
  line 12 at cck   78032271  interval 7093786 cck  (-4 from two seconds)
  line 13 at cck   85126057  interval 7093786 cck  (-4 from two seconds)
  line 14 at cck   92219843  interval 7093786 cck  (-4 from two seconds)
  line 15 at cck   99313627  interval 7093784 cck  (-6 from two seconds)
  line 16 at cck  106407414  interval 7093787 cck  (-3 from two seconds)
  line 17 at cck  113501198  interval 7093784 cck  (-6 from two seconds)
  line 18 at cck  120594988  interval 7093790 cck  (+0 from two seconds)
  line 19 at cck  127688776  interval 7093788 cck  (-2 from two seconds)
  line 20 at cck  134782562  interval 7093786 cck  (-4 from two seconds)

20 lines, 26916013 steps, 134782603 colour clocks = 38.000 s of Amiga time
host wall clock 20.788 s (generic timer at 54000000 Hz) -> this machine runs at 1.82x real Amiga speed on a Raspberry Pi 4,
built -O2, freestanding AArch64, MMU and both caches enabled.
=== RESULT: ALL CHECKS PASSED ===

*** R0375 PASS ***

[BOOT] done. Halting.
```

## The bigger finding: the target is ~4x slower than R0377 recorded

R0377 measured this exact workload on this exact board, `-O2`, MMU and
both caches on: **5.095 s of wall clock for 38.000 s of Amiga time,
7.45x real Amiga speed**. Francesco's run today, same board, same
flags, same frozen binary: **20.788 s, 1.82x**. That is **4.08x
slower**, which is far outside anything a single unrepeated run could
explain away.

It is not the port. Measured host-side on one machine, Release build,
same frozen guest:

| model at | wall clock | ratio |
|---|---|---|
| `c29928e` (R0396, immediately before the Custom Chipset milestone) | 0.790 s | 48.119x |
| `HEAD` (after R0406-R0425) | 3.139 s | 12.104x |

**3.97x host-side, against 4.08x on the target.** The two agree, so the
cost is in the machine model and not in the bare-metal port, the board,
or the toolchain.

**This is an accumulation, not a defect.** Every `am_machine_step` now
advances the CIA pair, the interrupt backbone, Agnus, bitplane DMA, the
Copper, sprite DMA, audio DMA, disk DMA and the serial UART, none of
which existed at R0396. Some of that cost is the price of the model
being more of an Amiga. Nothing here says a release did something
wrong.

**What it does change is an argument made elsewhere.** 7.45x and
5.095 s are load-bearing figures in
`Aminds_Bare-Metal_Multi-Core_Exec_v1.4.md`, and R0403's blind review
verified them as two of the six figures the multi-core case rests on.
The reference target still runs faster than a real Amiga, so nothing
is broken; but the headroom that argument spends is now roughly a
quarter of what it was, before Denise, Paula output and the Blitter
have been added.

**Recorded, not acted on.** Optimisation is not this release's scope
and must not be smuggled into it (Manifest Sec 6.5). The figures above
are diagnostic measurements taken to attribute a regression, not a
measurement run under R0375's frozen method, which is Francesco's
alone. Owner and reopening trigger are recorded in the milestone state
file.
