# ADR-0057 — The image layout policy, and the instrument that decides it

- **Status:** **RATIFIED by Francesco 2026-09-12 ("ratifico"), revision
  4**, including all three of the items §6.3 and his Platform Output rule
  reserve to him: the `boot.S` bootstrap change, C4's link-time contract,
  and the permanent `[PMU]` print. (Gate 1 of R0460.)
  Gate 2: attempt 1 FAIL (six blocking findings); **attempt 2 PASS WITH
  CONDITIONS** (nineteen conditions, ten minors); **attempt 3, a blind
  verification pass, PASS WITH CONDITIONS** (twelve conditions, ten
  minors, all edits). Every one is applied in this revision. **Awaiting
  Francesco's ratification.**
- **Gate 3 runs on Opus** (rule 13; the escalation finding is recorded in
  `docs/research_gate0.md`, and the Gate 0/1 model deviation with it, per
  rule 14).
- **Release:** R0460, opened 2026-09-12 under Manifest §28.3 — "new
  technical specifications are required" **and** "an architectural decision
  modifies existing boundaries", the second being the ADR-0008 amendment
  and the link-time contract below (attempt 2's m-F) — as the owner release
  of the answered slowdown row.
- **Specifications:** `releases/R0460_Image_Layout_Policy/specs/`
  (`pmu_instrument.md`, `image_layout_policy.md`). This ADR decides; the
  specifications state the sequence, the matrix and the numbers.
- **Supersedes nothing. Amends ADR-0008 in one place** (D2.5).

## Context

The reference target runs the same model, on the same board, at speeds that
differ by up to **7.7 %** depending only on the image
(`research/Target_Speed_Variance/reading.md`, seven boots, 2026-09-12;
11.058 s against 11.913 s is the widest pair, and 6.90 % is the widest pair
built from **identical source**):

- the board is not the cause — the control read **11.058 s twice, to the
  millisecond**, six boots apart;
- the model is not the cause — identical step and CCK counts in all seven;
- `-falign-functions=64`, on identical source, costs **6.90 %**;
- displacing all code by 1 or 2 KiB costs nothing (0.004× spread);
- the day's Kickstart image, the same source in another build
  configuration, is **6.16 %** slower than its sibling.

*(Provenance, as the research record states it: the seven captures are the
session's transcription of Francesco's paste, and the ratios are derived
from each boot's wall clock. The wall-clock lines and the identical
interval, step and CCK counts are what is load-bearing —
`research/Target_Speed_Variance/data/README.md`.)*

Two facts make this a decision the project owes itself rather than an
optimisation:

1. **Holding real Amiga speed is Historical Fidelity here** (Francesco,
   2026-09-04), and RTF-3's operational criterion and ADR-0056 D8.6's
   capacity ≥ 115 are read on images whose layout varies by 6 %. Boot B
   read capacity 122: a layout shift of the measured size can fail a
   binding item for a reason that has nothing to do with what the item
   measures.
2. **The current layout is a default nobody chose.** This toolchain
   (`aarch64-none-elf-gcc 15.2.1`, Arm GNU Toolchain 15.2.Rel1) reports
   `-falign-functions=16`, `-falign-loops=8`, `-falign-jumps=4` under
   `-O3 -mcpu=cortex-a72`. Shipping an unchosen value whose cost is 7 % is
   what §7.2 forbids.

**Gate 0 refuted the obvious explanation** before spending a target
sitting. The A72's L1I is 48 KB, 3-way, 64-byte lines, so its set index is
address bits [13:6] and a set holds three lines (TRM r0p3 §6.1). A
host-side count of the R0375 guest's own hot path shows **no image
over-subscribing any set**, and the distribution does not track speed. That
refutes first-order conflict **between those functions** — not conflict
against the rest of the working set, and nothing about the branch predictor
or the data side, whose L1D is 32 KB **2-way**.

**And Gate 0's second sweep found the harder fact.** The project has
measured this board's counters before
(`research/RealTime_Fidelity_Recovery/attribution.md` §9.3): **IPC 2.16,
branch misprediction 0.83 %, 245 L1I refills in an entire run.** A workload
that resident cannot lose 7 % to demand misses. The instrument and the rule
are designed for that, not against it.

## Decisions

### D1 — The image's layout is a declared policy, chosen by measurement on the target

> **THE POLICY, DECIDED BY THE SITTING OF 2026-09-12 AND RECORDED HERE:**
> **C0 — the toolchain's own defaults, `-falign-functions=16`,
> `-falign-loops=8`, `-falign-jumps=4`, under
> `aarch64-none-elf-gcc 15.2.1 (Arm GNU Toolchain 15.2.Rel1)` — now
> DECLARED rather than inherited.** No candidate survived the
> pre-declared rule: the pinned hot path (C4) delivered the stability the
> release exists for (its two images agree to 0.38 %, against the
> control's 6.34 %) but landed 0.29 % slower than the control, and the
> rule rejects a candidate slower than C0. Rule 5 therefore applies.
> **Its measured cost:** an image-level variance of **6.3 %** survives,
> whose mechanism the sitting identified — branch mispredictions, 0.23 %
> against 0.74 %, the only counter of six that moves — and whose bill the
> pre-declared cost range leaves **undetermined**
> (`releases/R0460_Image_Layout_Policy/docs/gate4_sitting_result.md`).

The project states, in one place, what its images are built with and why.
Until R0460 reads its sitting that statement is "the toolchain's defaults,
16/8/4, unchosen", which is the honest description of today.

**No policy is chosen in this ADR.** What is chosen is *how* it will be
chosen: the instrument, the candidates and the rule, all pre-declared, in
the discipline ADR-0056 D8 established.

**The policy names the toolchain it was measured with.** The defaults are
this toolchain's; a later one can change them, so the declared policy pins
the version, as §30.11 already does for `-mcpu`. The layout flags are a
build-level lever of the same family as the held build reserve
(`-O3 -mcpu=cortex-a72 -flto`, Roadmap v1.4, spent), and the release states
whether each candidate sits inside that reserve or beside it.

### D2 — The PMU instrument, built on the project's own prior art

`specs/pmu_instrument.md` is normative for the sequence. The decisions
here are the ones a reviewer must be able to check:

1. **Cycles come from `PMCCNTR_EL0`**, which is 64 bits in AArch64 and
   cannot wrap over an eleven-second run — and which does not consume an
   event counter.

   > **[Annotated by ADR-0075 (R0536), RATIFIED by Francesco 2026-10-10 ("R0536: A-Q1 sì, A-Q2 a, A-Q3 sì").]** Under `AMINDS_SMP_BARRIER` only, `am_pmu_rpi4.c` gains `uint64_t am_pmu_rpi4_cycles_sync(void)` — `isb; mrs pmccntr_el0; isb` — the per-sample read of the Kickstart-stage instrument (ADR-0075 D9). It is compiled in no other image; the six-counter API, the wrap poll and every shipped layout are unchanged; the confinement guard is unchanged.

   > **[Annotated by ADR-0085 Amendment A4 (R0562), RATIFIED by Francesco 2026-11-15 (*"R0562 A4: ratifico e R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"*).]** Under `AMINDS_CORE0_PROBE` (`AM_CORES_C0P`) only, `am_pmu_rpi4.c` gains `uint64_t am_pmu_rpi4_c0p_now(void)`: `isb; mrs pmccntr_el0`, the core-0 probe's one read (the second `isb` of `am_pmu_rpi4_cycles_sync` is left out so that the work after a begin does not wait for a flush). Every PMU register access stays in that file; `tests/check_pmu_confinement.sh` is unchanged. D2.3 and D2.4 are not touched.

2. **The six event counters are overflow-counted.** ARMv8.0 event counters
   are 32 bits. At this board's measured IPC, `INST_RETIRED` reaches 2³² in
   about 1.3 s, so a run of 11 s wraps it eight times. The project has
   already lost a research session to exactly this
   (`attribution.md` §7.4: *"The six event counters are unusable: they
   wrapped … the printed values are residues modulo 2³²"*), and the repair
   is committed code (`77acada7`). R0460 uses it: `PMOVSCLR_EL0` is polled
   **at the frozen guest's twenty line boundaries**, 0.55 s apart, a 2.4×
   margin against a double wrap at the sitting's **worst case** (the
   slowest image's 11.913 s over nineteen intervals is 0.627 s against a
   1.33 s wrap period; 1.5× even at the core's 3-issue ceiling) —
   **outside the model's step loop**, which was the constraint revision 1
   wrote and then made unsatisfiable.
   **Every counter prints with its wrap count; one printed without it is
   unreadable.**

   > **[Amendment A2 to ADR-0072 (R0532), RATIFIED by Francesco 2026-10-08 ("ratifico A2 ad ADR-0072 (revisione 7)", Q2 sì; `docs/adr/0072-presentation-detached.md`, A2.D2 (b)).]** The poll "at the frozen guest's twenty line boundaries … outside the model's step loop" is **amended for the Kickstart stage**: `guest_run_kickstart` adds a **second call site, at every line boundary of its own step loop** (the first statement of the stage's `AM_LINE_WATCH_LINE` block), about 15,600 times a machine-second; the gap between two polls is one line plus the longest single step (at most about 17 ms of wall time at `ratio` 75, 56 times inside the 0.95 s ceiling). It is still outside `am_machine_step` and `src/machine` (`check_pmu_confinement.sh` holds). The R-PO and R0375 stages keep the twenty-boundary poll, unchanged. The three sentences of R0460's `specs/pmu_instrument.md` that say the same are annotated in place.
3. **The six events are two measured pairs and two singletons, not six
   unrelated counters** (attempt 2's m-E):
   `INST_RETIRED` (the denominator of everything), `L1I_CACHE_REFILL` with
   `L1I_CACHE`, and `BR_MIS_PRED` with `BR_PRED`, plus
   `L1D_CACHE_REFILL`. Rates, not raw counts, are what the rule reads.
   `L2D_CACHE_REFILL` is dropped: at 185 per run on this board it cannot
   pay for a 7 % loss, and the denominators can turn a front-end change
   into a visible rate.
4. **The reading verifies itself on the board**: `PMCR_EL0.N`,
   `PMCEID0/1_EL0` (this board answered `0x7FFF0F3F`, covering all six
   events), `MIDR_EL1` — so the core's revision is recorded, never assumed
   — and an **advancing probe**. A probe failure **voids** the reading and
   is printed as such.
5. **It amends ADR-0008's bootstrap.** `boot.S` already clears
   `MDCR_EL2.TPM`/`TPMCR` before dropping to EL1, in its own words
   *"a fact to establish, not assume"* — but only under
   `#ifdef AM_ENGINE_PROFILE`. Because the instrument now **ships** (D5),
   that clear becomes unconditional. This is a change to the bare-metal
   bootstrap, it is named here rather than arriving inside a Gate 3 diff,
   and **ADR-0008 is annotated in place at Gate 3** (attempt 2's m-D: this
   read as though the annotation already existed). **It is one of the three
   items in this ADR that are Francesco's under §6.3.**

   > **[Annotated by ADR-0074 (R0535), RATIFIED by Francesco 2026-10-09 ("atifico ADR-0074, A-Q3 a"; first letter lost in transmission).]** D2.5's clear is not the only one: in AMINDS_SMP images the same clear runs on each released core's EL2 path (`smp_entry.S`, step 10; ADR-0074 D3). `boot.S`'s common path does not change. The guard `tests/check_pmu_confinement.sh` ("every PMU system-register access lives in `src/hal/rpi4/am_pmu_rpi4.c` or in `boot.S`", header `:2-4`) gains `src/hal/rpi4/smp_entry.S` in its `ALLOWED` list (`:15`) — Francesco's A-Q1, 2026-10-09, "sì, aggiungi smp_entry.S alla whitelist" — and its header and PASS message (`:30`) change with it; applied at R0535's Gate 3, when the file exists. ADR-0008 now carries the annotation this paragraph promised (R-0008-D25, closed by ADR-0074).

   > **[Annotated by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.").]** **The PMU instrument has a per-core worker pair** (ADR-0081 D5.6, Amends row 11; A-Q1): `am_pmu_rpi4_worker_begin()` and `am_pmu_rpi4_worker_read()` in `am_pmu_rpi4.c`, under `AMINDS_CORES_K` only, both `noinline`, programming core 1's own PMU (never programmed before; a probe tests it, R-PMU-CORE1) and bracketing each replay on core 1. `check_pmu_confinement.sh` ("every `mrs`/`msr` of the PMU is in `am_pmu_rpi4.c` and `boot.S`") needs no change.

### D3 — The candidates, and which of them the rule can choose

`specs/image_layout_policy.md` §1 is normative.

| # | candidate | role |
|---|---|---|
| C0 | today's defaults, 16/8/4 | **selectable** — the control and the fallback |
| C2 | `-falign-functions=64` | **calibration, not selectable**: its answer is known (−6.90 %), so it is the boot that tests whether the instrument can see what it must explain |
| C4 | **the pinned hot path**: `-ffunction-sections` and an explicit order at the head of `.text` | **selectable** |
| C5 | **C4 under perturbation** — C4's tree with R0459's music-stage delta removed, so the non-pinned text is re-partitioned exactly as adding it was | **not selectable** — C4's stability evidence, read only through the rule's clause 3 |

Revision 1 made stability disqualifying for every candidate while giving
most of them one image, so the rule could not choose them; revision 2 fixed
that for three candidates and reintroduced it for C5, and left
`-falign-functions=32` and `-falign-loops=32` in the table with no boot at
all. **Both are now dropped** — Gate 0's static test found no support for
an alignment mechanism and C2 brackets that family at its known-bad end —
and they are recorded here as **considered and not measured**. C5 is
declared not selectable, so the rule cannot elect "C4 plus a perturbation"
as the project's policy.

**C4 changes two things at once**, and the record should not pretend
otherwise: `-ffunction-sections` is itself a layout perturbation — it
removes the translation-unit grouping of `.text` — and the explicit order
is applied on top of it. If C4 wins, the policy is the pair; no future
release may cite C4's win as evidence for pinning alone.

**C4 creates a link-time contract, and it is checked, not assumed.** Under
`-flto` the hot functions' assembler names carry backend suffixes
(`am_machine_step.constprop.0`, `handle_bne.lto_priv.0`), and those
suffixes can change when unrelated code is added — the very event C4 exists
to neutralise. So the link script matches patterns, and **Gate 3 adds a
build-time assertion** that every pattern matched exactly once and that the
final order is the declared one: a pattern that silently stops matching
would leave a policy that looks applied and is not (§16.3). **This is the
second item that is Francesco's under §6.3**: it is a new coupling between
the platform build and the model's symbols.

### D4 — The matrix and the pre-declared reading

`specs/image_layout_policy.md` §§2–4 are normative. In summary:

- **One sitting, eight boots**, the control at both ends, and **boots 1, 3
  and 5 continue past R0375 to the R-PO capacity line** — because the items
  this release protects are read on the busy machine, not on R0375's idle
  guest. No extra boot; about forty seconds each.
- **Validity** is pre-declared and includes what is achievable:
  `INST_RETIRED` within ±0.5 % between boots of one image (the guest's UART
  busy-waits vary per boot, so identity is not achievable and is not
  required), a plausible IPC, `probe=ok`, wrap counts present, `throttled`
  0x0, and identical step and CCK counts.
- **Attribution requires two things of a counter**: a rate movement above
  10 %, **and** the ability to pay the bill — Δevents × a stated cost per
  event covering at least half of Δcycles. Without the second clause a
  counter that fires 245 times in a run could be named as the mechanism
  behind a 1.1 × 10⁹-cycle deficit.
- **Honest failure:** if nothing attributes while the wall clock moves by
  more than 3 % — 300× the board's measured repeatability — the attribution
  is recorded as **failed**, the policy is chosen on the wall clock, and the
  mechanism stays a residual with an owner.
- **The policy** is the fastest **selectable** candidate — C0 or C4, and
  those two only — that also keeps its two same-source images within 1 %,
  keeps C5 within 1 % of C4 in both configurations, and reads **capacity
  ≥ 115 and busy+output ≥ 1.15×** (RTF-3's operational criterion). **If
  nothing survives, the policy is C0** — declared rather than inherited —
  with the residual recorded.
- **Validity** also requires each boot's `INST_RETIRED` to be within ±2 %
  of the boot-1 value **of its own configuration**: the release's premise
  is that the images differ only in layout, and that clause is what tests
  it.

### D5 — What ships either way

- The instrument, in the image, with its print block.
- The measurement record, counters included, in the release's `docs/`.
- The policy as D4's rule decides it, in the build files, with its measured
  cost and its toolchain version beside it.
- **Register rows**, each with an owner and a concrete trigger:
  1. the image-level uncertainty that survives the chosen policy — owner
     Platform Output, trigger: any cross-image performance comparison, or a
     binding capacity reading within 2 % of its bar;
     > **[Amendment A2 to ADR-0072 (R0532), RATIFIED by Francesco 2026-10-08.]** At R0532's freeze the closure audit re-homes A2's new row **R-LAYOUT-LOTTERY** into this row: the sitting's PMU counters (`brmis`, `inst`, `cyc` on the Kickstart status line) make the mechanism readable on every sitting, and a sitting whose gap is attributed to layout state by A2's rule (spec `specs/window_copy_r3.md` §6 P3) records both numbers here. The row's owner and triggers are unchanged (live form: `PLATFORM_INPUT_MILESTONE_STATE.md:128`).
  2. **the disposition of the existing instrument row**, which still says
     "the repaired images unrun" although `attribution.md` §9.3 reports the
     repaired reading. R0460 inherits that instrument and closes the row.

### D6 — Platform Output conventions and disclosed limits

**These are Platform Output conventions in Francesco's sense** — choices
about what the platform presents and measures, not about what the machine
is — and they are classified as such here so they are ratified as such
(attempt 2's N-19).

0. **Every shipped image prints a `[PMU]` block on its console**, Kickstart
   included, permanently. That is a visible change to what the
   reconstructed machine emits, decided for measurement reasons, and it is
   put to Francesco as a convention rather than arriving as a consequence
   of D5.

   > **[Amendment A2 to ADR-0072 (R0532), RATIFIED by Francesco 2026-10-08 ("ratifico A2 ad ADR-0072 (revisione 7)", Q2 sì; A2.D2 and Amends 6).]** D6.0 is **amended**: every image that carries the Kickstart stage (`-DAMINDS_KICKSTART`: the bench images, the hash image, the write-and-reboot image, the shipped Kickstart image) prints, on every five-second status line, a ` pmu: inst=<d> cyc=<d> brmis=<d> brpred=<d> l1d=<d> ipc_x100=<n> w=<six wrap counts>` field (or ` pmu=void`) — new console output, decided for measurement reasons, exactly D6.0's class. **A gap stated by A2 (N6):** since R0497 the one `[PMU]` block the shipped images print is `print_pmu_reading` (`src/hal/rpi4/main.c:620`, called at `:2936` inside the bring-up stages), so D6.0's "every shipped image prints a `[PMU]` block, Kickstart included" was unmet on every `stages=off` image; the ` pmu:` field is what satisfies it for the Kickstart images (a window-by-window field, not the block's one end-of-run reading). The R-PO and R0375 stages are unchanged.

   > **[Annotated by ADR-0074 (R0535), RATIFIED by Francesco 2026-10-09 ("atifico ADR-0074, A-Q3 a"; first letter lost in transmission).]** Images built with `AMINDS_SMP=ON` print `[SMP]` boot lines and a ` smp=a/3 wk=…` status field (and, after a secondary's fault, a WARNING): D6.0-class output decided for measurement reasons (ADR-0074 D10). Under ADR-0074 D1 no shipped image prints it. D6.0's `[PMU]` block / ` pmu:` field in every shipped image is unaffected.

   > **[Annotated by ADR-0075 (R0536), RATIFIED by Francesco 2026-10-10 ("R0536: A-Q1 sì, A-Q2 a, A-Q3 sì").]** Images built with `AMINDS_SMP_BARRIER=ON` print `[BAR]` boot lines and a ` bar:` status field: D6.0-class output decided for measurement reasons (ADR-0075 D10); no shipped image prints it (D1). The ` pmu:` and ` smp=` fields are unaffected.

   > **[Annotated by ADR-0076 (R0537), RATIFIED by Francesco 2026-10-10 ("R0537: A-Q1 sì, A-Q2 no").]** Images built with `AMINDS_LINE_PROFILE=ON` (which carry `AMINDS_SMP_BARRIER`) also print two `[LP]` boot lines, an ` lp:` status field and six `[LP]` lines after each status line: D6.0-class output decided for measurement reasons (ADR-0076 D7); no shipped image prints it. The ` pmu:`, ` smp=` and ` bar:` fields are unaffected.

   > **[Annotated by ADR-0078 (R0539), RATIFIED by Francesco 2026-10-10 ("A-Q1: sì; C1 a; C8 ramo").]** The `[SMP]` boot line and the ` smp=` status field are now in **every default image** (`AMINDS_SMP` on by default): D6.0-class output decided for measurement and for the shipped substrate (ADR-0078 D4: one compact `[SMP]` line on a nominal release, the three detailed lines on a deviation and in the research images). The ` pmu:` field is unaffected.

   > **[Annotated by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.").]** Images built with `AMINDS_SMP_CORES` and one of the board-hash, forced-wait or tripwire options print the ` cores:` block in the status line (kind `h`, `w` or `k`) and, in the tripwire image, the `[CK]` and `[CH]` lines (ADR-0081 D7, Amends row 12): D6.0-class output decided for measurement reasons. No shipped image prints it; the cores-plain image C prints none of it.

1. **The instrument perturbs what it measures**, and D5 answers it: because
   it ships in the image rather than behind a build switch, the measured
   images and the shipped image share a layout. Boot 1 against the
   sitting's 3.410× measures the instrument's own displacement, and that is
   reported.
2. **The counters are the core's, not the system's.** L2 is shared with
   three parked cores; firmware DRAM traffic is not counted. Rates are
   compared only within this matrix.
3. **The policy is chosen on one workload**, R0375's guest, and the items
   at risk are read on another. Boots 1, 3 and 5 read both, which bounds
   the mismatch rather than removing it. Trigger for revisiting: a future
   workload whose hot path differs, or a capacity reading within 2 % of its
   bar.
4. **The board's core revision is recorded, not assumed** (`MIDR_EL1`).
5. **The engine-profile switch is not this switch.** R0449's build refuses
   `AMINDS_ENGINE_PROFILE=ON` with a Kickstart ROM; R0460's instrument
   compiles nothing out and ships in every image, Kickstart included.

## Alternatives

- **(A) Do nothing, and treat the 6 % as noise.** Rejected: it is not
  noise — the board repeats to the millisecond — and it can fail a binding
  fidelity item.
- **(B) Choose an alignment from the literature.** Rejected: Gate 0's own
  static test refuted the mechanism the literature would suggest, the TRM
  does not publish the predictor's geometry, and measurement on the
  reference target is the project's rule.
- **(C) Pin the hot path by hand-written placement in assembly.** Rejected
  as disproportionate: a link-script order is reversible and reviewable.
- **(D) Measure on the host.** Rejected: a different core. It may screen
  candidates; it may not choose one.
- **(E) Make the model faster instead.** Out of scope, and it would not
  remove the variance: the same model, unchanged, is what varies.
- **(F) Ship the instrument behind a build switch, as the engine profile
  is.** Rejected: then the measured images and the shipped image differ in
  layout, which is the one thing this release cannot afford (D6.1).

## Consequences

- Every performance figure carries an image-level uncertainty of about 7 %
  until the policy exists. Comparisons made **within** one image, or
  between images of the same tree and flags, are unaffected — which the
  frozen R0375 method already required.
- ADR-0056 A3's re-read waits for this release, as A3.5 pre-declared.
- The project gains a permanent way to answer "why is this slower?" with a
  measurement, and closes a stale instrument row while doing it.
- `boot.S` clears the EL2 PMU traps in every build, not only the profile
  build.

## Decisions for Francesco

1. **Ratify ADR-0057 revision 4**, which decides the instrument, the
   candidates and the rule — not the policy, which the sitting decides.
   **RATIFIED 2026-09-12 ("ratifico").**
2. **Three items are yours**, and they are named rather than left inside a
   Gate 3 diff. **All three RATIFIED 2026-09-12 with the ADR:**
   - **the bootstrap change** (§6.3): `boot.S` clears
     `MDCR_EL2.TPM`/`TPMCR` unconditionally, because the instrument ships
     (D2.5; ADR-0008 annotated at Gate 3);
   - **the link-time contract** (§16.3): C4 couples the platform's link
     script to the model's LTO-generated symbol names, checked by a
     build-time assertion (D3);
   - **the permanent `[PMU]` print** in every shipped image, Kickstart
     included — a Platform Output convention under your standing rule
     (D6.0). The blind reviewer added this one; the session had left it
     implicit in D5.
3. **The sitting is eight boots**, about fifteen minutes with the three
   capacity readings, and it is the only target time this release asks
   for.
