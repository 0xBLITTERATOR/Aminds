# R0460 — Specification: the PMU measurement instrument (Platform Output)

**Gate 1.** Behaviour, constraints, interfaces, acceptance and validation
for the instrument ADR-0057 D2 decides. It is written against the project's
own prior art (`research/RealTime_Fidelity_Recovery/attribution.md`,
`src/hal/rpi4/am_pmu_rpi4.c`, commit `77acada7`), not beside it.

## 1. What it is for

To answer "why is this image slower than that one?" with a measurement.
Today the project can only observe that it is.

## 2. Interface

One HAL unit, `src/hal/rpi4/am_pmu_rpi4.c/.h`, extended (not duplicated):

```c
/* Programme the six event counters and the cycle counter, reset them,
 * enable, and probe. Returns 1 when the probe shows the counters
 * advancing, 0 when they do not: a 0 VOIDS the reading and must be
 * printed as such, never silently ignored. */
int      am_pmu_rpi4_begin(void);
/* Poll PMOVSCLR_EL0, accumulate one software high word per counter and
 * clear the flags. Cheap: one mrs, and an msr only when a flag is set. */
void     am_pmu_rpi4_poll(void);
/* Stop counting and latch: 64-bit totals = counter + (wraps << 32). */
void     am_pmu_rpi4_end(am_pmu_rpi4_reading_t *out);
```

`am_pmu_rpi4_reading_t` carries, per counter, the 64-bit total and its wrap
count; plus `PMCCNTR_EL0`, `PMCR_EL0.N`, `PMCEID0_EL0`, `PMCEID1_EL0`,
`MIDR_EL1`, `CNTFRQ_EL0`, and the probe's verdict.

**Ownership (§15.6).** The counters' shadow state — the wrap high words and
the snapshot — belongs to this unit alone. The prior instrument split it
(`g_pmu_wraps` in `guest.c`, the reads in `am_pmu_rpi4.c`); this one does
not.

**Boundary (§14.3, ADR-0008).** Every `mrs`/`msr` lives in this unit. The
model never sees a PMU register, and nothing is added to `src/machine`.

## 3. The counters, and why each

| # | register | event | number | why |
|---|---|---|---|---|
| — | `PMCCNTR_EL0` | cycles | — | **64-bit in AArch64**, so it cannot wrap over an 11-second run. It does not consume an event counter |
| 0 | `PMEVCNTR0` | `INST_RETIRED` | `0x08` | the workload's identity, and the denominator of every rate |
| 1 | `PMEVCNTR1` | `L1I_CACHE_REFILL` | `0x01` | the instruction side's misses |
| 2 | `PMEVCNTR2` | `L1I_CACHE` | `0x14` | their denominator — a refill count without one cannot be compared between images |
| 3 | `PMEVCNTR3` | `BR_MIS_PRED` | `0x10` | the branch predictor |
| 4 | `PMEVCNTR4` | `BR_PRED` | `0x12` | its denominator |
| 5 | `PMEVCNTR5` | `L1D_CACHE_REFILL` | `0x03` | the data side, which the layout also moves |

**What is deliberately not counted, and why.** `L2D_CACHE_REFILL` (`0x17`)
and `MEM_ACCESS` are dropped: the project's own reading of this board
(`attribution.md` §9.3) puts L2 refills at 185 in an entire run, so an L2
counter cannot pay for a 7 % loss, while the two denominators can turn a
front-end change into a **rate** — which is the mechanism the same reading
leaves standing. The choice is recorded so a later reading can reverse it.

## 4. Sequence, exactly

Programming, once, before the timed run:
1. `MDCR_EL2.TPM` and `TPMCR` are already clear — `boot.S` clears them
   unconditionally (§7 below).
2. `PMCR_EL0.E = 0` (stop), then for each counter *n*:
   `PMSELR_EL0 = n`; `PMEVTYPERn_EL0 = event` with **P = U = 0** so EL1 and
   EL0 both count (the reset value is not architecturally guaranteed).
