# R0460 — Gate 0 research: what the target's instruction side actually is, and what the toolchain actually does

**Model, as configured (§7.2; rule 14).** Opus 5, the orchestrating
session. No milestone override applies (the Machine Timing design phase
closed 2026-08-24).

**The question this release decides.** The reference target runs the same
model at speeds that differ by up to 6.9 % depending on the image alone
(`research/Target_Speed_Variance/reading.md`). What layout policy does the
project build with, and on what evidence?

**A note on the corpus.** The Authorized Technical Ground Truth (§4.3.1) is
the Amiga and 68000 documentation, and it has nothing to say here: this is
a question about the **host platform**, and its ground truth is ARM's own
documentation for the core, the toolchain's own statement of what it does,
and measurement on the board. The two-family discipline
(`docs/guides/GATE0_RESEARCH_PROTOCOL.md`) is applied to that corpus.

---

## 1. Family A — completeness: the corpus, and every node's disposition

**The corpus, enumerated before searching:**

| # | source | authority | how obtained |
|---|---|---|---|
| S1 | **Arm Cortex-A72 MPCore Processor Technical Reference Manual, r0p3**, ARM 100095_0003_06_en | **primary** for the core | fetched 2026-09-12, text extracted with `pdfminer` |
| S2 | The same TRM, **r0p1** (Arm documentation-service copy `5e7b6c28…`) | primary, wrong revision | fetched first; **superseded by S1**, see B-1 |
| S3 | **The toolchain itself**: `aarch64-none-elf-gcc 15.2.1 (Arm GNU Toolchain 15.2.Rel1)`, `-Q --help=optimizers -O3 -mcpu=cortex-a72` | **primary** for what is in force | run 2026-09-12 |
| S4 | **GCC 14.2 manual**, "Optimize Options" | secondary for the flags' meaning | fetched 2026-09-12 |
| S5 | **The project's own measurement**: the seven-boot sitting | **primary** for what it costs here | 2026-09-12 |
| S6 | **The built images themselves** (`nm` on the ELFs the sitting measured) | primary for where the code sits | 2026-09-12 |

**Searches run across S1's full text** (not by chapter, per A-i), with
`LC_ALL=C /bin/grep -a` (A-iv-bis), and every hit's disposition:

| search | hits | disposition |
|---|---|---|
| `L1 instruction cache`, `instruction cache is` | 8 | **used**: §6.1 and the fetch-unit list (below). The others are maintenance-operation and ECC-configuration mentions — consulted, irrelevant to placement |
| `BTB`, `branch predictor`, `Global History`, `loop buffer` | 10 | **used**: §6.5 and the fetch-unit list. "loop buffer" returns nothing: the A72 TRM describes no loop buffer, and this record does not assume one |
| `PMU events`, `L1I_CACHE_REFILL`, `BR_MIS_PRED` | 12 | **used**: Table 11-24, the event numbers below |
| `PMCR_EL0`, `PMUSERENR`, `MDCR_EL2`, `TPM` | 12 | **used**: the accessibility table and TPM's reset value |
| `six counters` | 1 | **used**: "The processor PMU provides six counters" |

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
(`docs/evidence/icache_sets_output.txt`).

| image | R0375 | lines | sets touched | max lines/set | sets over 3 ways |
|---|---|---|---|---|---|
| `r0459-rpo` (= `lay-v0`) | **3.410×** | 258 | 162 | **3** | 0 |
| `r0459-ks` | **3.212×** | 257 | 206 | 2 | 0 |
| `lay-v3-align64` | **3.190×** | 255 | 187 | 2 | 0 |

**The simplest form of the hypothesis is refuted, and it is refuted the
wrong way round:** no image has a single over-subscribed set, and the
**fastest** image has the **worst** distribution (twenty sets holding three
lines) while both slow ones hold at most two. Whatever costs 6–7 %, it is
not first-order conflict misses between these five functions.

**What that leaves**, none of it assumed and all of it measurable with the
six counters S1 documents:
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

---

## 3. Family B — weighting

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

1. **A PMU instrument** in the HAL: six counters, the events above, enabled
   at EL1, snapshotted around the frozen R0375 run, printed with MIDR_EL1
   and the throttle flags beside them. It is Platform Output measurement
   apparatus, and it is the release's durable deliverable as much as the
   policy is.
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
