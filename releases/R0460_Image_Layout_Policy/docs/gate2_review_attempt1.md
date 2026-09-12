# R0460 / ADR-0057 — Gate 2 Architecture Review, attempt 1 (blind, independent)

**Model, as configured (§7.2; Gate Model Policy rule 14).** Opus 5, at the
subagent's frontmatter default. No milestone override applies: the Machine
Timing design-phase pin closed 2026-08-24 (`CLAUDE.md`), so this Gate runs
on the ordinary rule-13 escalation default (Opus). No fallback was observed
during this review. Effort: maximum available to this invocation.

**Basis of the review.** The repository at `main` `0033985c`, read blind:
ADR-0057, the R0460 release document, `docs/research_gate0.md`,
`docs/sources/`, `docs/evidence/`, `research/Target_Speed_Variance/`
(plan, reading, the seven captures and their README),
`HISTORICAL_BOOT_MILESTONE_STATE.md`, ADR-0056 A3.5,
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`, the Manifest, and the shipped
sources (`src/hal/rpi4/`, `CMakeLists.txt`, the frozen guest). Everything
numeric below was re-derived or re-run here; nothing was taken on the
record's word. Nothing was run on hardware and no ROM was read.

---

## 0. Verdict

**FAIL.**

Three independent blocking classes, any one of which is a re-attempt
trigger on its own:

1. **Citation integrity (§6.4, and Francesco's ADR-0047 ruling).** Four of
   the five committed TRM excerpts do not contain the passages the Gate 0
   record quotes from them; the fifth carries one of the three claims its
   own filename advertises. The **entire** technical basis of D2 — the
   cache geometry, the PMU event numbers, PMCR_EL0's accessibility,
   MDCR_EL2.TPM's reset value, the branch-prediction structures — is cited
   to evidence that does not carry it. I independently corroborated the
   *claims* and found no factual error; the ruling is nonetheless
   unconditional, and here it is not a formality: the one place the record
   did **not** look in the TRM is the place where the instrument is broken
   (finding B-3).
2. **The instrument reproduces a defect this project has already
   measured, recorded, repaired and paid a target session for.** ARMv8.0
   event counters are 32 bits; over R0375's ~11.1 s at 1.5 GHz at least
   two of D2's six events wrap several times. The project knows this
   (`HISTORICAL_BOOT_MILESTONE_STATE.md:307`;
   `research/RealTime_Fidelity_Recovery/attribution.md:376`), and the
   repair — polling `PMOVSCLR_EL0` in the run loop — is committed code
   (`77acada7`). D2 mentions neither, and its clause *"No counter is read
   inside the model's step loop"* **forbids the only repair the project has
   ever made work.**
3. **The EL1 access story contradicts the project's own boot code.** D2
   concludes "no EL2 work" from MDCR_EL2.TPM's reset value. `boot.S`
   already rejects exactly that reasoning in writing, and clears
   TPM/TPMCR — but only under `#ifdef AM_ENGINE_PROFILE`, which the
   shipped kernel does not define. An instrument that ships in the image
   (D5) needs a change to `boot.S`, i.e. to the ADR-0008 bootstrap
   boundary, which ADR-0057 does not name.

The release's *direction* is right, its problem is real and well
measured, and much of the design (the pre-declaration discipline, C4,
the calibration boot, the disclosed perturbation) is good work. But the
sitting is one-shot and irreplaceable, and as specified it would be spent
on an instrument that cannot be trusted to produce valid numbers, under a
rule that cannot select three of its five candidates.

---

## 1. What is genuinely new here

Stated explicitly, as Gate 2 must:

- **A declared build-layout policy.** The relative placement of compiled
  code has never been a project decision. It is today the AArch64
  backend's default (16/8/4), inherited, and measured to be worth up to
  7 % of the machine's speed — which Francesco has ruled is Historical
  Fidelity, not optimisation (2026-09-04). Making it a decision is new
  architectural surface at the platform layer.
- **A PMU event-counter instrument in the shipped image.** New *as
  shipped*. It is **not** new as a capability — see B-3 — but every prior
  PMU instrument was research-only, behind a build switch, and proven
  byte-identical when off (`research/Platform_Output_Cost/pmu_profile.md`).
  D5 puts one in the image permanently. That is a new, permanent HAL
  surface and a new Platform Output convention.
- **A link-time ordering contract between the platform build and the
  model's own symbol names** (candidate C4). This is the genuinely new
  *coupling*, and the one thing here that a future release can break
  silently. See C-3.

**No new CPU state. Nothing in `src/machine`.** The release document and
the ADR both say so and I confirm it: the escalation is justified by new
architecture at the platform layer, not by machine state.

---

## 2. Blocking findings

### B-1 — The committed sources do not carry the claims cited to them (§6.4; ADR-0047 ruling; A-iv)

The Gate 0 record quotes S1 "verbatim" in eleven passages
(`docs/research_gate0.md:58-88`) and commits five excerpt files as the
evidence for them. I grepped every excerpt for every load-bearing string.
**One sentence of the eleven is present.**

