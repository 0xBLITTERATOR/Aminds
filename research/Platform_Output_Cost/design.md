# Platform Output cost measurement — design (RTF-3 closure input)

**Type:** Research activity (Roadmap §6 — no Gates, no Freeze; produces a
measurement, may be discarded). **Opened:** 2026-09-06, on Francesco's
"procedi" after R0438's D5 closed (Paula audible on the Pi 4).

## Why

RTF-3 closure (the live register, `CUSTOM_CHIPSET_MILESTONE_STATE.md`) is
gated on the **Platform Output cost** measured on the target: how much the
display framebuffer fill (R0436) and the audio tap+drain (R0438) charge
against the machine's real-time budget. The condition (Francesco,
2026-09-05): if Platform Output erodes the busy machine **below 1.25×**,
RTF-3 closure suspends and E1's evaluation opens. ADR-0046 R3 requires the
audio-path cost and the R0436 framebuffer-path cost recorded **together**.

Crucial distinction (recorded honestly): R0436/R0438's bring-ups proved
the paths WORK (a picture; a tone). They did NOT measure the COST — the
CPU charge the physical output adds. The bring-ups are smoke tests run at
whatever speed; a cost figure needs the frozen **R0375 timed method** (a
fixed-CCK guest, wall-clock via the ARM generic timer, ratio = Amiga time
/ wall clock = × real-Amiga speed).

## What is measured — one boot, three timed runs (scarce-session rule)

The **busy** guest (`tests/execution/busy.c`: one bitplane fetched every
line, a Copper colour-bar list reloaded each VBL, audio channel 0 looping
— calibrated to the same 134,782,603-CCK budget as the idle R0375 guest,
so a busy/idle ratio is like-for-like) is the worst case the 1.25×
criterion cares about. Embed it on target (`guest_image_busy.h` via
`embed_guest.py`) and time it THREE ways in one boot, each over the full
CCK budget, each reporting its ratio:

1. **busy, NO sinks** — reproduces the R0435 busy baseline (~1.30× with
   the reserve). The control: it must match, or the instrument is wrong.
2. **busy + framebuffer sink** (display → VideoCore framebuffer filled
   per line) — the ratio drop from (1) is the **framebuffer-path cost**.
3. **busy + framebuffer + audio sink** (display + audio tap per 64 CCK +
   opportunistic PWM drain) — the drop from (2) is the **audio-path
   cost**, and this ratio is the **combined Platform Output figure** the
   RTF-3 decision reads.

Each run is the same 134,782,603 CCK, so the three ratios compare
like-for-like (measurement-discipline: identical workload). Audio quality
is irrelevant here — the drain is opportunistic (drops when the FIFO is
full); we measure only the CPU charge of the tap+drain, not fidelity.

## The decision rule (Francesco's condition, applied to run 3)

- Run 3 ratio **≥ 1.25×** → Platform Output does NOT erode below the
  criterion → **RTF-3 closes** (sustained ≥ 1.25× with the reserve, the
  physical output active).
- Run 3 ratio **< 1.25×** → Platform Output erodes the margin → **RTF-3
  closure SUSPENDS and E1 (next-event scheduling) evaluation opens** — and
  per the measurement-discipline memory, E1 is opened only on a per-engine
  PMU-per-function profiling session, never a projection.

The figure is thermally-stabilised per the "recovered" definition (a
declared margin, the reserve's state named). The reserve is spent (R0435);
the number carries that.

## What this activity builds (host-side; the run is Francesco's)

- `guest_image_busy.h` embedded from `busy68k.bin` (the same frozen busy
  guest R0435 used).
- A target measurement stage (a build variant or an added stage) that
  runs the busy guest three ways with the R0375 timed method and prints
  three ratios, plus the sink counters (framebuffer lines drawn; audio
  produced/drained) so the run is self-checking.

The measurement RUN is Francesco's bare-metal session (§34.5) — the one
session that produces both owed costs together (R3).

## Honesty / residuals

- The busy guest's Copper/bitplane exercise the display but are not a real
  program; the cost is the framebuffer FILL + audio tap/drain per unit
  time, which is content-independent enough for a worst-case charge. A
  real Historical-Boot workload may differ; trigger to revisit: the first
  Kickstart run with physical output.
- The PWM drain is opportunistic (unpaced) here to measure CPU charge;
  the elastic release's paced drain has a different (bounded) cost — noted
  so the figure is read as "the tap+opportunistic-drain charge", not the
  elastic release's.
