# R0460 — Specification: the PMU measurement instrument (Platform Output)

**Gate 1.** Behaviour, constraints, interfaces, acceptance and validation
for the instrument ADR-0057 D2 decides. It is written against the project's
own prior art (`research/RealTime_Fidelity_Recovery/attribution.md`,
`src/hal/rpi4/am_pmu_rpi4.c`, commit `77acada7`), not beside it.

## 1. What it is for

To answer "why is this image slower than that one?" with a measurement.
Today the project can only observe that it is.

## 2. Interface

One HAL unit, `src/hal/rpi4/am_pmu_rpi4.c/.h`, extended (not duplicated).

**Two things about that unit change, and they are named because they are
contracts, not details** (Gate 2 attempt 2, N-12):
- the unit is today **entirely inside `#ifdef AM_ENGINE_PROFILE`**, and its
  header says *"Compiled only into the research build … never the shipped
  kernel"*. The measurement API below **ships**, so that guard and that
  sentence are removed for it;
- **`am_engine_prof_now()` and the engine-profile hooks stay behind
  `AM_ENGINE_PROFILE`.** The model's profile cycle source must not ship
  with the instrument.
- The wrap logic is **recovered from commit `77acada7`**, which is not an
  ancestor of `main` and whose code is not in the working tree: Gate 3
  ports it rather than citing it.

The interface:

```c
/* Programme the six event counters and the cycle counter, reset them,
 * enable, and probe. Returns 1 when the counters that MUST advance did:
 * PMCCNTR_EL0, INST_RETIRED, L1I_CACHE and BR_PRED. A zero on
 * L1I_CACHE_REFILL, BR_MIS_PRED or L1D_CACHE_REFILL is a legitimate
 * reading over a short spin on a healthy board and is NOT a probe
 * failure. A 0 VOIDS the reading and is printed as such. */
int      am_pmu_rpi4_begin(void);
/* Poll PMOVSCLR_EL0, accumulate one software high word per counter and
 * clear the flags. Cheap: one mrs, and an msr only when a flag is set. */
void     am_pmu_rpi4_poll(void);
/* Stop counting and latch. Event counters: 64-bit total = counter +
 * (wraps << 32). Cycle counter: the raw 64-bit PMCCNTR_EL0 read, with its
 * bit-31 flag count carried beside it as a diagnostic, never added. */
void     am_pmu_rpi4_end(am_pmu_rpi4_reading_t *out);
```

*[ADR-0075 (R0536) annotation, RATIFIED by Francesco 2026-10-10 ("R0536: A-Q1 sì, A-Q2 a, A-Q3 sì"): under `AMINDS_SMP_BARRIER` only, one more function, `uint64_t am_pmu_rpi4_cycles_sync(void)` (`isb; mrs pmccntr_el0; isb`), is compiled; it is not a wrap poll, belongs to no shipped image, and its one caller is `smp_bar.c`.]*

`am_pmu_rpi4_reading_t` carries, per counter, the 64-bit total and its wrap
count; plus `PMCCNTR_EL0`, `PMCR_EL0.N`, `PMCEID0_EL0`, `PMCEID1_EL0`,
`MIDR_EL1`, `CNTFRQ_EL0`, the probe's verdict — **and the board's
`throttled` word and temperature, with an explicit "no reply" case**.

**The throttle and temperature are not PMU state** (Gate 2 attempt 2,
N-14). They come from the VideoCore mailbox, which is a different device
with its own cache-maintenance protocol and its own bounded-poll failure
mode, and today the only implementation lives inside the R-PO stage of
`main.c`, which three of the eight boots never reach. Gate 3 recovers
`77acada7`'s `mbox_query` into a HAL unit of its own, `am_board_rpi4`,
which owns that state (§15.6); the reading carries its result. **A "no
reply" is a validity failure of that boot, not a blank field**, because
`throttled = 0x0` is a pre-declared validity condition.

**Ownership (§15.6).** The counters' shadow state — the wrap high words and
the snapshot — belongs to this unit alone. The prior instrument split it
(`g_pmu_wraps` in `guest.c`, the reads in `am_pmu_rpi4.c`); this one does
not.

**Boundary (§14.3, ADR-0008).** Every `mrs`/`msr` lives in this unit. The
model never sees a PMU register, and nothing is added to `src/machine`.

## 3. The counters, and why each

