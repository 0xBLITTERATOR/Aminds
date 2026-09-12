# R0460 — Gate 0 research: what the target's instruction side actually is, and what the toolchain actually does

**Revision 3, 2026-09-12.** Revision 2 answered Gate 2 attempt 1 (FAIL):
the sources re-cut and verified, the project's own prior art swept and
used, the static analysis corrected to the guest's real hot path, the
escalation recorded. Revision 3 adds attempt 2's citation conditions (the
missing excerpts, the corrected PMCEID0 bit list, Table 11-24's tail),
attempt 3's (PMOVSCLR's own row, the verifier made comment-blind), and the
corpus correction Francesco's question prompted: §4.3.1 **does** carry a
host-platform ground truth, and this record had said it did not.

**Model, as configured (§7.2; rule 14).** Opus 5, the orchestrating
session. No milestone override applies (the Machine Timing design phase
closed 2026-08-24).
- **The escalation finding, recorded here as rule 14 requires** (Gate 2
  attempt 1's C-13): R0460 introduces genuinely new platform architecture —
  a declared build-layout policy, a permanent PMU instrument in the shipped
  image, and a link-time contract between the platform build and the
  model's symbols — so it is an escalated release and its Gate 3 runs on
  Opus (rule 13).
- **A deviation, recorded rather than smoothed:** rule 13 puts Gates 0 and
  1 on Sonnet even in an escalated release. This Gate 0 and Gate 1 ran on
  Opus, the session's own model, because the session cannot switch models
  (`CLAUDE.md`, "Model changes are never a reason to stop"). Recorded per
  rule 14.

**The question this release decides.** The reference target runs the same
model at speeds that differ by up to 6.9 % depending on the image alone
(`research/Target_Speed_Variance/reading.md`). What layout policy does the
project build with, and on what evidence?

**A note on the corpus, corrected 2026-09-12 on Francesco's question.**
This paragraph previously said that §4.3.1's Authorized Technical Ground
Truth "is the Amiga and 68000 documentation, and it has nothing to say
here". **That was false, and it misdescribed the Manifest.** Since
2026-08-25 — on Francesco's own approval, when R0374 became the first
release to depend on a statement about AArch64 — §4.3.1 carries a **second,
normative group**:

> *"The primary technical references for the HOST PLATFORM on which it is
> reconstructed are: Arm Architecture Reference Manual for A-profile
> architecture (ARM DDI 0487); BCM2711 ARM Peripherals (Raspberry Pi 4
> reference platform datasheet)."*

So this release's questions **do** have a normative ground truth, and the
corpus is graded against it rather than assembled ad hoc:

- **Ground truth (host group, §4.3.1):** the Arm ARM (DDI 0487) and the
  BCM2711 datasheet. The Arm ARM is the authority for the *architectural*
  facts this release leans on — that `PMEVCNTRn_EL0` are 32-bit and
  `PMCCNTR_EL0` is 64-bit in AArch64, that overflow sets a bit in
  `PMOVSCLR_EL0`, that `PMCR_EL0.N` reads back `MDCR_EL2.HPMN` at
  Non-secure EL1.
- **The Cortex-A72 TRM is NOT in that list.** It is ARM's own document for
  this exact core, and §4.3.1's own clause governs it: *"Additional
  information sources may be considered only when their reliability is
  evaluated."* **Its reliability, evaluated:** it is the vendor's
  implementation document for the part this board carries, it is the only
  source for implementation-defined facts the architecture leaves open —
  the 48 KB 3-way L1I, the 32 KB 2-way L1D, six counters, which events
  Table 11-24 implements — and it cannot outrank the Arm ARM where the two
  meet. Where this record cites the TRM for an *architectural* fact rather
  than an implementation one, that is a weighting defect, and §3's B-6
  disposes of the ones that remain.
- **The project's own measurement on this board** (S7) outranks both for
  "what happens here", per Francesco's standing rules on measurement.

The two-family discipline (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`) is
applied to that corpus.

---

## 1. Family A — completeness: the corpus, and every node's disposition

**The corpus, enumerated before searching:**

| # | source | authority | how obtained |
|---|---|---|---|
| S1 | **Arm Cortex-A72 MPCore Processor Technical Reference Manual, r0p3**, ARM 100095_0003_06_en | **primary** for the core | fetched 2026-09-12, text extracted with `pdfminer`. The excerpts in `docs/sources/` are cut **anchored to the quoted passages** and `docs/sources/verify_quotes.sh` greps every quotation against them (installed after attempt 1's B-1, where four of five excerpts landed a page away from their target) |
| S2 | The same TRM, **r0p1** (Arm documentation-service copy `5e7b6c28…`) | primary, wrong revision | fetched first; **superseded by S1**, see B-1 |
| S3 | **The toolchain itself**: `aarch64-none-elf-gcc 15.2.1 (Arm GNU Toolchain 15.2.Rel1)`, `-Q --help=optimizers -O3 -mcpu=cortex-a72` | **primary** for what is in force | run 2026-09-12 |
| S4 | **GCC 14.2 manual**, "Optimize Options" | secondary for the flags' meaning | fetched 2026-09-12 |
| S5 | **The project's own measurement**: the seven-boot sitting | **primary** for what it costs here | 2026-09-12 |
| S6 | **The built images themselves** (`nm` on the ELFs the sitting measured) | primary for where the code sits | 2026-09-12; the ELFs' sha256 and their `nm` dumps are committed under `docs/evidence/nm/`, so the static table below is reproducible |
| **S7** | **The project's own prior art on this exact instrument**: `research/RealTime_Fidelity_Recovery/attribution.md`, `research/Platform_Output_Cost/pmu_profile.md`, `src/hal/rpi4/am_pmu_rpi4.c/.h`, `boot.S`'s profile block, commit `77acada7`, and the live register's own instrument row | **primary** for what this board does, and for what has already gone wrong | swept 2026-09-12, revision 2. **Attempt 1 missed it entirely** — Family A's reading-selection mechanism at repository scale, and the direct cause of that attempt's B-3 |

**Searches run across S1's full text** (not by chapter, per A-i), with
`LC_ALL=C /bin/grep -a` (A-iv-bis), and every hit's disposition:

| search | hits | disposition |
|---|---|---|
| `L1 instruction cache`, `instruction cache is` | 8 | **used**: §6.1 and the fetch-unit list (below). The others are maintenance-operation and ECC-configuration mentions — consulted, irrelevant to placement |
| `BTB`, `branch predictor`, `Global History`, `loop buffer` | 10 | **used**: §6.5 and the fetch-unit list. "loop buffer" returns nothing: the A72 TRM describes no loop buffer, and this record does not assume one |
| `PMU events`, `L1I_CACHE_REFILL`, `BR_MIS_PRED` | 12 | **used**: Table 11-24, the event numbers below |
| `PMCR_EL0`, `PMUSERENR`, `MDCR_EL2`, `TPM` | 12 | **used**: the accessibility table and TPM's reset value |
| `six counters` | 1 | **used**: "The processor PMU provides six counters" |
| `PMOVSCLR`, `PMEVCNTR`, `PMCEID0`, `HPMN`, `PMCCNTR` (revision 2, attempt 1's §8) | 3 / 6 / 3 / 3 / many | **used**, each with its own committed excerpt: the PMU register summary gives `PMEVCNTRn_EL0` as *"RW 32-bit Performance Monitors Event Count Registers"* and `PMOVSCLR_EL0` as *"RW 32-bit"*; `MDCR_EL2.HPMN` *"Defines the number of Performance Monitors counters that are accessible from Non-secure EL1"*; `PMCEID0_EL0` is the implemented-event bitmap. These are the properties the *instrument* depends on, and attempt 1 never swept for them |
| **Table 11-24's full extent** (revision 2, attempt 2's N-16) | one table | **dispositioned**: the table runs `0x00`–`0x1E` and then jumps to the ARMv8 optional block `0x40`, `0x41`, `0x42`, `0x43`, `0x46`, `0x47`, `0x48`, `0x4C`… The rows past `0x1B` are `0x1C TTBR_WRITE_RETIRED`, `0x1D BUS_CYCLES`, `0x1E CHAIN`; the `0x4x` block is L1D load/store detail. **None of them can see a front-end effect**, which is the mechanism §2.5 leaves standing, so none is chosen — and that is a disposition, not an omission. `PMCEID1_EL0` (events `0x20`–`0x3F`) has never been read on this board; the instrument prints it, so the next sitting knows what else this silicon offers |

**A-iv (what the document contains, not what its text layer surrenders):**
S1 is 577 pages and extracted to 1,084,597 characters of text; the tables
this record cites (11-24, the accessibility tables) survived extraction as
column runs and were read as such. No figure is cited, so no image-only
page is load-bearing here.

**A-v (what the sources DO state where they are silent):** the TRM
describes the BTB, the global-history direction predictor, the indirect
predictor and the return stack **without giving any of their sizes or
indexing functions**. This record therefore makes no claim about branch
predictor capacity or aliasing behaviour, and the measurement is designed
so that the counters, not the record, answer that question.

### What S1 states, verbatim

- *"The instruction fetch unit fetches instructions from L1 instruction
  cache and delivers up to three instructions per cycle to the instruction
  decode unit. It supports dynamic and static branch prediction."*
- *"L1 instruction cache that is a 48KB 3-way set-associative cache with a
  64-byte cache line and optional dual-bit parity protection per 32 bits in
  the Data RAM and 36 bits in the Tag RAM."*
- §6.1: *"48KB 3-way set-associative instruction cache."*, *"Fixed line
  length of 64 bytes."*, *"Instruction cache that behaves as
  Physically-indexed and physically-tagged (PIPT)."*, *"Least Recently Used
  (LRU) cache replacement policy."*
- §6.1, the data side: *"32KB 2-way set-associative data cache."*, *"Fixed
  line length of 64 bytes."*, *"Data cache that is PIPT."*, *"LRU cache
  replacement policy."*, *"Hardware prefetcher that generates prefetches
  targeting both the L1 data cache and the L2 cache."*
- §6.5: *"The branch prediction hardware consists of: A Branch Target
  Buffer (BTB) to identify branches and provide targets for direct
  branches. … 2-level global history-based direction predictor. Indirect
  predictor to provide targets for indirect branches. Return stack. Static
  predictor."*
- §11: *"The processor PMU provides six counters."*
- Table 11-24, the event numbers this release will use: `0x01`
  L1I_CACHE_REFILL, `0x02` L1I_TLB_REFILL, `0x03` L1D_CACHE_REFILL, `0x04`
  L1D_CACHE, `0x08` INST_RETIRED, `0x10` BR_MIS_PRED, `0x11` CPU_CYCLES,
  `0x12` BR_PRED, `0x14` L1I_CACHE.
- PMCR_EL0's accessibility table gives **RW at EL1 (Non-secure)**, and
  MDCR_EL2's `TPM` bit: *"0 Has no effect on Performance Monitors accesses.
  This is the reset value."* So the six counters are usable from the
  kernel's own EL1 with no EL2 work, which is the level Aminds runs at
  (R0374).

### What S3 states — the alignment actually in force

`-O3 -mcpu=cortex-a72` on this toolchain:

| option | value in force |
|---|---|
| `-falign-functions=` | **16** |
| `-falign-loops=` | **8** |
| `-falign-jumps=` | **4** |
| `-falign-labels=` | (unset) |

This is the project's current, undeclared policy. It has never been chosen;
it is the backend's default. S4 gives the flags' meaning ("Align the start
of functions to the next power-of-two greater than or equal to n, skipping
up to m-1 bytes"; `-freorder-functions` "is implemented by using special
subsections `.text.hot` … and `.text.unlikely`").

### What S7 states — the project has built this instrument before, and broke it

This is the section attempt 1 lacked, and its absence caused that attempt's
blocking finding.

1. **The counters are 32 bits, and they wrap.** On 2026-09-04 the project
   ran a six-event PMU image and got numbers that looked plausible and were
   residues: *"The six event counters are unusable: they wrapped. ARMv8.0
   event counters are 32 bits (the cycle counter alone was set 64-bit with
   `PMCR_EL0.LC`) … the printed values are residues modulo 2³² —
   INST_RETIRED at 1.8 × 10⁹ against 1.4 × 10¹¹ cycles is the give-away"*
   (`research/RealTime_Fidelity_Recovery/attribution.md`, §7.4). It cost a
   research session.
2. **The repair exists and is committed.** Commit `77acada7` polls
   `PMOVSCLR_EL0` inside the run and accumulates a software high word per
   counter, printing each counter with its wrap count. Its reading is valid
   (§9.3: *"the wrap counts are printed — INST_RETIRED 17 wraps"*).
3. **This board's own capability read**, better evidence than the manual
   for what is implemented here: `PMCR_EL0.N = 6` and
   `PMCEID0_EL0 = 0x7FFF0F3F` — bits 0–5, 8–11 and 16–30. R0460's six
   events are `0x01`, `0x03`, `0x08`, `0x10`, `0x12` and `0x14`, that is
   **bits 1, 3, 8, 16, 18 and 20**, all of them set.
   *[Corrected 2026-09-12, Gate 2 attempt 2's N-2: revision 2 first listed
   revision 1's event set here — bits 1, 3, 8, 16, 17, 23 — which included
   the cycle event now read from `PMCCNTR_EL0` and the L2 event now
   dropped. The conclusion is unchanged; the list checked was the wrong
   one.]*
4. **This board's own counter magnitudes**, which bear directly on whether
   the sitting can attribute anything: on the model's own loop the project
   measured **IPC 2.16**, **branch misprediction 0.83 %**, **L1I refills
   245 in a whole run**, L1D refills 3,806, L2D refills 185
   (`attribution.md` §9.3). A workload that resident cannot lose 7 % to
   demand misses; whatever the layout does, it is unlikely to show up as a
   refill count. Gate 1 must design for that, not hope against it.
5. **`boot.S` already refuses the EL2 assumption**: *"make sure EL2 does
   not trap EL1's PMU register accesses — MDCR_EL2.TPMCR (bit 5) and TPM
   (bit 6). Their reset value is 0, but the firmware's leaving them so is a
   fact to establish, not assume, and a trap here would hang the profiling
   session with no output."* It clears them — but only under
   `#ifdef AM_ENGINE_PROFILE`, which the shipped kernel does not define.
6. **`src/hal/rpi4/am_pmu_rpi4.c`** is the existing HAL home for the
   `mrs`, with an **advancing probe** (`am_pmu_rpi4_enable` returns 0 if the
   counter does not move across a spin) that R0460 should keep rather than
   reinvent.
7. **The live register's row on this instrument**
   (`HISTORICAL_BOOT_MILESTONE_STATE.md`) still says "the repaired images
   unrun", which §9.3 shows is stale. R0460 inherits the instrument and
   disposes of the row.

### The derivation this rests on

48 KB / 3 ways / 64 B = **256 sets**, so the L1I set index is address bits
**[13:6]**: two instruction lines contend when their addresses differ by a
multiple of **16 KB**, and a set holds **three** of them.
The L1D is worse-placed for a large working set: 32 KB / 2 ways / 64 B =
**256 sets**, bits [13:6] again, but only **two** ways.

---

## 2. The static test of the simplest hypothesis — and its refutation

The plan's first candidate was I-cache aliasing among the hot functions. It
is testable on the host, before spending a target sitting, and it was
tested: `docs/evidence/icache_sets.py` counts how many distinct 64-byte
lines of the hot path fall in each of the 256 sets
(`docs/evidence/icache_sets_output.txt`; the ELFs' hashes and `nm` dumps
are in `docs/evidence/nm/`).

**The population is the frozen R0375 guest's own hot path**, which is what
every image in the sitting ran: `tests/execution/rulez.c`'s inner loop is
`subq.l #1,%0 ; bne 1b` (`:63-64`), executed about 28 million times, with
twenty `TRAP #15` print lines. So the handlers counted are
`handle_subq_l_dn` and `handle_bne`, with `am_machine_step`,
`am_chipset_tick`, `am_bus_cpu_cycle`, `am_bus_instruction_boundary`,
`am_memory_read16` and `am_memory_storage_read16`.
*[Corrected in revision 2, Gate 2 attempt 1's C-4: the first version
counted `handle_move_generic`, 5,560 B and a third of the population, which
this guest reaches only in its prints.]*

| image | R0375 | lines | sets touched | max lines/set | sets at 3 lines | sets over 3 ways |
|---|---|---|---|---|---|---|
| `r0459-rpo` (= `lay-v0`) | **3.410×** | 207 | 154 | 3 | 2 | **0** |
| `r0459-ks` | **3.212×** | 206 | 157 | 3 | 11 | **0** |
| `lay-v3-align64` | **3.190×** | 204 | 173 | 2 | 0 | **0** |

**What this refutes, stated to its exact bound** (attempt 1 stated it too
broadly, C-6): **no image over-subscribes a single set with the hot path's
own lines**, so first-order conflict *between these eight functions* cannot
be the mechanism — a set holds three lines and none holds four. Nor does
the distribution track speed: the slowest image of the three has the
*cleanest* distribution. It does not refute conflict against the rest of
the working set, and it says nothing about the branch predictor or the data
side.

**What that leaves**, none of it assumed — and, per S7.4, not all of it
comfortably measurable, which Gate 1 must face rather than assume away:
1. **The instruction side beyond these five functions** — the rest of the
   working set, and the L1I's own refill count (`0x01`, `0x14`).
2. **The branch predictor**, whose structures S1 names and whose sizes it
   does not give (`0x10` BR_MIS_PRED against `0x12` BR_PRED).
3. **The data side**, which the layout also moves: `g_machine` is
   1,320,176 B, `g_dispatch_index` 131,072 B and `k_opcode_table` 36,336 B,
   and the L1D is 32 KB **2-way** (`0x03`, `0x04`).
4. **The Kickstart image's own 262,144-byte `k_kickstart_rom`**, which
   displaces everything after it — the difference between the two images of
   the same source.
5. **A warning from S7.4, carried into Gate 1.** On this board, on the
   model's loop, the project has already measured 245 L1I refills in a whole
   run, 0.83 % branch misprediction and IPC 2.16. If R0375's guest behaves
   anywhere near that, **a 7 % loss cannot be paid for by demand misses**,
   and a rule that attributes the loss to whichever counter moves by the
   largest percentage would name a mechanism that cannot afford the bill.
   Gate 1's rule must require the attributed counter's movement to be large
   enough, in cycles, to account for the loss.

---

## 3. Family B — weighting

- **B-0. The project's own record outranks the manual for this board.**
  `PMCEID0_EL0 = 0x7FFF0F3F` read on this silicon (S7.3) is the convergent
  cross-check on Table 11-24's event numbers that Family B-i asks for, and
  it is stronger than the table for the question "is this event implemented
  here?". The instrument prints `PMCR_EL0.N` and `PMCEID0/1_EL0` at run
  time so the check is repeated on every reading rather than inherited.
- **B-6. The TRM is not the host group's ground truth, and where the two
  meet the Arm ARM wins** (added 2026-09-12 with the corpus correction
  above). The architectural facts this release leans on — the event
  counters' width, the overflow flag, the cycle counter's 64-bit overflow
  under `PMCR_EL0.LC`, `PMCR_EL0.N` reading back `MDCR_EL2.HPMN` — belong
  to the Arm ARM (DDI 0487), which §4.3.1 names and which this record has
  **not** consulted. They are discharged as follows, and the residue is
  stated rather than hidden:
  - **the counters' width and the overflow register**: the TRM's own PMU
    register summary gives `PMEVCNTRn_EL0` and `PMOVSCLR_EL0` as 32-bit on
    this implementation, which is what matters here, and the project has
    **measured** these counters wrapping on this board (S7.1). Two
    independent sources, one of them the silicon;
  - **`PMCR_EL0.LC`**: the TRM states it exactly, and the excerpt is
    committed. It is an implementation's description of an architectural
    bit, and no contradiction with the architecture is known;
  - **`PMCR_EL0.N` reading back `HPMN`**: this is architectural and the
    record does **not** have it from a ground-truth source. It is therefore
    treated as an assumption to be discharged **on the board**: the
    instrument prints `PMCR_EL0.N`, and acceptance requires `n = 6`. If the
    architecture behaved otherwise, the printed value would say so.
  - **The residue, named:** a future release that needs an architectural
    PMU fact should fetch DDI 0487 rather than lean further on the TRM.
- **B-1. Revision.** S2 (r0p1) was fetched first and its L1 text is the
  same, but the board's core is not necessarily r0p1. S1 (r0p3) supersedes
  it, and every citation above is S1's. **What the project does not yet
  know is the board's own MIDR_EL1**: the release adds it to the instrument
  and prints it, rather than assuming the revision.
- **B-2. The toolchain outranks the manual** for what is in force: S4 says
  `-falign-functions` is "Enabled at levels -O2, -O3" without stating the
  AArch64 default, and S3 answers it exactly (16).
- **B-3. Measurement outranks both** for cost. `-falign-functions=64` is
  documented as an alignment control, not as a 7 % tax; the sitting is what
  makes it one, on this board, for this workload.
- **B-4. Secondary microarchitecture writing is not used.** A search turned
  up third-party analyses of the A72's front end. None is cited: where the
  TRM is silent (predictor sizes), this record stays silent too, and the
  counters decide.
- **B-5. The host is not the target.** Any host A/B of these builds would
  run on a different core; it can screen candidates, never choose one.

---

## 4. What Gate 1 must specify

1. **A PMU instrument** in the HAL, built on S7's prior art rather than
   beside it: the 64-bit `PMCCNTR_EL0` for cycles, the event counters
   overflow-counted through `PMOVSCLR_EL0`, every counter printed with its
   wrap count, `PMCR_EL0.N`, `PMCEID0/1_EL0`, `MIDR_EL1` and the advancing
   probe, and the `boot.S` clear of `MDCR_EL2.TPM`/`TPMCR` made
   unconditional because the instrument now ships. It is Platform Output
   measurement apparatus, and it is the release's durable deliverable as
   much as the policy is.
2. **A candidate set** of layout policies, each a build-level change with
   no effect on what the model computes:
   - today's default (16/8/4), as the control;
   - a larger function alignment (32) and the measured-bad 64, to bracket;
   - a larger loop alignment;
   - **pinning the hot path**: `-ffunction-sections` with an explicit,
     fixed order at the head of `.text`, so that unrelated code added
     later — R0459's music stage, say — cannot move the hot functions
     relative to each other. This is the candidate that addresses the
     failure the register row actually recorded, and no other candidate
     does.
3. **One sitting**, with the matrix sized so that every candidate is read
   once with the counters, plus a repeated control at each end.
4. **A pre-declared reading rule**, written before the sitting, that says
   which counter difference attributes the loss and what the policy becomes
   in each outcome — including the outcome where the counters attribute it
   to the data side, in which case the policy is about data placement and
   the alignment flags are a red herring.
5. **An acceptance clause that the model is untouched**: identical step and
   CCK counts in every image of the matrix.
