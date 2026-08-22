# R0325 — Accuracy Classification

**Classification (Manifest Sec 17.6 / Sec 4.2): Cycle-Accurate at CCK
granularity for the master clock and the non-interlaced beam counters,
with one documented hypothesis and explicitly disclosed scope
boundaries.**

- The unit of machine time is the colour clock, exactly as the AHRM
  defines the horizontal count ("One horizontal count takes one cycle of
  the system clock (processor is twice this)"). The 68000 clock is
  modelled as exactly 2 × CCK — an exact ratio, verified against both
  quoted CPU frequencies (7.09379 / 7.15909 MHz). Nothing is approximated
  or rounded.
- Line lengths (PAL 227; NTSC 227/228 alternating) and non-interlaced
  frame lengths (312 / 262 lines) are transcribed from the AHRM; the
  resulting per-frame totals (70,824 / 59,605 CCK) are exact arithmetic on
  those figures and are asserted by tests.
- **H-1 (hypothesis, disclosed):** which NTSC lines are the long ones is
  not stated in the primary source consulted. The adopted convention (odd
  `vpos` → 228 CCK) is deterministic and isolated in one function; it
  affects no display-visible behaviour ("The display sees all these lines
  as 227 1/2 color clocks long") and only becomes load-bearing for
  Copper WAIT positions on NTSC long lines — Custom Chipset milestone
  territory, where it must be verified before anything depends on it.
- **Not modelled, by scope:** interlaced long fields (313/263 lines — the
  Agnus LOF bit); the VHPOSR register encoding of beam position; genlock
  clock variation; any participant other than the clock itself (no CPU,
  DMA, Copper, blitter, display, or audio time is spent yet — the step is
  one idle CCK). Each is a later Release's explicit job (ADR-0013, Future
  Implications), not a silent approximation here.
- **No relationship to host time** is modelled or implied; the machine's
  behaviour is a pure function of the number of `am_machine_step` calls
  (Manifest Sec 17.2). Real-time pacing belongs to the platform layer.
- The Hz values are documentation constants, asserted by tests so they
  cannot drift silently (Sec 7.2), and are never used in machine
  arithmetic.
