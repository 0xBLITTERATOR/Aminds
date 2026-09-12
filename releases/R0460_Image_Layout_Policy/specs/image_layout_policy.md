# R0460 — Specification: the candidates, the matrix and the reading

**Gate 1**, for ADR-0057 D3 and D4. It is the document the sitting is run
from, and every number in it is fixed before the sitting.

## 1. The candidates

Each is a build-level change. **None changes what the model computes**, and
the acceptance clause below enforces that rather than assuming it.

| # | candidate | build | inside the held build reserve? | role |
|---|---|---|---|---|
| C0 | today's defaults (functions 16, loops 8, jumps 4) | none | **inside** — it *is* the reserve's build, `-O3 -mcpu=cortex-a72 -flto`, with nothing added | **selectable**: the control and the fallback |
| C2 | `-falign-functions=64` | one flag | beside it: a second build-level lever | **calibration, not selectable** — its answer is known (−6.90 %), so it is the boot that tests whether the instrument can see what it must explain |
| C4 | **the pinned hot path** | `-ffunction-sections` + an explicit order at the head of `.text` | beside it | **selectable** |
| C5 | **C4 under perturbation** (§1.1) | as C4, plus the perturbation | beside it | **not selectable — C4's stability evidence**, read only through rule 3 |

*[Gate 2 attempt 1's B-5 and attempt 2's N-4, N-5, N-17. Revision 1 made
stability disqualifying while giving most candidates one image. Revision 2
declared C1 (`-falign-functions=32`) and C3 (`-falign-loops=32`)
"attribution only" and then gave them no boot at all, which is the same
defect: a candidate that is never built cannot attribute anything. **They
are dropped from the matrix**, and recorded in ADR-0057's alternatives as
considered and not measured — Gate 0's static test found no support for an
alignment mechanism, and C2 already brackets the alignment family at its
known-bad end. C5 is likewise **not selectable**: it has one image, so the
1 % pair rule cannot be evaluated for it, and leaving it selectable would
let rule 4 elect "C4 plus a kilobyte of junk" as the project's declared
policy. The reserve column answers attempt 2's N-17.]*

### 1.1 C5, defined so that it can be built twice and get the same image

**What C5 must perturb.** The sitting already measured a uniform 1 KiB
displacement — `lay-v1-shift1k`, a pad after `.text.boot` — and it cost
**nothing** (3.410× → 3.406×). Repeating that under C4 would test nothing:
under C4 the pinned functions cannot move relative to each other, so a pad
passes tautologically. The event that actually cost 6 % was **real code
landing among the rest of the text** — R0459's music stage — which
re-arranges the non-pinned code and can change LTO's own name suffixes.

**So C5 is:** C4's tree with `tests/execution/valkyries.c`'s stage and its
embedded guest image (the R0459 delta, about 7 KiB of real, reachable,
non-strippable code and data) **removed** from the R-PO image, so that the
non-pinned text is re-partitioned exactly as adding it did — the same
change, run backwards, on a tree where it is already present. It is built
from the same commit as every other image, with one CMake option, and its
sha256 is recorded like the others.

**What falsifies C4** is pre-declared and is not only a wall clock:
1. the build-time assertion fails — a pinned pattern stops matching, which
   is the failure C4's contract actually fears; or
2. C5's R0375 differs from C4's by more than 1 %.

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
| 2 | C0, Kickstart | R0375 | the 6.16 % same-source gap, with counters; with 1, C0's own pair |
| 3 | C4, R-PO | R0375 **and the R-PO capacity line** | the candidate |
| 4 | C4, Kickstart | R0375 | with 3, C4's same-source pair — **the decision** |
| 5 | C5, R-PO | R0375 **and the R-PO capacity line** | C4 under perturbation (§1.1) |
| 6 | C2, R-PO | R0375 | the known-bad calibration: the instrument must be able to explain −6.90 % |
| 7 | C5, Kickstart | R0375 | C5's own pair, so C4's stability is tested in both configurations, not one |
| 8 | C0, R-PO | R0375 | control, repeated last |

*[Attempt 2 observed that boot 7 — a second C0 Kickstart boot — was the
matrix's weakest slot, because boots 1 and 8 already measure
repeatability. It now carries C5's Kickstart image.]*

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

**Every comparison in §4 is computed from the wall clock in
milliseconds**, which is the quantity the board repeats to 0.01 %. The
printed ratio has two decimals — 0.29 % per step at 3.4× — and is derived
for reporting only (attempt 2's N-9).

**The images are one tree.** All eight are built from a single named commit
of `main` plus the release's own branch, with one option each, and the
sitting record carries **each image's size and sha256**, as
`research/Target_Speed_Variance/plan.md` did. Without that, neither the
comparison between images nor D6.1's claim that boot 1 measures the
instrument's own displacement can be checked afterwards (attempt 2's
N-11).

**Repeatability is measured on C0 and assumed to transfer.** Boots 1, 7 and
8 measure it; C4, C5 and C2 get one boot each and inherit that figure. This
is stated because the 1 % rule is applied to C4 on it: the board's
repeatability is a property of the board (11.058 s twice, to the
millisecond), not of the image.

## 3. Validity, pre-declared

The sitting is void unless:
- boots 1 and 8 agree within **±0.02×** (the tolerance
  `research/Target_Speed_Variance/plan.md` used, and the same board that
  repeated 11.058 s to the millisecond);
- every boot's step and CCK counts are identical to the unit;
- every boot's `INST_RETIRED` is within **±0.5 %** of the same image's
  other boots — which binds only C0, the only image booted more than once
  — and its IPC is plausible (§4 of the instrument spec);
- **every boot's `INST_RETIRED` is within ±2 % of boot 1's**, across
  images. This is the release's own premise under test: the images are
  supposed to differ **only** in layout, and a candidate whose host
  instruction count moves more than that is not a layout variant at all —
  the rule does not apply to it, and the record says so (attempt 2's
  N-10). ±2 % is chosen as four times the within-image tolerance;
- for the single-boot images (C4, C5, C2 and the Kickstart boots) validity
  is carried by: this cross-image check, a plausible IPC, wrap counts
  present, `probe=ok`, `throttled` 0x0, and identical step and CCK counts;
- every boot prints `probe=ok`, and every counter carries a wrap count;
- `throttled` reads 0x0 on every boot — which the instrument prints, on
  every image, including the Kickstart ones that never reach the R-PO
  stage.

## 4. The reading, pre-declared

**Step 1 — attribution.** For each boot, compute against boot 1: Δ wall
clock, Δ cycles, and each counter as a **rate** (per 1,000 instructions
retired; misprediction as a percentage of `BR_PRED`).

A counter attributes the loss only if **both**:
- **its rate moves by more than 10 %.** The anchor is the control's own
  spread, which boots 1, 2 and 8 measure — and because the sitting measures
  it, the guard is pre-declared here: **if any counter's rate spread across
  the control boots exceeds a third of 10 %, that counter's attribution is
  void for this sitting**, and is reported as void rather than the
  threshold being reinterpreted afterwards (attempt 2's N-8);
- **it can pay the bill:** Δevents × the cost per event ≥ **half** of
  Δcycles. The costs are pre-declared as **ranges** and the record shows
  the arithmetic at **both ends**: an L1 refill served by L2, **15–30
  cycles**; one served from DRAM, **100–200**; a branch mispredict,
  **10–20 cycles**. Where the two ends disagree about whether the bill is
  paid, the attribution is reported as **undetermined**, not resolved in
  either direction (attempt 2's N-7).
- **If L1I or L1D refills are the mover**, the "served by L2" half of that
  range is itself untested, because `L2D_CACHE_REFILL` is the counter this
  release drops. A **follow-up boot substituting `0x17` for one
  denominator** is then required before any cost is fixed. It is not one of
  this sitting's eight; it is named here so the need is pre-declared rather
  than improvised afterwards.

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
   C0) differ by more than **1 %** is **rejected**. The spread is the defect
   this release exists to remove. **1 % is a choice, and this is the
   choice:** D8.6's binding margin is 6.1 % (capacity 122 against 115), and
   1 % is a sixth of it — small enough that the residual image spread cannot
   plausibly consume that margin, and comfortably above both the board's
   0.01 % repeatability and the ±0.02× validity tolerance (≈ 0.59 %).
   *(Attempt 2's N-9: revision 2 called 1 % "the largest spread that leaves
   the margin intact", which the arithmetic does not say — that would be
   about 6 %.)*
3. C4 is additionally rejected if C5 differs from C4 by more than **1 %** in
   either configuration (boot 5 against 3, boot 7 against 4), or if C5's
   build-time assertion fails: a remedy that unrelated code defeats is not a
   remedy;
4. among the survivors, the fastest **in the R-PO configuration** wins
   (attempt 2's m-G: "boot 1's image" names C0's own image and means nothing
   for another candidate);
5. **if nothing survives, the policy is C0** — today's defaults, now
   declared rather than inherited — and the release ships the instrument,
   the measurement and the residual, without pretending to a cure;
6. a policy that wins on R0375 but reads **capacity below 115**, or
   **busy+output below 1.15×** — RTF-3's operational criterion, the other
   item this release protects (attempt 2's N-18) — on the R-PO stage is not
   adopted; the release reports, and the row stays open.

**One consequence of rule 2 that reads like a contradiction and is not.**
C0's own pair is boots 1 and 2 — an R-PO image against a Kickstart image of
the same source — and that pair **is** the 6.16 % gap this release exists to
explain. So rule 2 rejects the control, and rule 5 then makes C0 the policy
anyway, declared rather than inherited. That is intended: rule 5 is the
fallback, not a survivor of rule 2.

## 5. Acceptance

1. The model's output is unchanged: identical step and CCK counts in every
   image, and `INST_RETIRED` within ±2 % of boot 1's across images (§3).
2. Every candidate is read once with the counters, and the controls at both
   ends agree (§3).
3. The policy follows §4's rule, applied as written, with the arithmetic
   shown.
4. The chosen policy's image is not slower than C0 in the R-PO
   configuration, its capacity is ≥ 115 and its busy+output ≥ 1.15×.
5. **The sitting record** — the eight wall clocks, the `[PMU]` blocks, the
   image hashes, and the rule applied with its arithmetic shown at both ends
   of the cost ranges — is committed under the release's `docs/`
   (attempt 2's m-I).
6. The build files carry the policy with its measured cost and **the
   toolchain version it was measured with** — `aarch64-none-elf-gcc 15.2.1
   (Arm GNU Toolchain 15.2.Rel1)` — because a later toolchain can change
   the defaults the policy is stated against.
