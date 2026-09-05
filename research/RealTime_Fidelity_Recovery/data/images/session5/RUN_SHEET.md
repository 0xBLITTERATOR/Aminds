# Session 5 — the busy machine with the build reserve (one capture, ~4 minutes; Francesco's alone)

**BUSY_O3_MCPU_LTO**: the busy guest (session 4's, all three gates) built
with the R0374 §8 reserve — `-O3 -mcpu=cortex-a72 -flto`. It turns
session 3's idle-measured −24% into a MEASURED busy figure, which is the
evidence the RTF-2 spend decision (point 1) needs. **Measuring is not
spending** (RTF-1's rule): no release carries these flags until Francesco
decides.

Capture as before; logs to `data/images/target/rtf-s5-01-BUSY_O3_MCPU_LTO.log`.
The golden diff is against `busy68k.golden` (the reserve changes only the
compiler, not the model, so the twenty lines must be byte-identical bar
the totals-line rounding). The wall-clock line is the measurement.

Expected, from the idle reserve −24% applied to the busy 46.841 s: ≈ 35.6 s,
≈ **1.07×** — just above the 1.0× floor, short of the 1.25× margin. If the
capture confirms it, the decision in `attribution.md` §10.2 is Francesco's:
spend the one-shot reserve (RTF-2), add the structural lever E1 (its own
ADR), accept 1.0× without the margin, or change platform.

| image | measures | proof of life |
|---|---|---|
| BUSY_O3_MCPU_LTO | the busy machine + the full build reserve | banner, twenty `Amind Busy!!` lines, `*** R0375 PASS ***`, `RESEARCH VARIANT: BUSY_O3_MCPU_LTO` |