| # | register | event | number | why |
|---|---|---|---|---|
| — | `PMCCNTR_EL0` | cycles | — | 64 bits wide, and **with `PMCR_EL0.LC` = 1 it overflows at bit 63**, so it cannot wrap over an 11-second run. It does not consume an event counter |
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
   `PMEVTYPERn_EL0 = event`, written directly, with **P = U = 0** so EL1
   and EL0 both count (the reset value is not architecturally guaranteed).
   `PMSELR_EL0` is **not** used: it selects for `PMXEVTYPER_EL0`, and the
   direct write does not need it (attempt 2's m-B; the prior art in
   `77acada7` writes `PMEVTYPERn_EL0` directly too).
3. `PMCCFILTR_EL0 = 0`.
4. `PMOVSCLR_EL0 = 0xFFFFFFFF` (clear stale flags).
5. `PMCNTENSET_EL0 = 0x8000003F` (six event counters and the cycle
   counter).
6. `PMCR_EL0 |= E | P | C | LC`, then `isb`.
   **`LC` is load-bearing, and it is now sourced.** The TRM gives it as
   *"Long cycle count enable. Selects which PMCCNTR_EL0 bit generates an
   overflow recorded in PMOVSR[31]: 0 Overflow on increment that changes
   PMCCNTR_EL0[31] from 1 to 0. 1 Overflow on increment that changes
   PMCCNTR_EL0[63] from 1 to 0."*
   (`docs/sources/a72_trm_r0p3_pmcr_el0_lc.txt`).
   **What that quotation carries, and only that** *(attempt 3's C-7)*: with
   `LC` = 1 the cycle counter's **overflow flag** moves from bit 31 to bit
   63. Whether `PMCCNTR_EL0` *counts* past 2³² with `LC` = 0 is an
   **architectural** question about AArch64, and it belongs to DDI 0487,
   which this release has not consulted (Gate 0 §3, B-6). It is left open
   and discharged operationally: `LC` is set, the bit-31 flag is watched as
   a diagnostic (below), and the IPC plausibility check would catch a lost
   wrap. The prior art's comment (*"LC … required: a 30 s run at 1.5 GHz is
   4.5e10 cycles, past 2^32"*) is consistent with that and is not relied on
   as the source.
   *[Corrected 2026-09-12, on Francesco's question about the Manifest:
   attempt 1's m-6 and attempt 2's m-C were answered by saying nothing
   depended on `LC`. Something does — the whole argument that cycles cannot
   wrap.]*
7. **The probe:** read every counter, spin a loop the compiler cannot
   remove, read again.
   - **Must advance:** `PMCCNTR_EL0`, `INST_RETIRED`, `L1I_CACHE`,
     `BR_PRED`. If any of these is still zero, the counters are not
     counting: return 0, and the reading is void.
   - **May legitimately read zero** over a short spin on a healthy board:
     `L1I_CACHE_REFILL`, `BR_MIS_PRED`, `L1D_CACHE_REFILL`. A zero here is
     a reading, not a failure.
   - *(Gate 2 attempt 2, N-3: "every enabled counter that is expected to
     advance" left the set unnamed, and the plain reading — all six —
     would have voided every boot of a healthy board through the sitting's
     own validity clause.)*
8. **Re-zero after the probe:** `PMCR_EL0.P|C` again, so the probe's own
   spin is not inside the run's totals (N-15).
9. Read and record `PMCR_EL0.N`, `PMCEID0/1_EL0`, `MIDR_EL1`, `CNTFRQ_EL0`.
   **`PMCR_EL0.N` read at Non-secure EL1 with EL2 implemented reads back
   `MDCR_EL2.HPMN`**, so acceptance's `n=6` **is** the HPMN check,
   performed on the board and printed rather than assumed (N-4 of attempt
   1's B-4; attempt 2's m-H).

**Where the bracket sits (N-15).** `am_pmu_rpi4_begin()` completes
immediately before R0375's own `CNTPCT` start read, and
`am_pmu_rpi4_end()` runs immediately after its stop read, so the cycle
count and the wall clock measure the same interval to within the
instrument's own cost.

During the run: `am_pmu_rpi4_poll()` **at the twenty line boundaries of the
frozen R0375 guest**. It reads `PMOVSCLR_EL0` and accumulates a high word
for each of the six event counters, **and separately counts bit 31, the
cycle counter's own overflow flag, as a diagnostic** *(attempt 3's C-8)*.
- **The cycle total is the raw 64-bit `PMCCNTR_EL0` read.** The bit-31
  count is **never added to it**: with `LC` = 1 that flag must read **0**,
  and if it does not, the reading is **void** — because either `LC` did not
  take, or the counter behaves differently from the design's assumption,
  and in both cases the number cannot be trusted.