| excerpt file | what its header and the record claim it carries | what it actually contains |
|---|---|---|
| `docs/sources/a72_trm_r0p3_L1_memory_system.txt` (73 lines) | §6.1: "48KB 3-way set-associative instruction cache", "Fixed line length of 64 bytes", PIPT, LRU, "32KB 2-way set-associative data cache", the hardware prefetcher | MMU / TLB translation-table-walk prose (TG0, TTBR, IRGN, permission faults). No occurrence of `48KB`, `3-way`, `32KB`, `2-way`, `PIPT`, `LRU`, `64-byte`. |
| `docs/sources/a72_trm_r0p3_pmu_events.txt` (194 lines) | "Table 11-24, the event numbers this release will use" — 0x01, 0x02, 0x03, 0x04, 0x08, 0x10, 0x11, 0x12, 0x14 | PMPIDR4 / PMCIDR0–3 peripheral-and-component-ID register descriptions (§11.7). **Not one event number and not one event mnemonic.** |
| `docs/sources/a72_trm_r0p3_fetch_unit.txt` (33 lines) | "The instruction fetch unit fetches … up to three instructions per cycle …" and the 48 KB L1I bullet | §2.1.1 "Components of the processor" — a nine-item bullet list. The quoted sentences are on the following page and are not in the file. |
| `docs/sources/a72_trm_r0p3_program_flow_prediction.txt` (73 lines) | §6.5: BTB, 2-level global-history direction predictor, indirect predictor, return stack, static predictor | §6.4.1/6.4.2 memory types and coherence (No-Allocate, Write-Through, MESI). No occurrence of `BTB`, `predictor`, `return stack`. |
| `docs/sources/a72_trm_r0p3_pmcr_el0.txt` (34 lines) | "PMCR_EL0's accessibility" — the accessibility table (RW at EL1 NS) **and** MDCR_EL2.TPM's reset value | Only §11.1's *"The processor PMU provides six counters."* — the single claim that survives. **No** PMCR_EL0 accessibility table, **no** MDCR_EL2, **no** `TPM`. |

Verification (reproducible):

```
$ cd releases/R0460_Image_Layout_Policy/docs/sources
$ LC_ALL=C grep -a -i -E "48KB|3-way|32KB|2-way|PIPT|LRU|six counters|BR_MIS_PRED|0x11|0x17|TPM" *.txt
a72_trm_r0p3_pmcr_el0.txt:6:The processor PMU provides six counters. …
```

