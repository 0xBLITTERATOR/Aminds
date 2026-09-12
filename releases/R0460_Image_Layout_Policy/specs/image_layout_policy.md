# R0460 — Specification: the candidates, the matrix and the reading

**Gate 1**, for ADR-0057 D3 and D4. It is the document the sitting is run
from, and every number in it is fixed before the sitting.

## 1. The candidates

Each is a build-level change. **None changes what the model computes**, and
the acceptance clause below enforces that rather than assuming it.

| # | candidate | build | selectable? |
|---|---|---|---|
| C0 | today's defaults (functions 16, loops 8, jumps 4) | none | **yes** — the control, and the fallback |
| C1 | `-falign-functions=32` | one flag | no: **attribution only** |
| C2 | `-falign-functions=64` | one flag | no: **calibration only** — its answer is known (−6.90 %), so it is the one boot that tests whether the instrument can explain an effect it must be able to see |
| C3 | `-falign-loops=32` | one flag | no: **attribution only** |
| C4 | **the pinned hot path** | `-ffunction-sections` + an explicit order at the head of `.text` | **yes** |
| C5 | **C4 plus a 1 KiB perturbation** — C4's build with a kilobyte of unrelated code added, the literal event that cost 6 % when R0459's music stage landed | as C4 | **yes**, as C4's stability test |

*[Gate 2 attempt 1, B-5: the first version made stability disqualifying for
every candidate while giving four of the five a single image, so three
candidates could never satisfy the rule. C1–C3 are now declared
non-selectable, and the boots freed by dropping C1 and C3 buy C5, which
tests the remedy against the disease.]*

**C4's contract, and why it needs an assertion.** Under `-flto` the hot
functions' assembler names are not their source names — the shipped ELF
carries `am_machine_step.constprop.0`, `handle_bne.lto_priv.0`,
`am_memory_storage_read16.isra.0`, and `am_chipset_tick` is a *local*
symbol. `-ffunction-sections` names each section after the assembler name,
suffix included, and the LTO backend can change a suffix when unrelated
code is added — precisely the event C4 exists to neutralise. So:
- the link script matches with patterns (`.text.am_chipset_tick*`), not
  exact names;
- **Gate 3 adds a build-time assertion** that every named pattern matched
  exactly once and that the final symbol order is the declared one. A
  pattern that stops matching must fail the build, not fall through to
  `*(.text*)` and leave a policy that looks applied and is not (Gate 2
  attempt 1, C-3).

## 2. The matrix — one sitting, eight boots

| # | image | stage read | why |
|---|---|---|---|
| 1 | C0, R-PO | R0375 **and the R-PO capacity line** | control |
| 2 | C0, Kickstart | R0375 | the 6.16 % same-source gap, with counters |
| 3 | C4, R-PO | R0375 **and the R-PO capacity line** | the candidate |
| 4 | C4, Kickstart | R0375 | with 3, the same-source pair |
| 5 | C5, R-PO | R0375 **and the R-PO capacity line** | C4 under the disease: does a kilobyte of unrelated code still move it? |
| 6 | C2, R-PO | R0375 | the known-bad calibration |
| 7 | C0, Kickstart | R0375 | the control's own pair-spread, so C0 is judged by the same rule as C4 |
| 8 | C0, R-PO | R0375 | control, repeated last |

**Why the R-PO line on boots 1, 3 and 5** (Gate 2 attempt 1, C-2): the
items this release exists to protect — RTF-3's busy+output and ADR-0056
D8.6's capacity ≥ 115 — are read on the **busy** machine, not on R0375's
idle guest. Those three boots continue past R0375 to the R-PO capacity
line, at the cost of about 40 s each and no extra boot. If a candidate wins
on R0375 and loses on capacity, the policy is not chosen and the release
says so.

**Each boot:** power on, read to `*** R0375 PASS ***`, copy the R0375 line
and the `[PMU]` block; on boots 1, 3 and 5 continue to the R-PO capacity
line. Power off between boots.

## 3. Validity, pre-declared

The sitting is void unless:
- boots 1 and 8 agree within **±0.02×** (the tolerance
  `research/Target_Speed_Variance/plan.md` used, and the same board that
  repeated 11.058 s to the millisecond);
- every boot's step and CCK counts are identical to the unit;
- every boot's `INST_RETIRED` is within **±0.5 %** of the same image's
  other boots, and its IPC is plausible (§4 of the instrument spec);
- every boot prints `probe=ok`, and every counter carries a wrap count;
- `throttled` reads 0x0 on every boot — which the instrument prints, on
  every image, including the Kickstart ones that never reach the R-PO
  stage.

## 4. The reading, pre-declared

**Step 1 — attribution.** For each boot, compute against boot 1: Δ wall
clock, Δ cycles, and each counter as a **rate** (per 1,000 instructions
retired; misprediction as a percentage of `BR_PRED`).

A counter attributes the loss only if **both**:
- its rate moves by more than **10 %** — chosen as a large multiple of the
  counters' own boot-to-boot spread, which boots 1, 7 and 8 measure; and
- **it can pay the bill:** Δevents × a stated cost per event ≥ **half** of
  Δcycles, with the cost stated before the sitting — 15 cycles for an L1I
  or L1D refill served by L2, 10 cycles for a branch mispredict. Both are
  named here as order-of-magnitude figures, and the arithmetic is shown in
  the record either way.

*[Gate 2 attempt 1, B-6: without the second clause, a +30 % move in a
counter that fires 245 times in a run would be named as the mechanism
behind a 1.1 × 10⁹-cycle deficit.]*

**If no counter satisfies both while the wall clock moves by more than
3 %** — 300 times the board's measured repeatability — **the attribution
fails**, and it is recorded as failed. The project's own prior reading of
this board (`attribution.md` §9.3: 245 L1I refills, 0.83 % misprediction,
IPC 2.16) says this is a real possibility, not a formality. The policy is
then chosen on the wall clock alone and the mechanism stays a residual with
an owner.

**Step 2 — the policy.** Among the **selectable** candidates (C0, C4, C5 as
C4's stability evidence):
1. a candidate whose R0375 is slower than C0's on boot 1's image is
   **rejected**;
2. a candidate whose two same-source images (3 and 4 for C4; 1 and 2 for
   C0) differ by more than **1 %** is **rejected** — the spread is the
   defect this release exists to remove, and 1 % is the largest spread that
   leaves ADR-0056 D8.6's 6 % margin intact;
3. C4 is additionally rejected if C5 (the perturbation) differs from C4 by
   more than 1 %: a remedy that a kilobyte of unrelated code defeats is not
   a remedy;
4. among the survivors, the fastest on boot 1's image wins;
5. **if nothing survives, the policy is C0** — today's defaults, now
   declared rather than inherited — and the release ships the instrument,
   the measurement and the residual, without pretending to a cure;
6. a policy that wins on R0375 but reads capacity below **115** on boot 1's
   stage is not adopted; the release then reports and the row stays open.

## 5. Acceptance

1. The model's output is unchanged: identical step and CCK counts in every
   image (§3).
2. Every candidate is read once with the counters, and the controls at both
   ends agree (§3).
3. The policy follows §4's rule, applied as written, with the arithmetic
   shown.
4. The chosen policy's image is not slower than C0 on boot 1's image, and
   its capacity is ≥ 115.
5. The build files carry the policy with its measured cost and **the
   toolchain version it was measured with** — `aarch64-none-elf-gcc 15.2.1
   (Arm GNU Toolchain 15.2.Rel1)` — because a later toolchain can change
   the defaults the policy is stated against.
