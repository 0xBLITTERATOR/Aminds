# ADR-0057 — The image layout policy, and the instrument that decides it

- **Status:** PROPOSED, revision 1, 2026-09-12 (Gate 1 of R0460).
  Gate 2 is a blind independent review; then Francesco's ratification.
  Gate 3 runs on Opus (rule 13): it adds a HAL instrument and a build
  variant, and nothing in `src/machine`.
- **Release:** R0460 (Platform Output — the image layout policy), opened
  2026-09-12 under Manifest §28.3 as the owner release of the answered
  slowdown row.
- **Supersedes nothing. Amends nothing.** It decides something the project
  has never decided.

## Context

The reference target runs the same model, on the same board, at speeds
that differ by up to **6.9 %** depending only on the image
(`research/Target_Speed_Variance/reading.md`, seven boots, 2026-09-12):

- the board is not the cause — the control read **11.058 s twice, to the
  millisecond**, six boots apart;
- the model is not the cause — identical step and CCK counts in all seven;
- `-falign-functions=64`, on identical source, costs **6.90 %**;
- displacing all code by 1 or 2 KiB costs nothing (0.004× spread);
- and the day's Kickstart image, the same source in another build
  configuration, is **6.16 %** slower than its sibling.

Two facts make this a decision the project owes itself rather than an
optimisation:

1. **Holding real Amiga speed is Historical Fidelity here** (Francesco,
   2026-09-04), and RTF-3's operational criterion (busy+output ≥ 1.15×) and
   ADR-0056 D8.6's capacity ≥ 115 are read on images whose layout varies by
   6 %. Boot B read capacity 122: a layout shift of the measured size can
   fail a binding item for a reason that has nothing to do with what the
   item measures.
2. **The current layout is a default nobody chose.** The toolchain reports
   `-falign-functions=16`, `-falign-loops=8`, `-falign-jumps=4` under
   `-O3 -mcpu=cortex-a72`. Shipping an unchosen value whose cost is 7 % is
   exactly what §7.2 forbids.

**Gate 0 also refuted the obvious explanation** before spending a target
sitting on it. The A72's L1I is 48 KB, 3-way, 64-byte lines, so its set
index is address bits [13:6] and a set holds three lines
(TRM r0p3 §6.1). A host-side count of the hot path's lines per set shows
**no image over-subscribing any set — and the fastest image has the worst
distribution** (`docs/…/icache_sets_output.txt`). First-order I-cache
conflict between the hot functions is not the cause, and the remaining
candidates — the rest of the instruction working set, the branch
predictor, and the data side, whose L1D is 32 KB **2-way** — cannot be told
apart by reading the images. They can be told apart by counters.

## Decisions

### D1 — The image's layout is a declared policy, chosen by measurement on the target

The project states, in one place, the alignment and placement options its
images are built with, and why each is there. Until this ADR is ratified
and R0460 reads its sitting, that statement is "the toolchain's defaults,
16/8/4, unchosen" — which is the honest description of today.

**No policy is chosen in this ADR.** What is chosen here is *how* it will
be chosen: the instrument, the candidates, and the rule, all pre-declared
before the reading, in the discipline ADR-0056 D8 already uses.

### D2 — The PMU instrument (Platform Output measurement apparatus)

A new HAL unit reads the A72's six performance counters around a timed
run, and prints them beside the wall clock. It is R0460's durable
deliverable as much as the policy is: the project has had no way to say
*why* one image is slower than another.

- **Six counters, six events**, exactly the six the core provides (TRM
  §11: *"The processor PMU provides six counters"*), chosen to separate the
  three candidate mechanisms:

  | counter | event | number | what it decides |
  |---|---|---|---|
  | 0 | `CPU_CYCLES` | `0x11` | the denominator, and a cross-check on the wall clock |
  | 1 | `INST_RETIRED` | `0x08` | that the workload really is identical |
  | 2 | `L1I_CACHE_REFILL` | `0x01` | the instruction side |
  | 3 | `BR_MIS_PRED` | `0x10` | the branch predictor |
  | 4 | `L1D_CACHE_REFILL` | `0x03` | the data side |
  | 5 | `L2D_CACHE_REFILL` | `0x17` | whether a miss is served on-chip or from DRAM |