The shape of the error is a window offset in whatever harvested the
excerpts: each file lands one page or one section away from its target
(`fetch_unit.txt` stops immediately before §2.1.2's fetch bullets;
`pmcr_el0.txt` stops immediately before §11.1's register text). That
makes it a mechanical defect rather than a fabrication — but the ruling
Francesco gave at ADR-0047's ratification does not distinguish: *a
citation to a document that does not carry the claim is BLOCKING.* The
Gate 0 record then asserts (`research_gate0.md:45-47`) that "the tables
this record cites (11-24, the accessibility tables) survived extraction
as column runs and were read as such" — A-iv requires that to be
**shown**, and the committed file shows the opposite.

**Stated in fairness, because §6.4 is about truth as well as sourcing:**
I checked every disputed claim independently and found **no factual
error**. The A72's L1I is 48 KB/3-way/64 B PIPT and its L1D 32 KB/2-way;
0x01/0x03/0x08/0x10/0x11/0x12/0x14/0x17 are the PMUv3 numbers the record
gives them; the PMU has six counters. The defect is evidentiary, not
substantive — and it is still blocking, and B-3 shows why the project is
right to treat it that way.

**Remedy.** Re-extract each excerpt so that it *contains* the quoted
passage, and add to the source README the check that catches this class
mechanically: for every verbatim quotation in the Gate 0 record,
`LC_ALL=C grep -a -F` the quoted string against the committed excerpt and
record the hit. A quotation that does not grep is not a citation.

### B-2 — 0x17 is used by D2 and appears nowhere in the record; no B-i cross-check exists for the event table

Independently of B-1: the record's own enumeration of Table 11-24
(`research_gate0.md:80-83`) lists 0x01, 0x02, 0x03, 0x04, 0x08, 0x10,
0x11, 0x12, 0x14. **`0x17` L2D_CACHE_REFILL is not among them**, yet
ADR-0057 D2's table (`docs/adr/0057-image-layout-policy.md:83`) assigns
counter 5 to it. The one event number that carries "whether a miss is
served on-chip or from DRAM" — the release's own DRAM-vs-L2
discriminator — is sourced to nothing at all.

Family B-i also fails for the whole table: "any claim resting on a SINGLE
source states what independent evidence was checked against it". None is
stated. And the cross-check B-i asks for ("the project's own derived data")
is sitting in the repository unused:
`research/RealTime_Fidelity_Recovery/attribution.md:364-370` records this
board answering `PMCR_EL0.N = 6` and `PMCEID0_EL0 = 0x7FFF0F3F` — bits
0–5, 8–11 and 16–30 set, which is *this board* confirming that every one
of D2's six events (bits 1, 3, 8, 16, 17, 23) is implemented. That is
better evidence than the TRM for the purpose, and the record does not
have it.

**Remedy.** Add 0x17's own extracted line from Table 11-24; cite the
project's own PMCEID0_EL0 capture as the convergent cross-check; and have
the instrument read and print `PMCR_EL0.N` and `PMCEID0/1_EL0` at run
time (prior art already does), so the event set is verified on the board
rather than assumed from a manual.

### B-3 — The instrument, as specified, silently produces invalid counts; and D2 forbids the repair the project already made

**The arithmetic.** R0375's timed run is 11.058–11.913 s of wall clock
(`research/Target_Speed_Variance/data/*.log`) at ~1.5 GHz
(`config.txt:42` `force_turbo=1`), i.e. ≈1.66×10¹⁰ core cycles. ARMv8.0
`PMEVCNTRn_EL0` are **32 bits** (2³² ≈ 4.29×10⁹):

- `CPU_CYCLES` on an event counter wraps ≈ **3.9 times** per run (≈ one
  wrap per 2.9 s);
- `INST_RETIRED` at the IPC this project measured on this board (2.16,
  `attribution.md:631`) reaches ≈3.6×10¹⁰ — ≈ **8 wraps** (one per 1.3 s).

D2 specifies exactly one read before and one after
(`0057-image-layout-policy.md:98`: *"it reads six registers before the
run and six after"*). Two of the six values would therefore be residues
modulo 2³², and — the dangerous part — they would look like plausible
numbers. This is not a hypothetical: it is verbatim what happened to this
project on 2026-09-04, was diagnosed
(`attribution.md:376-380`: *"The six event counters are unusable: they
wrapped … the printed values are residues modulo 2³² … INST_RETIRED at
1.8 × 10⁹ against 1.4 × 10¹¹ cycles is the give-away"*), cost a research
session, and is **still an open row in the live register R0460 itself
cites**: `HISTORICAL_BOOT_MILESTONE_STATE.md:307`.

**The repair exists, in this repository, wrapped around this very guest.**
Commit `77acada7` adds to `src/hal/rpi4/guest.c` an overflow-safe
six-event instrument: `k_pmu_events[6]`, `PMEVTYPER` programmed with
P=U=0, `PMCNTENSET_EL0 = 0x8000003F`, `PMCR_EL0` E|P|C|LC, a
`pmovsclr_el0` poll every 4096 steps accumulating a software high word,
and mailbox clock/throttle queries at start and end. Its results are
§9.3's valid reading ("the wrap counts are printed — INST_RETIRED 17
wraps"). **ADR-0057 cites none of this**, and D2's constraint *"No
counter is read inside the model's step loop"* rules the repair out by
construction.

Three Manifest consequences: §6.4 (the instrument's own behaviour was not
investigated against the ground truth that was available — the TRM's PMU
chapter and the project's own record); §6.5 (an existing implementation
is being replaced without understanding it); §7.2 (a counter printed
without its wrap count is an unexplained number).

**Remedy — and it is compatible with D2's intent.** D2's prohibition is
sound in motive (no per-step cost, no leakage into `src/machine`), and it
does not have to be given up:

1. Put `CPU_CYCLES` on **`PMCCNTR_EL0`**, which is 64 bits in AArch64 and
   cannot wrap over this run. The existing HAL unit already reads it
   (`src/hal/rpi4/am_pmu_rpi4.c`). This costs nothing and **frees
   counter 0** — D2's "exactly the six the core provides" currently
   spends a scarce counter on a value the core gives away.
2. Poll `PMOVSCLR_EL0` **at the guest's twenty line boundaries** (≈0.55 s
   apart), not per step. The fastest remaining counter wraps no faster
   than once per ~1.3 s, so 0.55 s carries >2× margin; the cost is twenty
   reads over the whole run, outside the step loop, in the HAL's own
   harness — no per-step work and no model coupling. State the margin
   arithmetic in the spec, as the prior instrument did.
3. Print each counter **with its wrap count**, and treat a counter whose
   wrap count is not reported as unreadable.
4. Spend the freed counter on `BR_PRED` (0x12) or `L1I_CACHE` (0x14), so
   the mispredict/refill numbers have their own denominators — which
   §2's own "what remains" list (`research_gate0.md:141-146`) asked for
   and D2 then dropped.

### B-4 — "No EL2 work" contradicts this kernel's own boot code, and the boot.S change it implies is unnamed (§6.3, ADR-0008)

D2 (`0057-image-layout-policy.md:85-89`) concludes from MDCR_EL2.TPM's
reset value that "the kernel enables and reads the counters at its own
exception level, with no EL2 work." `src/hal/rpi4/boot.S:65-77` says the
opposite, in the project's own voice:

> *"make sure EL2 does not trap EL1's PMU register accesses — MDCR_EL2.TPMCR
> (bit 5) and TPM (bit 6). Their reset value is 0, but the firmware's
> leaving them so is a fact to establish, not assume, and a trap here would
> hang the profiling session with no output."*

Three consequences the ADR must face:

- The clear is inside `#ifdef AM_ENGINE_PROFILE`. **The shipped kernel
  does not do it.** D5 ships the instrument in the image, so `boot.S`
  must clear TPM/TPMCR unconditionally — a change to the bare-metal
  bootstrap, which is ADR-0008's boundary and §6.3's "never modified
  unilaterally" list. ADR-0057 says Gate 3 "adds a HAL instrument and a
  build variant"; it also amends the boot sequence, and should say so and
  annotate ADR-0008.
- The failure mode if the assumption is wrong is a **trapped `mrs` at EL1
  with no EL2 handler** — i.e. the sitting is lost, not degraded. The
  project has never observed the PMU working at EL1 *without* the clear,
  because every PMU image so far has done the clear.
- `MDCR_EL2.HPMN` is not mentioned anywhere in the record. Its reset
  value is the implemented counter count, but on this board that is an
  assumption of the same class the boot comment refuses. The remedy is
  free: the instrument already must read `PMCR_EL0.N` (B-2), and the
  existing advancing-probe precedent (`am_pmu_rpi4.c:60-66`, "it must
  advance across a spin the compiler cannot remove") turns the whole
  question into a printed yes/no before the run.

**Remedy.** Name the `boot.S` change in the ADR, keep the
enable-and-probe pattern from the existing unit, and pre-declare that a
non-advancing probe voids the boot rather than producing a number.

### B-5 — D4's rule cannot select three of D3's five candidates, and the matrix spends 3 of 8 boots on them

D4 rule 2: *"The policy is the candidate that is fastest on boot 1's
stage AND whose two images (3 and 4) agree within 1 %."* Stability is
declared **disqualifying**, not a tie-break (`:147-148`).

But the matrix gives an image *pair* to only two candidates: C0 (boots 1,
8 R-PO and boot 2 Kickstart) and C4 (boots 3, 4). **C1, C2 and C3 have
one image each**, so their pair-spread is unmeasurable and rule 2 can
never be satisfied for them. The rule therefore reduces, before the
sitting, to "C4 or C0" — which is a defensible design, but it is not the
design D3 and D4 describe, and it means boots 5, 6 and 7 (C1, C3, C2) buy
attribution data only. Three of eight boots — 37 % of the scarcest
resource in the project — go to candidates the rule has already excluded,
without saying so.

**Remedy.** Choose one, explicitly: (a) state in D4 that C1/C2/C3 are
*calibration and attribution only, not selectable*, and justify each
one's boot on that basis; or (b) give the selectable candidates their
second image. My own view, offered as analysis not instruction: keep C2
(it is the most valuable boot in the matrix — the only image whose answer
is known in advance, and therefore the only validity check the instrument
itself gets), and consider spending C1's and C3's boots on a
**perturbation pair for C4** instead — C4 plus ~1 KiB of unrelated code,
which is the *literal* failure the register row recorded (R0459's music
stage moved the hot functions). That tests the remedy against the
disease; C1 and C3 test an alignment mechanism the Gate 0 static work
already found no support for.

### B-6 — The attribution rule can attribute the loss to a counter that cannot possibly pay for it

D4 rule 1 attributes the loss to "the counter that moves with the wall
clock … If no counter moves by more than 10 % while the wall clock moves
by more than 3 %, the attribution fails."

There is no **magnitude** test. A counter movement is only an explanation
if the events it counts, times their plausible cost, account for the
cycles lost. This project's own measurements make that gap concrete
rather than theoretical: on this board, on the model's per-CCK loop,
`attribution.md:634-639` measured **L1I refills 245 total** for an entire
run, L1D refills 3,806, L2D refills 185, and mispredict 0.83 %. If R0375
behaves anywhere near that, a +30 % move in L1I refills is +74 refills —
worth some thousands of cycles against a deficit of ≈1.1×10⁹. Rule 1 as
written would name it the attributed mechanism.

The same numbers carry a second warning worth stating plainly: **the
instrument as specified may well read "nothing moved"**, because five of
its six events are demand-miss counters on a workload the project has
already characterised as instruction-bound and cache-resident. The
mechanism most likely to be behind a 7 % alignment effect on an
in-order-fetch/out-of-order-issue A72 with near-zero misses is front-end
fetch and branch-structure behaviour — of which D2 can see only
`BR_MIS_PRED`. Rule 1's honest-failure branch would then fire, and the
sitting would have bought a null.

**Remedy.**
1. Add a sufficiency clause: an attributed counter must move by enough
   that `Δevents × a stated plausible cost per event` covers at least a
   named fraction (say half) of `Δcycles`; otherwise the attribution
   fails, whatever the percentage.
2. Anchor the 10 % / 3 % thresholds to the measured noise floor rather
   than leaving them bare (§7.2). The floor is exceptional and known:
   **11.058 s twice, to the millisecond** — ~0.01 %. Say that 3 % is
   300× the floor and 10 % is chosen against the counters' own
   run-to-run spread, which boots 1 and 8 will measure.
3. Reconsider the event set against the prior reading (B-3 remedy 4):
   with `BR_PRED` and `L1I_CACHE` present, a front-end change is visible
   as a rate, not only as a refill count.

---

## 3. Conditions

**C-1 — Gate 1 has not been performed; there is no `specs/`.** Every
recent release carries one (`releases/R0454…`, `R0456`, `R0458`, `R0459`),
per §30.2, and §28.4 requires behaviour, constraints, interfaces,
acceptance criteria and validation requirements. An ADR is not a
specification: nothing in ADR-0057 states the register sequence, the
enable/reset order, the print format, the call sites, the build switch,
or the byte-identity property. The release document still reads **"State:
Gate 0 in progress"** (`R0460_Image_Layout_Policy.md:79`) while the ADR is
at Gate 2. *Remedy: write `specs/pmu_instrument.md` and
`specs/image_layout_policy.md` before the ADR goes to ratification;
correct the State line.*

**C-2 — The policy is chosen on the idle guest; the items it exists to
protect are read on the busy one.** R0375's guest is `rulez.c` — a
`subq.l`/`bne` delay loop with 20 TRAP #15 prints (verified:
`tests/execution/frozen/rulez68k.bin`, `rulez.c`, 26,916,013 steps /
134,782,603 CCK). It opens no display and plays no sound. The binding
items the ADR's own Context invokes — RTF-3's busy+output ≥ 1.15× and
ADR-0056 D8.6's capacity ≥ 115 — are read on the busy machine with
Platform Output running, whose hot path (Denise, blitter, the line copy)
is different code. D6.3 discloses "this is one workload" but does not
confront that it is not the workload at risk. Worse, the release
document's acceptance clause 5 *requires* an R-PO reading on the chosen
image, and D4's matrix ends every boot at `*** R0375 PASS ***` and budgets
"about ten minutes". *Remedy: let boots 1, 3 and 8 (and, if the Kickstart
images run it, 4) continue to the R-PO capacity line — no extra boots, only
extra minutes — and reconcile acceptance 5 with D4 explicitly; or move
clause 5 to R0454's A3 sitting and say so.*

**C-3 — C4 creates a real coupling between the platform link script and
the model's LTO-mangled symbol names (§16.3, §14.2).** The build is
`-O3 -mcpu=cortex-a72 -flto` (`src/hal/rpi4/CMakeLists.txt:76`), and under
LTO the hot functions' assembler names are not their source names — from
the shipped ELF: `handle_move_generic.lto_priv.0`,
`am_machine_step.constprop.0`, `am_memory_storage_read16.isra.0`, and
`am_chipset_tick` is a *local* symbol. With `-ffunction-sections` the
section name follows the assembler name, suffix included, and those
suffixes are assigned by the LTO backend — they can change **when
unrelated code is added**, which is precisely the event R0460 exists to
neutralise. A link script that names them will then silently stop
matching and fall through to `*(.text*)`: the policy would appear applied
and not be. *Remedy: match with explicit patterns (`.text.am_chipset_tick*`),
and make Gate 3 add a build-time assertion — `tools/check_rpi4_boot_image.sh`
already does symbol checks with `RPI4_NM` — that every named hot section
matched exactly once and that the final symbol order is the declared one.
Declare the coupling in the ADR: a checked dependency is legitimate under
§16.3; an unchecked one is the definition of what §16.3 forbids.*

**C-4 — `icache_sets.py`'s hot set is not R0375's hot set.** `HOT`
(`docs/evidence/icache_sets.py:22-23`) is the four functions
`reading.md:22-25` happened to note were *the same size* across images,
plus `handle_move_generic`. For this guest that is wrong twice over:
`handle_move_generic` is 5,560 B — **87 of the 258 lines counted, a third
of the whole population** — and the guest executes `move` only in its 20
print lines, while the two instructions it executes ~28 M times,
`handle_subq_l_dn` (156 B) and `handle_bne` (244 B), are **absent**, as
are `am_bus_instruction_boundary` and `am_memory_storage_read16`. *In
fairness: I re-ran the script with the corrected set on the ELF available
to me and the conclusion survives — 8 functions, 268 lines, max 3 per set,
0 sets over 3 ways.* The answer looks right; the population analysed is
not. *Remedy: re-run on the three measured ELFs with a hot set derived
from the guest (or from a profile), and say in the record how the set was
derived.*

**C-5 — The static evidence is not reproducible from the repository
(§7.3, Reproducibility).** `icache_sets_output.txt` names its inputs as
`…/x-r0459-rpo/aminds_rpi4_boot.elf` etc.; those ELFs were built in a
scratch worktree that `plan.md:66-78` says is local and never pushed, and
no sha256 is recorded for any of them. The three-row table in
`research_gate0.md:125-130` cannot be regenerated or checked by anyone,
now or later. *Remedy: record each ELF's sha256 (the sitting already does
this for the `.img` files) and commit the `nm -S -t d` output the script
consumed — a few kilobytes that make the analysis reproducible forever.*

**C-6 — The refutation is stated more broadly than the test supports.**
`research_gate0.md:131` and the state-file row say the test "REFUTES
first-order I-cache conflict"; what it refutes is conflict *among these
five functions*, in a population of 258 lines over 256 sets whose mean
occupancy is 1.0 and where a set can only be over-subscribed if four of
five contiguous runs coincide. The rhetorical flourish — "the fastest
image has the worst distribution" — carries no cache meaning: 3 lines in a
3-way set is a full set, not a conflict. The ADR's own Context is
correctly bounded ("between the hot functions"); the release document and
the state file are not. *Remedy: carry the ADR's bound into both.*

**C-7 — The validity clause "INST_RETIRED … identical in every boot" is
not achievable.** Step and CCK counts are model-deterministic and are
identical; host retired instructions are not — the guest's 20 lines go out
over a 115200-baud UART through a busy-wait whose iteration count varies
per boot. A pre-declared validity clause that cannot be met either voids a
good sitting or gets waived afterwards, and Francesco's condition-trigger
discipline says a written condition must be able to fire honestly.
*Remedy: state a tolerance with its basis (e.g. ±0.5 %), and keep the
identity requirement where it belongs — on the step and CCK counts.*

**C-8 — The counter programming is unspecified (§7.2).** Not stated
anywhere: `PMEVTYPERn_EL0`'s filter bits (P/U must be 0 or the counters
exclude EL1 and read ~0 — their reset value is not architecturally
guaranteed), `PMCNTENSET_EL0`, the `PMCR_EL0` E/P/C order, the `isb`, the
advancing probe, `PMCR_EL0.N`, `PMCEID0/1_EL0`, and where the reads sit
relative to R0375's own `CNTPCT` bracket (they must be inside it, or the
cycles and the wall clock measure different intervals). Prior art
specifies all of this. *Remedy: the Gate 1 spec states the exact
sequence; Gate 3 verifies the shipped disassembly carries exactly the
expected reads, as `pmu_profile.md` did.*