- It is printed as `cycles=…(w31=…)`, so the rule that a counter printed
  without its wrap count is unreadable holds for the cycle counter too.
- **The margin, derived at its worst case** (Gate 2 attempt 2, m-A).
  Twenty boundaries bound **nineteen** intervals, and the widest interval
  belongs to the slowest image: 11.913 s / 19 = **0.627 s**. The fastest
  counter is `INST_RETIRED`: at this board's measured IPC (2.16) and
  ~1.5 GHz that is ~3.2 × 10⁹ per second, so 2³² is reached in **1.33 s**.
  The margin against a double wrap — the only thing that loses a count — is
  therefore **2.1×**, and **1.5×** even at the A72's 3-issue ceiling.
- **No poll is inside the model's step loop**, and none is inside
  `src/machine`. The cost is twenty reads in a whole run.
  *[R0532 A2 annotation, RATIFIED by Francesco 2026-10-08 ("ratifico A2 ad ADR-0072 (revisione 7)"; ADR-0057 D2.2 is annotated likewise): this holds for the R-PO and R0375 stages, which R0460 froze. The Kickstart stage now has a second call site, a poll at every line boundary of its own step loop (inside the stage's loop, still outside `am_machine_step` and `src/machine`); R0460's frozen text is not rewritten]*

After the run: stop (`PMCR_EL0.E = 0`), one last poll, latch the totals.

## 5. What it prints

One block, after the timed run and before any other print, on every image
of the matrix:

```
[PMU] midr=0x… n=6 pmceid0=0x… pmceid1=0x… probe=ok cntfrq=54000000
[PMU] cycles=…(w31=…) inst_retired=…(w=…) l1i_refill=…(w=…) l1i=…(w=…)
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
  *[R0532 A2 annotation, RATIFIED by Francesco 2026-10-08 ("ratifico A2 ad ADR-0072 (revisione 7)"; ADR-0057 D2.2 is annotated likewise): for the R-PO and R0375 stages. In the Kickstart stage the poll is made at every line boundary, about 15,600 times a machine-second, about 20 cycles each, 0.015 % of the cycles [inferred in A2.D2 (b)]]*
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
  *[R0532 A2 annotation, RATIFIED by Francesco 2026-10-08 ("ratifico A2 ad ADR-0072 (revisione 7)"; ADR-0057 D2.2 is annotated likewise): a second call site is added by A2.D2 (b), in `guest_run_kickstart`'s line-boundary block; the twenty-boundary call site is unchanged]*
- **`main.c`:** prints the block.
- **The confinement check is source-level, not image-level** (Gate 2
  attempt 2, N-13). Under `-flto` an inlined `am_pmu_rpi4_poll()` leaves no
  symbol for the image-level script to attribute its `mrs` to — the project
  has already recorded LTO making three of that script's symbol checks
  vacuous (R0435 D3). So the clause goes where it can bite: a
  per-translation-unit sweep in the style of `tests/check_bus_discipline.sh`
  asserting that the PMU's `mrs`/`msr` appear only in `am_pmu_rpi4.c` and
  `boot.S`.
  *[ADR-0074 (R0535) annotation, RATIFIED by Francesco 2026-10-09 (A-Q1, 2026-10-09: "sì, aggiungi smp_entry.S alla whitelist"): the sweep's allow-list gains a third file, `src/hal/rpi4/smp_entry.S`, whose released-core EL2 path repeats boot.S's ADR-0057 D2.5 `MDCR_EL2` clear on each core (ADR-0074 D3 step 10); the sentence now reads "only in `am_pmu_rpi4.c`, `boot.S` and `smp_entry.S`"; the script's header and PASS message say so; the source-level, per-translation-unit design is unchanged. Applied to the script at R0535's Gate 3.]* *[2026-10-09, Francesco's decision "guardia: a": also `smp_layout.h`, `smp_rpi4.h`, `smp_rpi4.c`, which name `mdcr_el2` only as a field and an output token; `tests/check_smp_release.sh` R29 forbids any PMU `mrs`/`msr` in them.]*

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