- **Access.** PMCR_EL0 is RW at EL1 (Non-secure) and MDCR_EL2's `TPM`
  resets to 0 (*"Has no effect on Performance Monitors accesses. This is
  the reset value."*), so the kernel enables and reads the counters at its
  own exception level, with no EL2 work. The instrument is inert until
  called.
- **What it prints**, once per timed run, after the run and before any
  other print: the six counters, `MIDR_EL1` (so the core's revision is
  recorded and never assumed — Gate 0's B-1), `CNTFRQ_EL0`, and the
  throttle/temperature line the R-PO stage already has.
- **Where it runs.** Around the frozen R0375 guest, which is the project's
  standing speed instrument, and around nothing else in this release.
- **What it must not do.** No counter is read inside the model's step loop,
  and the instrument adds no work per step or per field: it reads six
  registers before the run and six after.

### D3 — The candidates

Each is a build-level change. **None changes what the model computes**, and
that is an acceptance clause, not a hope.

| # | candidate | what it tests |
|---|---|---|
| C0 | today's defaults, 16/8/4 | the control |
| C1 | `-falign-functions=32` | whether more function alignment helps at all |
| C2 | `-falign-functions=64` | the known-bad, measured at −6.9 %: the instrument must be able to explain it, which is a validity check on the instrument itself |
| C3 | `-falign-loops=32` | the interpreter's loops rather than its function entries |
| C4 | **pinned hot path**: `-ffunction-sections` plus an explicit, fixed order at the head of `.text` for the hot functions, cache-line aligned as a group | the failure actually recorded: unrelated code added later (R0459's music stage) moved the hot functions and cost 6 % |

C4 is the candidate that addresses the defect; C0–C3 bracket it and give
the counters something to attribute.

### D4 — The matrix, and the pre-declared reading

**One sitting, eight boots**, each read to `*** R0375 PASS ***`, in this
order, with the control repeated at both ends:

| # | image | why |
|---|---|---|
| 1 | C0, R-PO | control |
| 2 | C0, Kickstart | the 6.16 % gap, re-read with counters |
| 3 | C4, R-PO | the candidate |
| 4 | C4, Kickstart | **the decisive pair with 3**: does the policy make the two images of one tree agree? |
| 5 | C1, R-PO | |
| 6 | C3, R-PO | |
| 7 | C2, R-PO | the known-bad calibration |
| 8 | C0, R-PO | control, repeated |

**Validity, pre-declared.** The reading is void unless: boots 1 and 8 agree
within 0.02×; `INST_RETIRED` and the step and CCK counts are identical in
every boot; and `throttled` reads 0x0 in all eight.

**The rule, pre-declared.**
1. **Attribution.** Against boot 1, the counter that moves with the wall
   clock across boots 2, 7 and the rest — L1I refills, branch
   mispredictions, L1D refills or L2 refills — is the attributed mechanism.
   It is stated as a ratio per instruction retired, not as a raw count.
   If no counter moves by more than 10 % while the wall clock moves by more
   than 3 %, the attribution **fails** and is recorded as failed: the
   policy is then chosen on wall clock alone, and the residual says the
   mechanism is unattributed.
2. **The policy is the candidate that is fastest on boot 1's stage AND
   whose two images (3 and 4) agree within 1 %.** Stability is not a
   tie-breaker: an image-pair spread above 1 % disqualifies a candidate,
   because the spread is the defect this release exists to remove.
3. **If no candidate satisfies both,** the policy is C0 — today's
   defaults, now declared rather than inherited — and the release ships the
   instrument, the measurement and the residual, without pretending to a
   cure.
4. **A candidate slower than C0 on boot 1's stage is rejected**, whatever
   its stability.

### D5 — What ships either way

- The PMU instrument, in the image, callable, disabled by default in the
  stages that do not use it.
- The measurement record, with the counters, in the release's `docs/`.
- The policy as decided by D4's rule, stated in this ADR and in the build
  files, with its measured cost beside it.
- **The register row** for what remains: the image-level uncertainty that
  survives the chosen policy, with an owner and a trigger.

### D6 — Conventions and disclosed limits

1. **The instrument perturbs what it measures.** Adding it changes the
   image's layout, which is the subject. Every image in the matrix carries
   it, so the comparisons inside the matrix are like-for-like; and boot 1's
   reading against the sitting's 3.410× says how much the instrument itself
   moved, which is data, not noise. Both facts are recorded with the
   reading.
2. **The counters are the core's, not the system's.** L2 is shared with the
   other three cores, which are parked in `wfe`; DRAM traffic from the
   firmware is not counted. A ratio per instruction is therefore compared
   only between boots of this matrix.
3. **This is one workload.** R0375's guest is the project's frozen speed
   instrument, and the policy is chosen on it. A future workload with a
   different hot path may want a different policy; the trigger for
   revisiting is in D5's register row.
4. **The board's core revision is recorded, not assumed** (`MIDR_EL1`).

## Alternatives

- **(A) Do nothing, and treat the 6 % as noise.** Rejected: it is not
  noise — the board repeats to the millisecond — and it can fail a binding
  fidelity item.
- **(B) Choose an alignment from the literature.** Rejected: Gate 0's own
  static test refuted the mechanism the literature would have suggested,
  the TRM does not publish the predictor's geometry, and the project's rule
  is that measurement on the reference target decides.
- **(C) Pin the hot path by hand-written assembly placement.** Rejected as
  disproportionate: a section order in the link script is reversible,
  reviewable and costs nothing at runtime.
- **(D) Measure on the host instead of the target.** Rejected: the host is
  a different core. It may screen candidates; it may not choose one.
- **(E) Make the model faster instead.** Out of scope, and it would not
  remove the variance: the same model, unchanged, is what varies by 6 %.

## Consequences

- Every performance figure the project has published carries an
  image-level uncertainty of about 7 % until the policy exists. The
  comparisons that were made **within** one image, or between images of the
  same tree and flags, are unaffected — which is what the frozen R0375
  method already required.
- ADR-0056 A3's re-read waits for this release, as A3.5 pre-declared.
- The project gains a permanent way to answer "why is this slower?" that is
  not a guess.

## Decisions for Francesco

1. **Ratify ADR-0057 revision 1**, which decides the instrument, the
   candidates and the rule — but not the policy, which the sitting
   decides.
2. **The sitting is eight boots**, about ten minutes, and it is the only
   target time this release asks for.
