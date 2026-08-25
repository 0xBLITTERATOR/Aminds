# R0377 — Target Performance Measurement

**Status:** **SATISFIED BY R0375. Identifier retired, never reused
(Manifest §10.1).**
**Date:** 2026-08-25 — **Code delivered here:** none.

## Why this release has no content

The campaign brief §1 lists R0377 as *"Wall-clock timing of R0362's
38-second workload on the target, with configuration recorded for
comparison against future releases."*

**The brief's own §5.3 places that work inside R0375** — *"R0375:
Performance measurement"* — specifying the ARM generic timer, R0363's
configuration-on-the-same-line rule, and the expected-duration bound. §1
and §5.3 assign the same work to two releases; §5.3 is the detailed one
and is the one that was implemented.

## The measurement, recorded here so it is citable

Taken on the reference platform on **25/08/2026**, validated by
Francesco, in the configuration this project ships:

| | wall clock for 38.000 s of Amiga time | ratio to real Amiga speed |
|---|---|---|
| **Raspberry Pi 4, `-O2`, MMU + I-cache + D-cache** | **5.095 s** | **7.45×** |
| development host, Apple M1 Pro, `-O3` | 0.770 s | 49.38× |

- ARM generic timer frequency: **54 MHz** (`CNTFRQ_EL0`).
- Workload: R0362's frozen guest, SHA-256 `b9137c74…`, 547 bytes,
  26,916,013 instructions, 134,782,605 colour clocks.
- The host is **6.6× faster per core** than the Pi 4 on this workload.

**This is a fact recorded, not a comparison run.** There is deliberately
no baseline configuration to measure it against: Francesco's standing
instruction for this campaign was *"niente configurazioni intermedie e
niente misure comparative — si punta direttamente alla configurazione
target"*, and the configurations that would have supplied a baseline are
ones this project will not ship.

For context only, the host's own history: 0.469× at `-O0`, 2.477× at
`-O3`, 49.381× after R0365's direct dispatch index.

## How to repeat it

`releases/R0375_Guest_On_Hardware/target/validation_report.md` is the
method: same frozen binary, same capture procedure, same diff against
the committed golden. A future performance release re-runs that, it does
not invent a new measurement.

## What it means

**7.45× real Amiga speed on the reference platform is comfortable
headroom**, not an uncomfortable figure. That matters because the Custom
Chipset milestone will spend some of it.

Two obvious untaken steps are already registered in R0374 §8 and are
**not** taken here: `-O3` rather than `-O2`, and `-mcpu=cortex-a72`
rather than the generic AArch64 baseline. Each is a separate decision
with its own measurement, and bundling either into this campaign is
exactly what §8 forbids.

**If Francesco wants a formal performance release regardless, say so and
it will be opened.**