3. `PMCCFILTR_EL0 = 0`.
4. `PMOVSCLR_EL0 = 0xFFFFFFFF` (clear stale flags).
5. `PMCNTENSET_EL0 = 0x8000003F` (six event counters and the cycle
   counter).
6. `PMCR_EL0 |= E | P | C | LC`, then `isb`.
7. **The probe:** read every counter, spin a loop the compiler cannot
   remove, read again. Every enabled counter that is expected to advance
   must have advanced. A failure returns 0 and the reading is void.
8. Read and record `PMCR_EL0.N`, `PMCEID0/1_EL0`, `MIDR_EL1`, `CNTFRQ_EL0`.

During the run: `am_pmu_rpi4_poll()` **at the twenty line boundaries of the
frozen R0375 guest**, which are ~0.55 s apart.
- **The margin, derived.** The fastest counter is `INST_RETIRED`: at the
  IPC this board measured (2.16) and ~1.5 GHz, that is ~3.2×10⁹ per second,
  so 2³² is reached in ~1.3 s. A poll every 0.55 s is a **2.4× margin**
  against a double wrap, which is the only thing that loses a count.
- **No poll is inside the model's step loop**, and none is inside
  `src/machine`. The cost is twenty reads in a whole run.

After the run: stop (`PMCR_EL0.E = 0`), one last poll, latch the totals.

## 5. What it prints

One block, after the timed run and before any other print, on every image
of the matrix:

```
[PMU] midr=0x… n=6 pmceid0=0x… probe=ok cntfrq=54000000
[PMU] cycles=… inst_retired=…(w=…) l1i_refill=…(w=…) l1i=…(w=…)
[PMU] br_mis=…(w=…) br_pred=…(w=…) l1d_refill=…(w=…)
[PMU] ipc=… l1i_miss_per_1k_inst=… br_mis_pct=… l1d_miss_per_1k_inst=…
[PMU] throttled=0x… temp=…
```

**A counter printed without its wrap count is unreadable** and the reading
is void for that counter. The derived rates are printed because the rule
reads rates, not raw counts.

## 6. Cost, and the perturbation it causes

- Per step: **nothing**. Per line boundary: one `mrs`, and an `msr` only on
  an actual overflow. Twenty times per run.
- The instrument's own code changes the image's layout, which is the
  subject of the release. Every image in the matrix carries it, so the
  comparisons inside the matrix are like-for-like; and because D5 ships it
  in the image rather than behind a build switch, **the images measured and
  the image shipped share a layout**. Boot 1's reading against the
  sitting's 3.410× measures the instrument's own displacement, and that is
  reported.

## 7. What changes outside this unit

- **`src/hal/rpi4/boot.S`:** the `MDCR_EL2.TPM`/`TPMCR` clear moves out of
  `#ifdef AM_ENGINE_PROFILE` and becomes unconditional, because the
  instrument now ships. **This is a change to the bare-metal bootstrap
  (ADR-0008's boundary, §6.3)**, it is named in ADR-0057 D2, and ADR-0008 is
  annotated in place at Gate 3.
- **`src/hal/rpi4/guest.c`:** the twenty line boundaries call the poll. No
  other call site.
- **`main.c`:** prints the block.
- **`tools/check_rpi4_boot_image.sh`:** a clause that the `mrs`/`msr` of
  the PMU appear only in `am_pmu_rpi4.c` and `boot.S`.

## 8. Acceptance

1. **Host:** a unit test of the wrap arithmetic and the rate derivation
   (the register access is target-only; the arithmetic is not).
2. **Target, on the first boot of the matrix:** `probe=ok`, `n=6`,
   `PMCEID0` covering the six events, and every counter's wrap count
   printed.
3. **Validity, from the reading itself:** `INST_RETIRED` within ±0.5 % of
   the same image's other boots (the guest's UART busy-waits vary per boot,
   so identity is not achievable and is not required — Gate 2 attempt 1's
   C-7); the step and CCK counts identical to the unit, which they are by
   construction.
4. **`IPC = INST_RETIRED / cycles` is plausible** (0.5–3.0 on a 3-issue
   core). An implausible IPC means a lost wrap and voids the reading — the
   check the 2026-09-04 session did not have.