**C-9 — The captures' provenance is disclosed in `data/README.md` and
not in the ADR.** The seven logs are *"the session's transcription of his
paste … written here from one template with each boot's own image, wall
clock and ratio substituted"*, and the ratios in `reading.md` are derived
(38.000 s / wall clock), not transcribed — the images themselves print two
decimals ("3.18x" where the ADR says 3.190×). The research record is
exemplary about this; the ADR, which is the durable artifact and the one
Francesco ratifies, repeats the figures with no caveat. *Remedy: one
clause in the ADR's Context.*

**C-10 — §21.4 is miscited.** `R0460_Image_Layout_Policy.md:13-14` invokes
"a validated machine behaviour changes **in the sense §21.4 cares about**"
for how fast the machine runs on the target. §21.4 is *Audio Pipeline
Architecture*. I have graded this a condition rather than a blocker
because it is a loose analogy rather than a quotation and because the
§28.3 criterion it supports ("new technical specifications are required")
holds on its own — but a reader applying the ADR-0047 ruling strictly
would call it blocking, and the fix is one line. *Remedy: drop the §21.4
gloss and rest the criterion on the first bullet plus Francesco's
2026-09-04 fidelity ruling, which is the real authority here.*

**C-11 — The relationship to the held build reserve is not stated.** The
reserve (`-O3 -mcpu=cortex-a72 -flto`) was Francesco's one-shot decision
(Roadmap v1.4; `attribution.md:648-676` measured it at 16–24 %), and it is
spent (`src/hal/rpi4/CMakeLists.txt:76`). A layout policy is a build-level
change of the same family. *Remedy: state explicitly whether the layout
flags are inside the reserve's scope or a separate lever, and cite the
decision that spent it.* Related, and part of the same statement: the
defaults 16/8/4 are **this toolchain's** (I verified them directly against
`aarch64-none-elf-gcc 15.2.1` and, independently, against Debian's
`aarch64-linux-gnu-gcc 14.2.0` — both give 16/8/4 with `-falign-labels`
unset). A future toolchain can change them, so the declared policy must
pin the toolchain version it was measured with, as §30.11 already does for
`-mcpu`.

**C-12 — Register hygiene.** Two rows: (a)
`HISTORICAL_BOOT_MILESTONE_STATE.md:307` ("the PMU instrument's event
counters are 32-bit and wrapped … repaired … the repaired images unrun",
owner "the Research", trigger "session 3") is stale — session 3 ran and
§9.3 reports valid counts — and R0460 is the release that inherits that
instrument and should dispose of the row. (b) D5's promised row for the
surviving image-level uncertainty must name its owner and its concrete
reopening trigger when it is written, not merely be promised.

**C-13 — The escalation finding is not recorded at Gate 0 (rule 14).**
ADR-0057's header asserts "Gate 3 runs on Opus (rule 13)", but the Gate 0
record contains no rule-13 finding — and rule 13's own last bullet puts
Gates 0 and 1 on **Sonnet** even in an escalated release, while the record
states it ran on Opus without noting the deviation. The model statement
itself is present and correct in form (`research_gate0.md:3-5`), which is
the harder half. *Remedy: add the explicit escalation conclusion to the
Gate 0 record, and record the Gate 0/1 model as a deviation with its
reason.*

---

## 4. Minor

- **m-1.** "speeds that differ by up to **6.9 %**" (`:16`) is the largest
  *same-tree* pair. The largest pair actually measured in the sitting is
  11.058 s against 11.913 s = **7.73 %**. The Consequences' "about 7 %" is
  fine; the Context's "up to" is not quite.
- **m-2.** The ±0.02× validity tolerance is inherited from `plan.md:52`;
  cite it, so it reads as precedent rather than as a fresh number.
- **m-3.** R0449's build refuses `AMINDS_ENGINE_PROFILE=ON` together with
  a Kickstart ROM (`src/hal/rpi4/CMakeLists.txt:153-157`, "the Kickstart
  stage runs under the paced governor, which the profile image compiles
  out"). Boots 2 and 4 are Kickstart images *with* the instrument, so
  Gate 1 must state that R0460's switch is not that switch and compiles
  nothing out.
- **m-4.** `CNTFRQ_EL0` is already printed by R0375 ("generic timer at
  54000000 Hz"); D2's list can say "re-printed beside the counters".
- **m-5.** D4's validity condition "`throttled` reads 0x0 in all eight" is
  observable only if the instrument itself prints the throttle line at
  R0375 time on **every** image, including the two Kickstart ones — the
  existing throttle print lives in the R-PO stage (`main.c:313-330`),
  which those boots never reach. D2 implies this; make it explicit.
- **m-6.** `am_pmu_rpi4.c:11-12` attributes the 64-bit cycle counter to
  `PMCR_EL0.LC`. In AArch64 `PMCCNTR_EL0` is 64 bits regardless, and LC is
  an ARMv8.1-PMU field; on an ARMv8.0 A72 the bit may simply be RES0. The
  code is harmless either way, but since B-1 shows PMCR_EL0's bit table
  was never actually extracted, Gate 1 should settle this from the TRM's
  own PMCR_EL0 description rather than inherit the comment.
- **m-7.** D6.1's honesty about the instrument perturbing the subject is
  the right instinct, and D5 resolves it better than D6.1 says: because
  the instrument is compiled into the shipped image (not behind a build
  switch, unlike the engine profile, which is proven byte-identical when
  off), the measured images and the shipped image share a layout. Say
  that explicitly — it is the argument that makes the sitting transfer.
  It is also a second argument for C4, which is the only candidate whose
  benefit is robust to later layout perturbation by construction.

---

## 5. Boundaries touched, and how

| boundary | touched? | assessment |
|---|---|---|
| **§14.2 Layer Responsibility** | yes | The instrument is a HAL responsibility (hardware measurement apparatus) and does not bypass a layer. The one strain is C4's link script reaching into model symbol names — a build-system artifact acquiring knowledge of the model's internals. Acceptable **if** declared and asserted (C-3). |
| **§14.3 No Leakage** | yes, and clean | No A72 property enters `src/machine`; ADR-0008's rule that the `mrs` lives in `src/hal/rpi4` is respected by the existing unit and must be by the new one. Worth noting for B-3: the wrap-polling remedy also lives entirely HAL-side (prior art put it in `guest.c`), so fixing B-3 costs nothing in leakage. |
| **§14.4 HAL boundaries** | yes | New permanent HAL surface (the instrument) **and** an unnamed change to the bootstrap (`boot.S`, MDCR_EL2). The latter is ADR-0008's territory and §6.3's — see B-4. |
| **§15.6 State Ownership** | yes | The counters are core state read by the HAL; snapshots and wrap high-words are new HAL-owned mutable state. It must be owned by exactly one unit and reset per run — prior art put `g_pmu_wraps` in `guest.c` while the register reads were in `am_pmu_rpi4.c`, a split the new unit should not repeat. No model state is touched. |
| **§16.2 Component Isolation** | yes, and enforced | "None changes what the model computes" is an acceptance clause (D3, and release acceptance 1), enforced by identical step and CCK counts. Correct. |
| **§16.3 No Hidden Coupling** | yes — the principal architectural finding | C4's link order couples the platform build to LTO-generated model symbol names, and will fail *silently* and *precisely when the release's own failure mode recurs*. C-3 is the condition that turns a hidden coupling into a checked one. |

---

## 6. §7.3, applied in order

1. **Historical Fidelity.** Correctly placed first: holding real Amiga
   speed is fidelity here (Francesco, 2026-09-04), so a 7 % image-level
   variance is a fidelity defect, not an optimisation opportunity. The
   release is right to exist. The one mismatch is C-2: the policy would be
   chosen on the idle guest while the fidelity items bind on busy+output.
2. **Architectural Correctness.** Served — the instrument sits where
   ADR-0008 says it must, and nothing in `src/machine` moves. Two debts:
   the unnamed `boot.S` amendment (B-4) and the undeclared link-script
   coupling (C-3).
3. **Maintainability.** This is where C4 costs. A pinned hot-path order is
   a permanent, silent-rot-prone constraint on a build that uses LTO. The
   price is worth paying — it is the only candidate that addresses the
   recorded defect — but it must be paid explicitly, with the build-time
   assertion, not assumed away.
4. **Reproducibility.** The weakest axis as it stands: the static evidence
   cannot be regenerated (C-5), the excerpts do not carry their claims
   (B-1), and the declared policy would be toolchain-version-dependent
   without saying so (C-11).
5. **Performance.** The object of the release, but correctly *not* the
   justification — the ADR reaches it through fidelity, not through speed
   for its own sake.
6. **Development Convenience.** Nothing is decided for it. D4's "one
   sitting" constraint is respect for Francesco's scarcest resource, not
   convenience — though B-5 shows three of the eight boots are not
   currently earning their place.

---

## 7. Does this need a new ADR? (§7.5)

**Yes, and ADR-0057 is the right instrument** — this is not a "no new ADR"
case. Three of §28.3's criteria and §7.5's threshold are met
independently: new technical specifications are required; a new permanent
HAL surface is introduced; and an architectural decision modifies existing
boundaries (the bootstrap's EL2 handling, and the link-time contract
between the platform build and the model's symbols). The project has no
prior ADR on build layout — I checked all 57 — so there is no precedent to
extend instead.

The ADR's *shape* is also right and worth defending: it ratifies a
**method** (instrument, candidates, rule), pre-declared before the
measurement, with the policy itself landing by amendment afterwards. That
is exactly the discipline ADR-0056 D8/A3.5 established and Francesco
ratified. §7.5's five required elements are all present — problem,
alternatives actually considered (A–E, and (D) "measure on the host" is
disposed of honestly), chosen solution, consequences, future implications
(D6.3's workload trigger).

Two things the ADR should carry that it does not: an explicit statement
that ADR-0008 is annotated (B-4), and the D6/D5 conventions restated as
Platform Output conventions in Francesco's sense — a layout policy and a
measurement apparatus are presentation-side choices, and his standing rule
is that those are classified and recorded as such.

---

## 8. Should this go backward to Gate 0 or Gate 1?

- **Back to Gate 0** for B-1 (re-extract and verify every excerpt), B-2
  (0x17 and the B-i cross-check), and the searches the corpus sweep never
  ran: the record swept S1 for cache and event terms but never for
  `PMOVS`, counter width/overflow, `PMCEID`, `PMCCNTR` or `HPMN` — the
  properties the instrument it specifies actually depends on (A-i). The
  corpus itself is also incomplete in a way the two-family discipline
  cares about: it enumerates six external sources and **not one of the
  project's own prior-art nodes** — `attribution.md`, `pmu_profile.md`,
  `am_pmu_rpi4.c/.h`, `boot.S`'s profile block, commit `77acada7`, and the
  live register's own instrument row. That is Family A's A3 mechanism
  (reading selection) at repository scale, and it is the direct cause of
  B-3.
- **Back to Gate 1** for C-1 (there is no Gate 1 yet), and for B-3, B-4,
  B-5, B-6, C-2, C-3, C-7 and C-8, which are all specification content.
- **Not back to scope.** The release's scope is right: §28.3 is satisfied
  on its first criterion, ADR-0056 A3.5 requires exactly this release
  before R0454's A3 images (verified at `docs/adr/0056-audio-dma-delivery.md:1943-1951`),
  and the register row it owns is correctly identified. Nothing here
  argues for folding R0460 into another release or for widening it.

---

## 9. What is right, recorded so the re-attempt keeps it

- The problem is real, and the measurement behind it is unusually clean:
  I re-derived every figure from the seven captures and they all hold —
  11.058 s twice to the millisecond, 6.90 % for `-falign-functions=64`,
  6.16 % for the Kickstart sibling, 0.004× across the three
  uniform-displacement images.
- The set arithmetic is correct: 48 KB / 3 / 64 = 256 sets, index bits
  [13:6], conflict stride 16 KB; L1D 32 KB / 2 / 64 = 256 sets, two ways.
- The toolchain claim is exactly right — I ran
  `aarch64-none-elf-gcc 15.2.1 -Q --help=optimizers -O3 -mcpu=cortex-a72`
  and got 16 / 8 / 4 with `-falign-labels` unset, and Debian's GCC 14.2
  agrees.
- Testing the cheap host-side hypothesis *before* spending a target
  sitting is exactly the right instinct, and it is what B-6's warning is
  built on.
- The pre-declared rule with an honest failure branch, the control at both
  ends, the known-bad calibration boot, the disclosed perturbation, and
  the refusal to choose a policy from the literature (alternative B) are
  all good discipline. **C2 in particular should survive any trimming of
  the matrix**: it is the only boot whose answer is known in advance, and
  therefore the only validity check the instrument gets.
- D6.4 (record `MIDR_EL1`, never assume the revision) is the right answer
  to B-1's r0p1/r0p3 question, and B-1 of the Gate 0 record states that
  question honestly.

---

## 10. Gate 2 verdict — a recommendation for Francesco

**FAIL**, on B-1 through B-6. The conditions C-1 to C-13 and the minors
apply to the re-attempt.

The release should proceed — the problem is real, it is measured, it
blocks R0454, and the design is broadly the right one. What must change
before Gate 2 can be re-attempted:

1. Every quoted passage lives in a committed excerpt that contains it,
   verified by a recorded `grep`; 0x17 sourced; the project's own
   `PMCEID0_EL0` capture cited as the cross-check (B-1, B-2).
2. The instrument re-specified against the project's own prior art:
   `PMCCNTR_EL0` for cycles, wrap counting via `PMOVSCLR_EL0` at a stated
   cadence with its margin arithmetic, wrap counts printed, the freed
   counter spent on a denominator event, and the full programming
   sequence written down (B-3, C-8).
3. The `boot.S` MDCR_EL2 change named, ADR-0008 annotated, and the
   advancing probe made a pre-declared void condition (B-4).
4. D4's matrix and rule made consistent, with a magnitude-sufficiency
   clause in the attribution and the thresholds anchored to the measured
   noise floor (B-5, B-6).
5. A Gate 1 specification, and the release document's State line
   corrected (C-1).

**I cannot and do not pass this Gate.** Final approval of Gate 2, and
ratification of ADR-0057 in whatever revision follows, rest with Francesco
(Manifest, *Human and AI Collaboration*; Roadmap §3). One item is his
alone rather than the author's: ADR-0057 as it stands would amend the
bare-metal bootstrap and create a link-time contract on model symbol
names — both HAL-boundary changes under §6.3 — and they should be put to
him as such, named, rather than arriving inside a Gate 3 implementation.
