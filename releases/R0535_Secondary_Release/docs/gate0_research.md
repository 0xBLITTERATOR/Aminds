# R0535 — Secondary Release, Gate 0: research record

**Model in force for this step: Opus (Opus 5.5, `claude-opus-5-5`)** — a recorded rule-14 deviation
from the Gate Model Policy (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rules 11, 13, 14): rule 13
keeps Gate 0 on Sonnet even in an escalated release; this Gate 0 ran on Opus by the orchestrator's
instruction, because R0533's Gate 0 (§4.3) classified R0535 as genuinely new architecture and new CPU
state (releasing cores, per-core stacks and vectors, a new boot path) and this Gate 0 is the research
that confirms or revises that classification (§8). Settings read, not assumed:
`.claude/settings.json` carries a `permissions` block only; `~/.claude/settings.json` carries
`"effortLevel": "high"` and no `model` or `fallbackModel` key. No fallback was observed.

**Date:** 2026-10-09. **Scope:** research only (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`). No
`src/`, `include/`, `tests/`, `tools/` change; no ADR text (Gate 1 drafts it); `reference/` untouched;
nothing committed, pushed or tagged; nothing run on the board. Third release of *SMP Substrate*
(`SMP_SUBSTRATE_MILESTONE_STATE.md`), after R0533 (the pins, the plan) and R0534 (the probe).

**Grades used on every claim.** **[read]** — the cited source, the cited line of this repository or
a recorded board capture carries the claim (verbatim where quoted); **[inferred]** — derived from
[read] facts by a stated step; **[hypothesis]** — rests on a hypothesis-grade source (the firmware
stub, ADR-0073 S3) or on nothing yet observed. Every quotation from an Arm or Broadcom document is
checked against a committed excerpt by `docs/sources/verify_quotes.sh`; every quotation of the stub
against a locally fetched copy by `docs/sources/verify_stub_fc0e73c_r0535.sh` and R0534's
`verify_stub_fragments_fc0e73c.sh` (the stub is cited, never copied).

**A mid-task input, applied (2026-10-09).** While this Gate 0 ran, the parallel stub-revision search
landed: the board's capture matches `raspberrypi/tools` **`fc0e73c13865450e95edd046200e42a6e52d8256`**
(`armstub8.S` sha256 `af6ed222…`, the `-DGIC=1 -DBCM2711=1` build) in all 15 windows
(`releases/R0534_Substrate_Probe/docs/stub_revision_search.md`), and **ADR-0073 Addendum A2**
(`05d0aaff`) moved the pin there. **This record cites the stub at `fc0e73c1` only**, with line
numbers of that revision (one line later than R0533's `439b6198` from `_start`'s `CPTR_EL3` write
on). The grade is unchanged: hypothesis-grade until a released core is observed (A2, "Caveats").

---

## 1. Sources and pins

| id | document | pin | grade | used for |
|---|---|---|---|---|
| **S1** | Cortex-A72 MPCore TRM | ARM 100095_0003_06_en, r0p3 (R0533 §1; silicon r0p3 by `midr=0x410FD083`, R0534 V2) | primary for the A72 (ADR-0073 S1) | SMPEN, reset of L1/TLB, coherence, WFE; excerpts already committed by R0533/R0534 |
| **S3** | firmware stub `armstubs/armstub8.S` | **`raspberrypi/tools` `fc0e73c1`**, sha256 `af6ed222708c9227591165a5c8cdcf0e4be252122b3bd065fcd42c15f7ee9bf8` (ADR-0073 A2) | **hypothesis-grade**; quoted, never copied | the park loop, the entry state of a released core |
| **S4** | BCM2711 ARM Peripherals | R0533's pin `d6e16ea0…` | primary, host platform | not needed beyond R0533/R0534 (no new citation) |
| **S5** | Arm ARM for A-profile, **DDI 0487 Issue M.d** | `/home/francesco/aminds-sources/ddi0487/…pdf`, sha256 `80d589a4645feba6bdb9d77edfaf04d4394d5d5444a4c41f97cf4fdd20eee3d5` (title page read by R0534 revision 2: "M.d", EAC) | primary, host platform (Manifest §4.3.1) | the event register, `SEV`/`WFE`, `DSB`, cache maintenance scope, mismatched attributes, MMU-off attributes, vectors, `CPACR_EL1`, `CPTR_EL2`, `HCR_EL2`, event streams, `ESR` |
| **S6** | board captures | `releases/R0534_Substrate_Probe/tests/target/01-probe.log` (core 0 at EL2, 2026-10-09) | validated observations (§4.3.1) | every core-0 value cited as "V…" (R0534 `docs/gate4_board_sitting.md` §3) |

S2a/S2b (GIC) are not used: the GIC is after the go (R0533 Q5, "dopo"). S7 (`config.txt` docs) is not
needed. Nothing outside ADR-0073's admitted list was opened.

**How S5 was read.** `pdfminer` under `python3 -I`, page by page, into a new scratch directory outside
the tree; the PDF never enters the repository. Ranges extracted: PDF pages 0–119 (contents),
195–214, 290–359 (B1.5, B2), 7195–11399 (D1 to D24, of which 7250–11399 were R0534 revision 2's own
extraction, reused). Short verbatim excerpts, each headed with section and printed page, are in
`docs/sources/ddi0487_md_*.txt` (15 files). The printed page is the PDF index + 1 (R0534's
convention, re-checked on every excerpt's footer).

---

## 2. What R0534 and the stub search settle, and what they leave

| fact | state | source |
|---|---|---|
| core 0 enters `boot.S` at EL2, `HCR_EL2` = 0, `SCTLR_EL2` = `0x30C50830` (MMU, D-cache, I-cache off) | **observed, core 0** | S6 V1, V4, V5 |
| `CPUECTLR_EL1` = `0x40` (SMPEN set, prefetch fields zero); `ACTLR_EL2` = 0; `CPUACTLR_EL1` = 0 (`WFE` is not a NOP) | **observed, core 0** | S6 V13, V7, V14 |
| `CPTR_EL2` = `0x33FF` (TFP 0); `CPACR_EL1` = 0 (FPEN `0b00`); both read at EL2 without a trap, so `CPTR_EL3.TCPAC` = 0 on core 0 | **observed, core 0** | S6 V6, V8; R-PROBE-TCPAC |
| spin words `0xD8`/`0xE0`/`0xE8`/`0xF0` all zero with cores 1–3 not released | **observed** | S6 V12 |
| the stub's source is `fc0e73c1` (bytes equal in 15 windows) | **[read] as to the bytes compared; [hypothesis] as to the code the secondaries run** | stub search; ADR-0073 A2 |
| every secondary runs `_start`'s EL3 configuration (CPTR_EL3 `0x33ff`, `SCR_EL3`, `ACTLR_EL3`, `CPUECTLR_EL1` = SMPEN, the GIC setup), drops to EL2h with D, A, I, F masked, then loops `wfe` / load `[spin_cpu0 + 8·n]` / `cbz` | **[hypothesis: S3]** — nothing about cores 1–3 has been observed | `armstub8.S:117-149, 152-162` |
| a released core branches to the word's value with `x0` = 0, `x1`–`x3` = 0, at EL2, no stack | **[hypothesis: S3]** | `armstub8.S:160-172` |

**Rule carried from R0534 §5 and A2 (applied throughout):** R0535 relies on the stub only for (i) the
spin-word addresses and (ii) "a non-zero word releases the core to that address at EL2". Both are
checked on the board by R0535's own sitting (§7.4), with a named failure signature. Every other stub
fact (SMPEN on cores 1–3, `CPTR_EL3`, `TCPAC`, `ACTLR_EL3`, `HCR_EL2`'s value, `SCR_EL3.HCE`) is
**read by the released core itself and reported**, never assumed.

---

## 3. Item 1 — the release mechanism

### 3.1 What the waiting core does [hypothesis: S3]

The secondary loops `secondary_spin: wfe` / `ldr x4, [x5, x6, lsl #3]` / `cbz x4, secondary_spin`,
with `x5` = `spin_cpu0` and `x6` = `MPIDR_EL1` & 3 (`armstub8.S:152-160`); the words are at `.org 0xd8`,
`0xe0`, `0xe8`, `0xf0` (`:176-193`), the stub linked at address 0 (R0533 §2.1, the Makefile's
`--section-start=.text=0`), so core *n* reads physical `0xD8 + 8·n`. It runs with `SCTLR_EL2` =
`0x30c50830` (`:141-142`), so **its MMU and caches are off**. The `eret` that brought it to EL2 has
already set its event register — "The Event Register for the PE executing the Exception return
instruction is set." (S5 D1.4, `ddi0487_md_exception_return_event.txt`) [read] — so its first `wfe`
falls through and it loads the word once before sleeping [inferred]; the loop shape tolerates that.

### 3.2 What its load sees [read + inferred]

With stage 1 disabled and `HCR_EL2.DC` = 0 (core 0's `HCR_EL2` is 0, V5; for cores 1–3 the stub never
writes it, `verify_stub_fc0e73c_r0535.sh` "absent as stated: HCR_EL2", so its value there is
unobserved), "For a data access, the Device-nGnRnE memory attribute." (S5 D8.2.12.1,
`ddi0487_md_d8_2_12_stage1_disabled.txt`) [read]. The waiting core's load therefore reads memory, not
any cache [inferred]. Core 0 runs with its MMU and D-cache on and maps the first gigabyte Normal
Write-Back Inner Shareable (`mmu.c:84-88, 108-111`) [read], so its store to `0xE0` lands in its own
cache. The two agents access one location with **mismatched attributes**, defined as "all accesses to
the location do not use a common definition of all of the following attributes" — memory type,
shareability, cacheability (S5 B2.11) [read]. B2.11's rule 1 prescribes the remedy, verbatim: "After
writing to a cacheable Location with the Write-Back attribute, software must clean the Location from
the caches, to make the write visible to external memory." [read]

### 3.3 The sequence on core 0 [read for each rule; the sequence inferred]

For core *n* ∈ {1, 2, 3}, one at a time:

1. **Pre-check:** clean-and-invalidate (`dc civac`) the 64-byte line holding `0xD8 + 8·n`, `dsb sy`,
   load the word; **refuse to release** if it is not zero (R0534 V12 saw all zero; non-zero would mean
   another agent wrote it) and report `spin!=0`.
2. **Write** the physical address of the secondary entry (`secondary_entry`, link-time, identity map
   so VA = PA, `mmu.c:10-14` [read]) with a 64-bit `str`.
3. **Clean to the PoC:** `dc cvac` on that address. For Normal Write-Back memory, VA-to-PoC
   maintenance affects "the caches of other PEs in the shareability domain described by the
   shareability attributes of the VA", and "for any affected PE, these instructions affect all data
   and unified caches to the PoC" (S5 D7.5.9.5, `ddi0487_md_d7_5_cache_maintenance_scope.txt`)
   [read]: the clean reaches DRAM through L1 and the shared L2 (LoC = 2, V9 [read]).
4. **`dsb sy`.** A DSB of reads and writes waits for "All cache maintenance instructions in program
   order before the DSB.", and "no instruction that appears in program order after the DSB
   instruction can alter any state of the system or perform any part of its functionality until the
   DSB completes" (S5 B2.6.9, `ddi0487_md_b2_6_9_dsb.txt`) [read]. `sy` rather than `ish` because the
   observer is a core whose access is Device (no shareability domain of its own to rely on)
   [inferred; the conservative choice, cost one barrier per core at boot].
5. **`sev`.** "SEV, Send Event: Causes an event to be signaled to all PEs in a multiprocessor system."
   and "When an event is signaled by an SEV instruction, the ordering of the event with respect to the
   completion of memory accesses by instructions before the SEV instruction is not guaranteed. Arm
   recommends that software includes a DSB instruction before any SEV instruction." (S5 D1.7.1.5,
   `ddi0487_md_d1_7_event_register_sev.txt`) [read] — hence step 4 precedes step 5.
6. **Wait for arrival** with a timeout (§3.5).

**Is the clean needed although the waiter will eventually re-load?** Yes [inferred]: without it the
value can stay in core 0's L1 indefinitely (Write-Back), and the waiter's Device load never looks in a
cache; the release would hang until a capacity eviction happened to write the line back — a
timing-dependent release, exactly the "No Magic" defect. **With the MMU off on core 0** (it is not:
the release runs after `mmu_enable`, `main.c:2800` [read]) the store would itself be Device and reach
memory; the design does not use that case.

**The other words of the same line.** The 64-byte line `0xC0`–`0xFF` holds all four spin words,
`stub_magic`/`stub_version` and `dtb_ptr32`/`kernel_entry32` (`armstub8.S:176-209`). Cleaning it
writes back core 0's view of the whole line. B2.11 warns that "Bytes written without the Write-Back
cacheable attribute within the same Write-Back granule as bytes written with the Write-Back
cacheable attribute might have their values reverted" [read]; that hazard needs a second, non-cacheable
**writer** in the line. After the firmware cleared `0xF0`–`0xF7` (`armstub8.S:191-193` [hypothesis];
observed zero, V12) the waiting cores only **read** it [hypothesis: S3, the loop has no store]; core 0
is the line's only writer. No hazard [inferred]. Releasing core 2 after core 1 rewrites core 1's
(already consumed) word with the same value [inferred].

**Why sequential.** One core at a time makes every failure attributable to one core and makes the
records' order deterministic; the cost is three short waits at boot (§3.5) [inferred].

### 3.4 What the stub hypothesis would look like if wrong, and how the board shows it

| assumption checked on the board | how a failure shows |
|---|---|
| H-A: core *n* waits on `0xD8 + 8·n` | **no arrival** within the timeout; the early record (§4.7) stays at step 0; core 0 prints `[SMP] core n: no arrival (timeout … ms) spin=0x… step=0` and continues |
| H-B: a non-zero word sends it to that address at EL2 | arrival with `el=` ≠ 2 is reported as read; arrival somewhere else is no arrival (as H-A) |
| H-C: it arrives with its MMU/caches off and DAIF masked | the core's first act records `SCTLR_EL2` and `DAIF`; a different value is reported as read, not failed |
| H-D: cores 1–3 were never started at `0x80000` | `boot.S`'s `park_loop` (`boot.S:30-32`) keeps such a core forever (it has no release path); it would show as no arrival on all three |

A wrong hypothesis is therefore a **reported non-arrival**, never a hang of core 0: core 0's wait is
bounded (§3.5) [inferred].

### 3.5 Arrival and timeout

- **The arrival flag** is a word the secondary writes **after it has joined coherency** (§4.5) with a
  store-release (`stlr`), in its own 64-byte "late" record line; core 0 polls it. The acquire/release
  pair orders the record's other fields before the flag ("The basic principle of both Load-Acquire and
  Load-AcquirePC instructions is to introduce order between:" "The memory access generated by the
  Load-Acquire or Load-AcquirePC instruction." and "The memory accesses appearing in program order
  after the Load-Acquire or Load-AcquirePC instruction", S5 B2.6.10, `ddi0487_md_b2_6_9_dsb.txt`)
  [read: the introduction; "The full definitions … are covered formally in the Ordering requirements
  defined by the formal concurrency model", which was not extracted — Gate 1 cites `LDAR`/`STLR` from
  that chapter or uses `dmb ish` explicitly].
- **Core 0 reads every record line with `dc civac` + `dsb sy` + load**, also after the secondary has
  joined, because the **early** line (§4.7) is written non-cacheably: B2.11 rule 1, "Before reading
  the Location with a cacheable attribute, software must invalidate, or clean and invalidate, the
  Location from the caches, to ensure that any value held in the caches reflects the last value made
  visible in external memory." [read]. Core 0 never writes a record line after `.bss` is cleared, so
  the race B2.11's Note describes ("different agents write simultaneously to bytes that are in the
  same Location") cannot occur [read + inferred].
- **Timeout: 10 ms per core**, by `CNTPCT_EL0` (54 MHz, V3b; readable at EL1, `boot.S:81-84`). The
  secondary path is a few hundred instructions fetched non-cacheably (§4.1) — of the order of 100 µs
  at most [inferred, unmeasured; the sitting prints the measured arrival time in counter ticks]; 10 ms
  is a 100× margin and bounds the boot cost of three absent cores to 30 ms [inferred]. Gate 1 fixes the
  number.
- **What failure looks like:** `[SMP] core n: no arrival …` with the early line's last `step` (§4.7),
  so a hang inside the secondary's path names the step it stopped at (R0534's marker technique,
  transposed to memory). The machine then runs as today; the run's SMP evidence is void for that core.

---

## 4. Item 2 — what each secondary does on entry

### 4.1 Entry state, and the rule "no C before the join"

The core arrives at EL2 with MMU, D-cache and I-cache off [hypothesis: S3 `:141-142`; observed on
core 0, V4], so **data accesses are Device-nGnRnE** and instruction fetches "the Normal memory
attribute … If SCTLR_ELx.I is 0, then the Non-cacheable and Outer Shareable attributes" (S5
D8.2.12.1) [read]. Two consequences:

- **No compiled C before the MMU join.** "For an unaligned access to any type of Device memory: … If
  the memory location cannot support unaligned accesses then an Alignment fault is generated." (S5
  B2.8.2, `ddi0487_md_b2_8_alignment_device.txt`) [read]; whether DRAM accessed as Device supports
  unaligned access is not stated by S4 [A-v: S4 is silent on it; it states the peripheral barrier
  advice of §1.3]; a C compiler for AArch64 assumes unaligned Normal access is permitted (`SCTLR.A` =
  0, B2.8.2.1.1: "An unaligned access is performed." [read]). Core 0 already runs C with the MMU off
  (`kernel_main` up to `mmu_enable`, and R0534's probe) and has not faulted — **by construction of that
  code, not by rule** [inferred]. The secondary path is therefore **assembly until its MMU and caches
  are on**, then C is allowed [inferred]. *(This also answers half of R-MEMCPY-UNALIGNED (b): the
  Device rule and the Normal `A` = 0 rule are now [read]; the row's (a) trigger has not fired and the
  row stays with *Components on Cores*.)*
- **No exclusives and no locks before the join** (R0533 §2.3 [read: S1 §6.4.5]); none are needed:
  every record word has one writer (§4.7).

The core's private L1 caches and TLBs are invalid after its reset — the architecture leaves this
IMPLEMENTATION DEFINED ("All caches reset to IMPLEMENTATION DEFINED states that might be UNKNOWN.",
"It is IMPLEMENTATION DEFINED whether a specific TLB invalidation routine is required", S5 D7.5.6,
D8.16.1, `ddi0487_md_reset_caches_tlbs.txt`) and S1 states it for the A72: "During a core reset, the
following memory arrays in the core are invalidated" — the L1 caches and TLBs among them (R0533
`a72_trm_r0p3_memory_arrays_reset.txt`) [read]. With its caches off since reset nothing has been
allocated [read: S1 §6.4.3, "no new cache lines are allocated to the L1 data cache and L2 cache
because of data requests from that processor"]. **So a secondary needs no set/way maintenance**, and
must never perform any (§4.5).

### 4.2 The stack (per core)

- **Size: 16 KiB per secondary**, the same as core 0's (`link.ld:92-94`: "16 KiB stack, core 0 only"),
  which carries the whole machine's call depth [read]. R0535's secondaries need far less (no C before
  the join; after it, one report function and the idle loop) [inferred]; 16 KiB is chosen so that the
  later milestone (*Components on Cores*) starts from the size already proven for a machine-running
  core, and is revisited there. 3 × 16 KiB = 48 KiB of the 1 GiB board [inferred].
- **Where:** a `.bss` array in the new substrate unit, each stack 64-byte aligned and its top 16-byte
  aligned (AAPCS64), e.g. `g_smp_stack[3][16384]`. `.bss` is cleared by core 0 at EL1 with the MMU off
  (`boot.S:131-138`), i.e. straight to memory (D8.2.12.1, data = Device-nGnRnE), **before** any release
  [read + inferred]. **No `link.ld` change is needed** (R0533 §3 said `link.ld` would gain substrate
  sections; this record revises that: a `.bss` array and an input-section alignment in the `.S` file
  suffice) [inferred]; `link.ld:93`'s comment becomes stale under the option and is annotated (comment
  only, no byte change).
- **Overflow:** no MMU guard exists (1 GiB/2 MiB blocks, `mmu.c:108-125`); a canary word at each
  stack's bottom, checked by core 0 when it reads the records, is proposed for Gate 1 [inferred].

### 4.3 Exception vectors and fault policy (a)

- **Why first:** with no vectors, `VBAR_EL1` holds whatever reset left — "On a Warm reset, this field
  resets to an architecturally UNKNOWN value." (S5 D24.2 VBAR_EL1, `ddi0487_md_d1_4_vectors_vbar.txt`)
  [read] — so a fault branches to an unknown address [inferred]. The stub writes no `VBAR_EL3`
  (`verify_stub_fc0e73c_r0535.sh`, "absent as stated: VBAR_EL3") [hypothesis: S3], so **a trap to
  EL3 cannot be caught by anything** and shows only as a hang, named by the early record's step
  [inferred].
- **Two tables per the architecture's layout:** `VBAR_EL2` for faults in the secondary's EL2 sequence,
  `VBAR_EL1` for everything after the drop. "Each exception category has an exception vector at a
  fixed offset from the vector base address." with offsets `0x000`–`0x780` in 16 slots (S5 D1.4) and
  "VBA, bits [63:11]" / "Bits [10:0] Reserved, RES0." [read] — each table 2 KiB-aligned, each entry
  `0x80` bytes [inferred from the offsets]. One table per EL is shared by all cores (code is read-only);
  the handler finds its core by `MPIDR_EL1` [inferred].
- **The handler (policy (a), Francesco's Q6 at R0533):** pure assembly, **no stack**: read
  `ESR_ELx`, `ELR_ELx`, `FAR_ELx`, `SPSR_ELx`, the vector offset and `CurrentEL`; store them to the
  core's fault slot; `dsb sy`; then `1: wfe; b 1b` with DAIF masked (halted) [inferred]. "EC, bits
  [31:26] Exception Class. Indicates the reason for the exception" (S5 D24.2 ESR_EL1,
  `ddi0487_md_esr_el1_ec.txt`) [read]; core 0 prints the raw words and decodes EC.
- **Which slot:** a fault taken with the core's data cache off (EL2, or EL1 before the join) writes
  the **early** line (non-cacheable); after the join it writes the **late** line (cacheable). The
  handler picks by `SCTLR_ELx.C` [inferred]; core 0 reads both (§3.5).
- **Interrupts stay masked** (D, A, I, F) on the secondaries, as on core 0 (`boot.S:109-111`): no GIC
  work before the go (R0533 Q5), and an SError pending under `PSTATE.A` = 1 is not taken [inferred].
  **Disclosed:** an asynchronous abort on a secondary is invisible in this release.
- **R-PROBE-ABORT** (a Device window that does not answer: abort or stall?) [owner: this Gate 0]:
  on a secondary at EL1, a synchronous External abort targets EL1 unless `SCR_EL3.EA` is 1 (R0534
  `ddi0487_md_external_abort_target_el.txt` [read]); the stub's `SCR_VAL` has no `EA` bit
  (`armstub8.S:59-66`, "absent as stated: SCR_EA") [hypothesis: S3] — so an abort is recorded by the
  EL1 vector, and a stall shows as a halted core with no fault record [inferred]. **Both outcomes are
  visible**; R0535 touches no new Device window, so the row's question is not exercised and the row
  is **closed as a design input** (the vectors cover it) [proposal].

### 4.4 The EL2 sequence (per core), against core 0's `boot.S`

Core 0's path (`boot.S:67-114`) [read]: `HCR_EL2 |= RW`; `CNTHCTL_EL2 |= EL1PCTEN|EL1PCEN`;
`CNTVOFF_EL2 = 0`; `MDCR_EL2 &= ~(TPM|TPMCR)` (ADR-0057 D2.5); `SCTLR_EL1 = 0x30D00800`;
`SPSR_EL2 = 0x3C5` (EL1h, DAIF masked); `ELR_EL2`; `eret`. **These are per-core registers** — each
core's copy must be written by that core [inferred; S5's register descriptions are per-PE].
The secondary's sequence, in order:

| # | step | value / rule | grade |
|---|---|---|---|
| 0 | derive `n` = `MPIDR_EL1` Aff0; if `n` ∉ {1,2,3} park; write early-line `step` | — | [inferred] |
| 1 | `VBAR_EL2` ← EL2 table; `isb` | §4.3 | [read] layout |
| 2 | **read and record** `CurrentEL`, `MIDR_EL1`, `MPIDR_EL1`, `SCTLR_EL2`, `HCR_EL2`, `ACTLR_EL2`, `CPUACTLR_EL1`, `CPUECTLR_EL1`, `CNTFRQ_EL0`, `x0` at entry, `DAIF` | the R0534 reads, per core; `CPUECTLR`/`CPUACTLR` reads untrapped at EL2 on core 0 (R-PROBE-TRAP) | [read: S6] for core 0 |
| 3 | **record `CPTR_EL2`, `CPACR_EL1`** (early-line step marks the read: a `TCPAC` trap to EL3 would hang here and be named) | `CPTR_EL3.TCPAC` traps EL2 accesses to both (R0534 `ddi0487_md_cptr_el3_tcpac.txt`); the stub writes `CPTR_EL3` = `0x33ff`, bit 31 clear | [read] rule; [hypothesis: S3] value on cores 1–3 |
| 4 | **SMPEN**: if `CPUECTLR_EL1` bit 6 is set, **write nothing**; if clear, write `value \| 0x40` (early-line step marks the write) | §4.6 | [read] rule |
| 5 | `HCR_EL2` ← **`RW` only** (`1 << 31`), written whole, not OR'd | §4.6 | [read] fields |
| 6 | `CNTHCTL_EL2` ← `EL1PCTEN \| EL1PCEN`, **EVNTEN clear**; `CNTVOFF_EL2` ← 0 | §4.8 | [read] |
| 7 | `MDCR_EL2` &= ~(TPM\|TPMCR) | ADR-0057 D2.5's clear, per core (for R0536/R0537's per-core counting) | [read] D2.5 |
| 8 | `CPTR_EL2` ← read value with **TFP (bit 10) cleared** | §4.6 | [read] |
| 9 | `SCTLR_EL1` ← `0x30D00800` (core 0's value) | `boot.S:103-107` | [read] |
| 10 | `VBAR_EL1` ← EL1 table; `SP_EL1` ← the core's stack top | §4.2, §4.3 | [inferred] |
| 11 | `SPSR_EL2` ← `0x3C5`; `ELR_EL2` ← `at_el1_secondary`; `eret` | as core 0 | [read] |

**Stay at EL2 instead?** Rejected: `kernel_main`, `mmu.c`'s tables (`TTBR0_EL1`, `TCR_EL1`) and every
later process run at EL1; an EL2-resident secondary would need its own `TTBR0_EL2` regime and break
"one translation regime, one set of tables" [inferred]. **Consistent with core 0** is the rule.

### 4.5 The MMU join (EL1), exact sequence

Core 0's values, never rebuilt (`build_tables` and the set/way loop in `mmu_enable`, `mmu.c:99-191`,
must never run on a secondary — R0533 §2.3):

1. `MAIR_EL1` ← `MAIR_VALUE`; `TCR_EL1` ← `TCR_VALUE`; `TTBR0_EL1` ← `&g_level1` (`mmu.c:26-27,
   59-60, 213`) — the constants moved into a header both `mmu.c` and the new `.S` include, so they
   have one definition (a host check pins `mmu.c`'s object unchanged) [inferred]; `isb`.
2. `tlbi vmalle1`; `ic iallu`; `dsb nsh`; `isb`. Local forms: "IC IALLU instructions apply only to the
   caches of the PE that performs the instruction, unless HCR_EL2.FB=1" (S5 D7.5.9.12) [read], and
   step 5 of §4.4 writes FB = 0, so nothing is broadcast to core 0 ("Force broadcast. Causes the
   following Non-shareable invalidate instructions to be broadcast within the Inner Shareable domain
   when executed from EL1", S5 HCR_EL2.FB, `ddi0487_md_hcr_el2_twe_dc_fb.txt`) [read]. "A DSB NSH is
   sufficient to ensure completion of TLB maintenance instructions or IC instructions that apply to a
   single PE." (S5 B2.6.9.1) [read]. (Belt and braces: the TRM already invalidated them at reset,
   §4.1; the cost is nil.)
3. `SCTLR_EL1` |= M \| C \| I; `isb` — as `mmu.c:216-219`.
4. **Coherent from here** for every Inner Shareable Write-Back page (S1 §6.4.2: "All memory requests
   for pages that are marked as Inner Shareable in the page tables and are Write-Back Cacheable,
   regardless of allocation policy, are coherent in all the caches that comprise the inner domain.")
   [read]; all RAM is mapped so (`mmu.c:84-88`) [read]. The tables themselves were written by core 0
   with its MMU off, i.e. to memory (D8.2.12.1, data = Device-nGnRnE) [read + inferred]; core 0's walks
   since then only allocate clean copies [inferred].

**Why no set/way, as a rule with a source:** "The DC set/way instructions apply only to the caches of
the PE that performs the instruction." (S5 D7.5.9.12); "An invalidate instruction invalidates only at
the level specified." (S5 D7.5.8.2.2); and "Arm strongly discourages the use of set/way instructions
to manage coherency in coherent systems. The expected use of the cache maintenance instructions that
operate by set/way is limited to the cache maintenance associated with the powerdown and powerup of
caches" (S5 D7.5.9.16.1, `ddi0487_md_d7_5_9_16_set_way_coherent_systems.txt`) [read]. A secondary's
`dc isw` at level 2 would discard core 0's dirty lines in the shared L2 [inferred]. **Corollary for
core 0:** its own boot-time set/way loop is valid only because no other PE holds cacheable lines then
— "The only way that these instructions can be used in this way is to first ensure that all PEs that
might cause speculative accesses to caches that need to be maintained are not capable of generating
speculative accesses. This can be achieved by ensuring that those PEs have no memory locations with a
Normal Cacheable attribute." (same excerpt) [read] — which is true while the secondaries sit in the
stub with their MMUs off [hypothesis: S3; core 0's half observed]. **So `mmu_enable` must finish
before the first release and never run again after it** [inferred] — a structural check (§7.1).

### 4.6 SMPEN, FP/SIMD and `HCR_EL2`: the three decisions

- **SMPEN — read, write only if clear, OR it in (never write `0x40`).** S1: "You must set CPUECTLR.SMPEN
  to 1 before the caches and MMU are enabled, or any instruction cache or TLB maintenance operations
  are performed." (R0533 `a72_trm_r0p3_mmu_enable_smpen.txt`) [read]. The stub writes `0x40` on every
  core before the split (`armstub8.S:130-132`) [hypothesis: S3; observed on core 0, V13]. EL2 may write
  it only with "Write access if ACTLR_EL3.CPUECTLR is 1." (note `ay`, R0533
  `a72_trm_r0p3_cpuectlr_smpen.txt`) [read]; `ACTLR_EL3` is unreadable from EL2 and the stub's value
  (`ACTLR_VAL` bit 1, `armstub8.S:68-69, 127-128`) is [hypothesis]; what an unpermitted write does is
  not stated in S1's text read [A-v: S1 states only the RW/RWay table and the notes]. Hence: **in the
  expected case no write is made at all** (bit already set, as on core 0), so the unknown trap
  behaviour is never exercised; if the bit is clear, OR-ing changes only SMPEN and leaves the prefetch
  fields as found (Q7, "misurare prima": R-SMP-PREFETCH is not decided by this release); a hang on that
  write is named by the early-line step [inferred]. **Writing `0x40` unconditionally** would also clear
  any prefetch distance a different firmware set — a silent performance decision; rejected.
  `ACTLR_EL2` = 0 (V7) means EL1 cannot write it, so this is an EL2-path step [read: S6 + S1 note `ax`].
- **FP/SIMD (R0533 Q3, "sì": enable on every core, keep `-mgeneral-regs-only`).** Two controls below
  EL3: `CPTR_EL2.TFP` — "This control does not cause execution of any instructions to be trapped." at
  `0b0`, and "On a Warm reset, this field resets to an architecturally UNKNOWN value." (S5,
  `ddi0487_md_cptr_el2_tfp.txt`) [read]; `CPACR_EL1.FPEN` — `0b11` "This control does not cause
  execution of any instructions to be trapped.", resets UNKNOWN, and traps "accesses to FPMR, FPCR,
  FPSR, and any of the SIMD and floating-point registers V0-V31" with "EC syndrome value 0x07" (S5,
  `ddi0487_md_cpacr_el1_fpen.txt`) [read]. The TRM gives reset values (`CPTR_EL2` `0x33FF`, FPEN
  `0b00`); the architecture says UNKNOWN; on core 0 they read `0x33FF` and `0` (V6, V8) [read]. **So
  each core writes both explicitly**: TFP cleared at EL2 (§4.4 step 8), FPEN = `0b11` at EL1 right
  after the drop, `isb`. **On-silicon proof per secondary:** after the write, `mrs xN, fpcr` — an FP
  register access FPEN and TFP both trap (the quotations above) — then record "fp=ok"; if `CPTR_EL3.TFP`
  were 1 the access would trap to EL3 and hang, named by the early step [inferred]. `mrs fpcr` is not
  an FP data instruction and passes `tools/check_rpi4_boot_image.sh`'s scan (`:104-106` matches
  `fmov|fadd|…`, `ldr/str q|d|s`, `dup v`) [read]; whose stated premise "CPACR_EL1 is never configured
  in this Release" (`:108`) becomes false and is restated by Gate 1 as "no FP/SIMD instruction while
  `-mgeneral-regs-only` stays" [inferred]. **Core 0** gets the same two writes (TFP at EL2 in
  `boot.S`, FPEN at EL1) — the Roadmap's "on every core" — inside the option (§7.5) [inferred].
- **`HCR_EL2` written whole on the secondaries.** Core 0 ORs `RW` into what it finds (`boot.S:73-75`)
  and found 0 (V5). On cores 1–3 the stub never writes it [hypothesis: S3] and the architecture resets
  fields like FB UNKNOWN ("On a Warm reset, this field resets to an architecturally UNKNOWN value.",
  `ddi0487_md_hcr_el2_twe_dc_fb.txt`) [read]. A stray `TWE` would trap the idle `wfe` to EL2 ("Traps EL0
  and EL1 execution of WFE instructions to EL2", same excerpt), a stray `DC` would make the EL1 MMU
  behave as off ("the PE behaves as if the value of the SCTLR_EL1.M field is 0") [read]. **The
  secondary records the value it found and writes `RW` alone** [inferred]; core 0's OR stays as
  ratified (its value is observed). Whether core 0 should also write it whole is a Gate 1 question,
  not needed now.

### 4.7 The per-core record (single writer per line)

Two 64-byte lines per core, each written by **one agent with one attribute for its whole life**
(B2.11's hazards then cannot arise) [inferred]:

- **early line** (written by the secondary with its data cache off; never accessed cacheably by it):
  `step` (last step begun), the EL2 reads of §4.4 step 2–3, and the early fault slot;
- **late line** (written by the secondary after the join, cacheably): `state` (`JOINED`, `IDLE`,
  `FAULT`), `fpcr ok`, `CPACR_EL1` and `SCTLR_EL1` as written, arrival `CNTPCT`, the `wfe` wake
  counter (§4.8), the late fault slot; the `state` word last, by store-release.

Core 0 reads both lines with `dc civac` + `dsb sy` + load (§3.5) and **never writes them** after the
`.bss` clear. 4 × 128 bytes [inferred].

### 4.8 The idle loop

`1: wfe; add wakes, wakes, 1; str …; b 1b` — no machine work in R0535 (milestone objective). The
loop must tolerate spurious wake-ups: "Software using the Wait for Event mechanism must tolerate
spurious wakeup events, including multiple wakeup events." and the PE "is permitted to treat WFE as a
NOP" (S5 D1.7.1.2) [read]; on this core `CPUACTLR_EL1` bit 7 ("Execute WFE instruction as a NOP") is 0
on core 0 (V14) and is read per core (§4.4 step 2) [read]. Known wake sources: the `SEV`s core 0 sends
to release later cores (core 1 sees two, core 2 one) [inferred]; the generic-timer event streams,
whose enables reset UNKNOWN ("EVNTEN … Enables the event stream. … On a Warm reset, this field resets
to an architecturally UNKNOWN value.", CNTKCTL_EL1 and CNTHCTL_EL2, `ddi0487_md_event_stream_enables.txt`)
[read] — so the secondary **clears both EVNTEN bits** (§4.4 step 6, and `CNTKCTL_EL1` at EL1)
[inferred]. In `WFE` the A72 gates the core's clocks and wakes them only briefly for "An L2 snoop
request that must be serviced by the core L1 data cache" or maintenance (R0533
`a72_trm_r0p3_wfe_sev.txt`) [read]: an idle secondary generates **no memory traffic of its own**
[inferred]. The wake counter makes "idle" an observation (§7.6).

---

## 5. Item 3 — what breaks on core 0's side

| shared thing | today | with secondaries released | rule |
|---|---|---|---|
| **UART** (`uart0.c:114-118`: one ring, plain `head`/`tail`) [read] | core 0 only | a print from a secondary corrupts the ring | **secondaries never call `uart0_*`**; they write their records; core 0 prints (§5.1). A structural check on the secondary's call graph (§7.1) |
| **PMU bookkeeping** (`am_pmu_rpi4.c:48-50` globals `g_wraps`, `g_cycle_flag`, `g_begun`) [read] | core 0's | registers are per core (R0533 §3); the globals are not | secondaries never call `am_pmu_rpi4_*`; `MDCR_EL2` is cleared per core (§4.4 step 7) only so R0536/R0537 can count per core later |
| **`.bss` zeroing order** (`boot.S:131-138`, core 0 at EL1, MMU off) [read] | once | the stacks and records live in `.bss` | **release only after `mmu_enable` returns** (`main.c:2800`), long after the clear; secondaries never clear `.bss` and never enter `_start`'s `at_el1` [inferred] |
| **`mmu_enable`** (tables + set/way on L2) [read] | once | a second run would rewrite live tables and set/way the shared L2 | **never after the first release**; secondaries never call it (§4.5) |
| **shared L2 (1 MiB, 16-way, V10) vs the 1,486,032-byte machine** (`main.c:220`) [read] | core 0 alone | an idle secondary touches its code (a few hundred instructions), 128 B of record and a few hundred bytes of stack at boot, then nothing | footprint of the order of a few KiB, once, and evictable [inferred]; contention `C` with working secondaries is R0536's measurement, not this release's |
| **`main.c`'s machine-bound globals** (R0533 §3) | core 0's | untouched by secondaries | the substrate lives in new files with no `aminds/` header (R0533 §3's rule), checked |
| **status line** (`guest.c:1105-1235`, `ks_on_status` in `main.c:1997`) [read] | core 0 | Q6's WARNING on every line when a secondary faulted | the WARNING is printed by `ks_on_status` (`main.c`) — **this edits `main.c`'s status-line code, so R-PLAIN-WERROR's trigger fires**: R0535 adds its one-line guard (`vs_status` unused without the ROM, `main.c:1195`) |

### 5.1 What core 0 prints

At boot, after the releases (only in images with the option ON, §7.5): one `[SMP]` line per core with
`arrived`/`no arrival`, the arrival time, the recorded EL2 values, `smpen=`, `fpen=`, `fp=ok`,
`join=ok`, and the stub-hypothesis verdict per core. On every Kickstart status line: a short field
` smp=<n arrived>/3 wk=<w1>/<w2>/<w3>`, and, if any secondary faulted, ` WARNING smp: core n fault
esr=… elr=… far=… el=… benchmark=void` on every line from then on (R0533 Q6 (a)) [proposal; Q3 below].

---

## 6. Item 4 — the probe fragment's lifecycle (R-PROBE-FRAGMENT)

The fragment (`boot.S:46-65`, under `AMINDS_SUBSTRATE_PROBE`, OFF) reads core 0's EL2 state, the
spin words, the stub digests and the GIC identity [read]. Options:

| option | for | against |
|---|---|---|
| **delete** | one less conditional path in `boot.S`; ADR-0008's annotation says it is "not a precedent" | it is the **instrument R-PROBE-FWREV's retained trigger needs** (a changed `start4.elf`, a changed `config.txt`: re-probe and re-compare the 15 digests, the only way to re-identify the stub without a closed byte); deleting it forces a new release to rebuild it the first time the firmware changes |
| **keep OFF, unchanged** | zero change (§6.5); its checks (`tests/check_substrate_probe.sh`, ctest `substrate_probe_check`, R6/R6b) keep passing as long as R0535's own `boot.S` additions are inside their own `#ifdef` (R6 compares `boot.S` preprocessed with the probe macro undefined against `releases/R0534_Substrate_Probe/tests/host/boot_S_baseline.pp`) [read: `tests/check_substrate_probe.sh:38, 258-261`] | carries a second EL2 C path in the tree; its R6 baseline must be re-cut if `boot.S` changes outside an `#ifdef` (option (B) of §7.5) |
| **fold** into R0535's per-core report | core 0 would report the same EL2 values as cores 1–3 | duplicates the probe's GIC/digest reads into an image that ships after the go, or splits the probe in two; the per-core report already covers what R0535 needs for cores 1–3 |

**Recommendation: keep OFF, unchanged** [proposal], with a deletion trigger: the closure audit of
*SMP Substrate*, or the first release whose `boot.S` change would require editing the fragment. R0535's
Gate 2 records the decision (the row's owner). The probe and the SMP option may be ON together (the
probe clears `.bss` again at EL2; `at_el1` clears it once more; nothing conflicts) [inferred].

---

## 7. Item 5 — verification

### 7.1 Host checks (structural, on source and object)

The R0524/R0534 pattern (a check script, rule-numbered, each rule with a mutant that must fail it).
The substrate unit is compiled `-fno-lto` so its object can be checked (R0534 Decision 8's lesson)
[read]. Proposed rules:

1. **No machine headers:** the new files (`smp_rpi4.c/.h`, `smp_entry.S`) include no `aminds/` header.
2. **The release sequence** in the object: `str` of the entry address → `dc cvac` → `dsb sy` → `sev`,
   in that order, once per core; no `sev` without a preceding `dsb sy`.
3. **The read protocol:** every load of a record line is preceded by `dc civac` + `dsb sy`.
4. **Secondaries cannot reach** `mmu_enable`, `build_tables`, `dcache_clean_invalidate_all`,
   `uart0_*`, `am_pmu_rpi4_*`, `kernel_main` (call-graph from `secondary_entry` in the disassembly).
5. **No set/way instruction** (`dc isw|csw|cisw`) anywhere but `mmu.c`'s loop.
6. **Vectors:** both tables at addresses with bits [10:0] zero; 16 entries; each handler stays inside
   its `0x80` slot; the handler stores ESR/ELR/FAR and ends in a `wfe` loop; no `sp` use.
7. **`mmu_enable` precedes the first release** in `kernel_main` (source order + a run-time assertion
   flag, unit-tested).
8. **One definition of `MAIR_VALUE`/`TCR_VALUE`**; `mmu.c`'s object byte-identical to HEAD's.
9. **Pre-join is assembly:** no `bl` to a C symbol in `secondary_entry` before the `msr sctlr_el1`
   that sets M|C|I.
10. **FP:** `msr cpacr_el1` with bits [21:20] = `11` on every core's path; `CPTR_EL2` bit 10 cleared;
    the FP/SIMD scan of `check_rpi4_boot_image.sh` still passes.
11. **OFF identity:** with the option OFF the shipped images are byte-identical to the base (R0534's
    `offbuild_identity.sh` method, new baselines in R0535's own `tests/`), and R0534's R6 still passes.
12. **Single writer:** no store to a record line in core 0's code after the `.bss` clear.

**Unit tests (host, with seams, R0534's T1–T12 pattern):** the release/poll/timeout state machine
(fake memory, fake counter: arrival, timeout, non-zero pre-check, ordering of the seams' calls); the
record decoder and the boot/status-line formatter (every state, every fault slot, EC decode); the
WARNING latching on every line after a fault.

**Mutants (each must be killed):** drop `dc cvac`; drop `dsb sy`; swap `dsb`/`sev`; drop `sev`; drop
the pre-read `civac`; call `mmu_enable` from the secondary path; a `uart0_puts` in the secondary; a
`bl` to C before the join; vector table misaligned by `0x80`; FPEN written `0b01`; TFP left set;
infinite timeout; release before `mmu_enable`; SMPEN written as `0x40` unconditionally; `HCR_EL2`
OR'd instead of written; `.bss` cleared by a secondary.

Plus the existing: `check_rpi4_boot_image.sh` on every image, host `verify`, `check_reference_frozen.sh`,
the Oracle at ε = 0 on the acceptance set (nothing the machine computes changes; the proof is the
unchanged machine object and the OFF identity) [inferred].

### 7.2 Is fault injection safe and worth it?

**Yes, in a separate sitting-only image** (a second option, OFF, refused with the hash image as R0534
refused the probe) [proposal, Q4]:

- **Core 2, EL1 data abort:** after arriving, load from a virtual address outside every valid
  descriptor (e.g. `0x10_0000_0000`, level-1 index 64, invalid: `mmu.c:103-111`) → a translation
  fault taken at EL1 → expected `ESR_EL1.EC` = `0b100101` (Data Abort taken without a change of EL;
  the value-to-meaning pairing is read from the extractor's table layout, [inferred],
  `ddi0487_md_esr_el1_ec.txt`), `FAR_EL1` = that address, `ELR_EL1` inside the test function.
- **Core 3, `hvc #0` at EL1:** with `SCR_EL3.HCE` = 1 (`SCR_VAL` includes `SCR_HCE`, `armstub8.S:60,
  65-66` [hypothesis: S3]) it is taken to EL2 and exercises the **EL2 vector table** on silicon; if HCE
  is 0 it is UNDEFINED at EL1 and the EL1 table records it instead [inferred]. Either outcome is a
  reading (it also observes HCE, otherwise unreadable from EL2).
- **Core 1 stays healthy** (idle), so one boot shows both policies: a healthy idle core and two
  recorded faults, the machine continuing with WARNING lines.

Safe: the faults are synchronous, precise, on secondaries that do no machine work, and handled by a
halt; core 0 is untouched [inferred]. Worth it: without it, the vectors and the WARNING path are
host-tested only, and R0533 Q6's policy would ship unexercised on silicon. Not tested: a fault before
the join (it needs a deliberate hang in the pre-join path; the step marker covers diagnosis) and an
EL3 trap (no EL3 vector exists; it can only hang).

### 7.3 The board sitting (Francesco's hands; three boots, about 15 minutes)

Card as for R0534 (no `armstub*.bin`, `start4.elf` 2026-06-18, the repository's `config.txt`; a
changed firmware is said before the sitting). All three are Kickstart bench images of one tree (the
`pmu:` field exists only on Kickstart images, ADR-0057 D6.0 as amended by ADR-0072 A2):

| boot | image | what it shows |
|---|---|---|
| 1 | **K-OFF** (option OFF; byte-identical to HEAD's `r0532-bench`-equivalent build of this tree) | the control: `ratio` and `pmu:` per window on the Kickstart hand screen, 3 min |
| 2 | **K-SMP** (option ON) | the `[SMP]` lines (arrival, EL, MIDR/MPIDR, SCTLR_EL2, HCR_EL2, ACTLR_EL2, CPUACTLR, CPUECTLR/SMPEN, CPTR_EL2, CPACR before/after, `fp=ok`, `join=ok`, arrival ticks, x0 at entry); then the hand screen 3 min with ` smp=3/3 wk=…` and `pmu:` per window |
| 3 | **K-SMP-FAULT** (option ON + fault test) | as 2 for core 1; cores 2 and 3 report their faults; ` WARNING smp: …` on every status line; the machine keeps running |

Captures with the usual `stty … | tee logs/r0535_P<n>.log`; a grammar check before commit (R0534 A9).

### 7.4 The pass rule

- **P1 (release):** in boot 2, each of cores 1–3 prints `arrived` within the timeout, `el=2`,
  `midr=0x410FD083`, `mpidr` Aff0 = its number, then `join=ok`, `fpen=3`, `fp=ok`. This **confirms on
  silicon** H-A and H-B (ADR-0073's register row "Park-and-release protocol confirmed on silicon" →
  validated observation) [the purpose of R0535's sitting].
- **P2 (state, recorded not judged):** `CPUECTLR` (SMPEN set or set by the conditional write),
  `CPTR_EL2`, `CPACR` before, `HCR_EL2`, `SCTLR_EL2`, `ACTLR_EL2`, `CPUACTLR` — each graded against
  the stub hypothesis (A/B/C as R0534 did); a value unlike core 0's is a finding, not a fail.
- **P3 (no stray fault):** boots 1–2 print no `WARNING smp`.
- **P4 (fault policy):** boot 3 shows core 2's record with EC `0x25`, `FAR` = the test address; core 3's
  with EC `0x16` at EL2 or EC `0x00` at EL1 (either is a pass, recorded as the HCE observation); the
  WARNING on every status line after them; status lines continue (the machine ran).
- **P5 (idle):** in boot 2, each core's `wk` stops changing after boot (only the release `SEV`s
  counted) [expected]; a growing count is a **finding** (spurious wakes are permitted by S5), recorded
  and attributed, not a fail.
- **P6 (core 0 unaffected):** boots 1 and 2 reach the Kickstart stage and print at least 30 status
  windows each, no `pmu=void`. The benchmark comparison (§7.6) is **recorded, not a pass condition**.
- **P7:** each capture passes its grammar check.

**A failure of P1** (no arrival) stops the release at Gate 4 with the step markers and the spin-word
read-back as its diagnosis; nothing else in the image is affected (core 0 continues).

### 7.5 Byte identity: does R0535 ship in every image, or behind an option?

| option | what ships | for | against |
|---|---|---|---|
| **(A) OFF-default option `AMINDS_SMP` until the go/no-go** | nothing: shipped images byte-identical to the base; the sitting and R0536–R0538's research images are ON | R0534's precedent (Q1 there: identity by hash + the release's own sitting); on a **no-go** "the track stops here" (Roadmap :306) and the shipped images never carried a substrate with no consumer (§7.2 No Magic: "machinery without a case", `mmu.c:13-14`); the layout lottery (≈ 6.3 %, R0460) is larger than any effect idle cores can have, so a shipped-image benchmark of this change could not show anything | the milestone's sentence "every step passes … a board benchmark before it ships" is then satisfied by deferral (the release that flips the default carries the benchmark); FP stays off in shipped images until then |
| **(B) ship in every image** | released idle cores, vectors and FP enable in every image | the Roadmap's wording read literally; the substrate is exercised on every sitting | every image's layout moves (lottery), R0534's R6 baseline must be re-cut, the benchmark compares across images and can only bound the effect at ±6 %; on a no-go, a removal release |
| **(C) split** | core 0's FP enable (and vectors) in every image; the release behind the option | FP "on every core" for core 0 at least | half a substrate, no consumer either; still moves every layout |

**Recommendation: (A)** [proposal, Q1]. It reads the milestone sentence as R0534's Q1 did: a step
that ships nothing ships no risk; the benchmark obligation moves to the release that turns
`AMINDS_SMP` ON by default (after a go, *Components on Cores*' first release or R0539), which must then
show the cost in-image. R0533 Q3 ("FP enabled on every core in R0535") is honoured in every ON image;
whether that satisfies his "sì" is asked (Q1).

### 7.6 The impact on `ratio` — how to show it with the PMU line

- **Mechanism [inferred]:** an idle secondary in `WFE` is clock-gated (S1, §4.8), issues no loads or
  stores, holds no line core 0 uses (its record lines are read by core 0 once per 5 s window), and
  sends no maintenance (FB = 0, local TLBI/IC once at boot). So core 0's `cyc`, `inst`, `l1d` per window
  should not move beyond run-to-run spread.
- **What can be shown in R0535:** boot 1 (K-OFF) against boot 2 (K-SMP), same tree, same workload (the
  hand screen is steady): per-window `ratio`, `inst`, `cyc`, `ipc_x100`, `brmis`, `l1d` (the ` pmu:`
  field, ADR-0072 A2). Equal `inst` per window (same machine work) with `cyc` differences attributed by
  `brmis` (layout) per R0532 A2's P3 rule is the expected reading; `l1d` per kilo-instruction unchanged
  says no data-side interference; `wk` flat says the secondaries slept. **This bounds, it does not
  prove**: the two images differ in layout.
- **The rigorous in-image measurement belongs to R0536** (R0533 §2.7 step 3: the handshake switched
  off/on at run time inside one image, "never across images"); its "off" state *is* this release's
  idle cores. R0535 does not build a run-time switch of its own (§6.5) [proposal].

---

## 8. Item 6 — the ADR, and the model

### 8.1 ADR-0074 (proposed title): "Secondary-core release and the per-core substrate on the Pi 4"

Gate 1 drafts it; blind Gate 2; Francesco's ratification before code (§6.3; the milestone's standing
sentence, `SMP_SUBSTRATE_MILESTONE_STATE.md:84-86`). **Decisions it must make:**

- **D1 Shipping:** the option, its default (§7.5), its refusals (with the hash image), and the rule
  for flipping it.
- **D2 Release protocol:** spin table at `0xD8 + 8·n` (hypothesis-grade, confirmed by R0535's
  sitting), pre-check, write, `dc cvac`, `dsb sy`, `sev`, sequential, 10 ms timeout, failure report.
- **D3 Secondary EL2 sequence** (§4.4), its order and why each register is written by its own core;
  `HCR_EL2` written whole; EVNTEN cleared; MDCR per core (extending ADR-0057 D2.5 to every core).
- **D4 MMU join** (§4.5): core 0's tables, no rebuild, no set/way, local TLBI/IC, the shared
  constants; `mmu_enable` before the first release and never after.
- **D5 FP/SIMD:** TFP and FPEN per core, the `fpcr` proof, `-mgeneral-regs-only` kept, the boot-image
  check's premise restated.
- **D6 Vectors and fault policy (a):** EL2 and EL1 tables, stackless handlers, two fault slots, the
  halt, core 0's WARNING, benchmark void; interrupts masked; asynchronous aborts disclosed; core 0's
  own vectors (Q2).
- **D7 Per-core memory:** stacks (16 KiB, `.bss`, canary), records (early/late lines, single writer,
  `civac` reads), no `link.ld` change.
- **D8 Idle:** `wfe` loop, wake counter, no machine work, no printing by secondaries.
- **D9 Placement:** new files in `src/hal/rpi4/` with no `aminds/` header; `main.c` gains one call and
  the status-line field (R-PLAIN-WERROR's guard rides along).
- **D10 Console output** (a Platform Output convention, ADR-0057 D6.0's class): the `[SMP]` boot
  lines and the status-line field, in ON images only (Q3).
- **D11 The probe fragment** (R-PROBE-FRAGMENT, §6).
- **D12 Verification obligations** (§7) and the sitting's pass rule.

**What it amends or annotates:**

- **ADR-0008** (the bootstrap and HAL boundary): a new boot path — secondaries entering at their own
  entry, per-core EL2/EL1 configuration, vectors — falls under Manifest §28.3's "an architectural decision modifies existing boundaries" [read]; annotated in place in "Future Implications", as R0534
  did. **R-0008-D25:** the same Gate 1 adds the missing annotation ADR-0057 promised ("ADR-0008 is
  annotated in place at Gate 3", `docs/adr/0057-image-layout-policy.md:156-157`) citing D2.5's text,
  since R0535 extends exactly that clear (`MDCR_EL2`) to every core.
- **ADR-0057 D2.5** (the `MDCR_EL2` clear "in every build"): extended to every core's EL2 path in ON
  images; under option (A) **`boot.S`'s common path does not change** in OFF images (all additions
  inside `#ifdef AMINDS_SMP`); under (B) it does, and D2.5 is amended rather than annotated.
- **ADR-0057 D6.0** (what images print): the ON images' `[SMP]` lines and status field are D6.0-class
  output; under (A) no shipped image prints them.
- **ADR-0073's register:** "Park-and-release protocol confirmed on silicon" closes at R0535's Gate 4 if
  P1 holds.

### 8.2 The model (Gate Model Policy rules 10–14), confirmed once

**Genuinely new architecture and new CPU state: yes** — a new boot path, per-core exception vectors,
a coherency join performed by other cores, CPU state written on cores that have never run project
code. R0533 §4.3's classification stands. **Gate 1: Sonnet** (rule 13: "Gates 0, 1, and 5 stay on
Sonnet even in an escalated release"); **Gates 2, 3 and 4: Opus** (rule 13); **Gate 5: Sonnet**;
**Fable** only for one finding of the rule-13 second bullet (e.g. if the board shows a release that
depends on ordering this record did not foresee). This Gate 0 on Opus is the deviation recorded at the
top, not a precedent. Not a batch member (rule 3).

---

## 9. Item 7 — Questions for Francesco, and his hands

**Q1 — Does R0535 ship in every image, or behind an option until the go/no-go?** (§7.5.) Options:
(A) an OFF-default option `AMINDS_SMP`: shipped images stay byte-identical; the sitting and the
measurement releases R0536–R0538 use ON images; the release that turns it on by default (after a go)
carries the shipped-image benchmark; FP/SIMD is enabled on every core in ON images; (B) ship the
release, vectors and FP enable in every image now; (C) ship core 0's FP enable (and vectors) now, the
release behind the option. **Recommendation: (A)** — on a no-go the track stops and the shipped images
should never have carried idle cores with no consumer; and a benchmark across images cannot see an
effect smaller than the ≈ 6 % layout lottery, while R0536 measures the cost inside one image. It reads
your R0533 Q3 "sì" (FP on every core in R0535) as "in every R0535 image that releases cores" — say if
you meant every shipped image.

**Q2 — Exception vectors on core 0 too?** The Roadmap asks for "per-core stacks and `VBAR_EL1` vector
tables with disclosed fault handling". Core 0 has none today: a fault on core 0 is a silent hang. With a vector, core 0 would print
one `FATAL` line (ESR, ELR, FAR) synchronously and halt the board — new console output only when the
board would otherwise hang. **Recommendation: yes, in ON images**, because the Roadmap names every core
and a named fault is better than a silent one; the board still stops, as Q6 (b) said for core 0's case.

**Q3 — What ON images print.** At boot one `[SMP]` line per core (arrival, EL, the registers read,
SMPEN, FP, join); on every Kickstart status line a short ` smp=3/3 wk=a/b/c` field; and, after a
secondary's fault, ` WARNING smp: core n fault esr=… elr=… far=… benchmark=void` on every line (your
Q6 (a)). **Recommendation: yes** — ON images are measurement images until the go; your "riduci al
minimo le evidenze di boot" is respected by printing nothing in shipped images (Q1 (A)).

**Q4 — A deliberate fault test in the sitting?** A third image in which core 2 makes a bad memory
access and core 3 executes a hypervisor call, both after arriving, while core 1 stays idle and the
machine runs. **Recommendation: yes** — it is safe (only the secondaries, which do no machine work,
halt), and it is the only way to see the fault policy and the EL2 vector table work on silicon rather
than in host tests; it also tells us a firmware setting (`SCR_EL3.HCE`) no register read can.

**Q5 — The probe fragment (R-PROBE-FRAGMENT).** **Recommendation: keep it OFF and unchanged** — it is
the instrument we need if the firmware on the card ever changes (re-probe, re-compare the 15 digests);
deleting it now saves nothing in any image. Deletion trigger: the milestone's closure, or the first
release that would have to edit it.

**Q6 — SMPEN on cores 1–3.** If a released core finds SMPEN already set (as core 0 does), R0535 writes
nothing; if it finds it clear, it sets that one bit and leaves the prefetch fields as found.
**Recommendation: yes** — writing the stub's whole value (`0x40`) would also zero the prefetch
distances your Q7 ("misurare prima") left undecided; setting only the bit decides nothing else.

**Hands (Francesco alone):** the R0535 sitting of §7.3 (three boots, about 15 minutes, after Gates 1–3);
before it, confirm the card's firmware is unchanged (`start4.elf` date). Nothing else is needed: no
download, no click-through (S5 is already on disk).

---

## 10. Register — rows this Gate 0 reads, closes or proposes

| row | disposition here |
|---|---|
| **R-SMP-DDI0487** | **answered for R0535's rules** (event register, `SEV`/`WFE`, `DSB`, PoC maintenance scope, set/way, mismatched attributes, MMU-off attributes, vectors, `VBAR`, `CPACR`/`CPTR_EL2`/`HCR_EL2`/event-stream fields, `ESR.EC`), 15 excerpts; **left open** for R0536's ordering rules (the formal concurrency model was not extracted) — proposed: owner R0536's Gate 0 |
| **R-SMP-STUB** | the stub's park loop and entry are cited at `fc0e73c1` (A2); the confirmation on silicon is R0535's sitting (P1); proposed to close at Gate 4 if P1 holds |
| **R-PROBE-TRAP** | reads settled on core 0; **writes**: R0535 writes `CPTR_EL2`, `CPACR_EL1` (gated by `TCPAC` alone, reads and writes alike) and `CPUECTLR_EL1` only if SMPEN is clear (§4.6); each write is step-marked; closes at Gate 4 with the per-core readings |
| **R-PROBE-TCPAC** | cores 1–3 read `CPTR_EL2`/`CPACR_EL1` at EL2 themselves, step-marked; closes at Gate 4 |
| **R-PROBE-ABORT** | closed as a design input (§4.3): the EL1/EL2 vectors record an abort; a stall shows as no record |
| **R-PROBE-FWREV** | the stub source revision is identified (A2); R0535 needs nothing more; trigger retained (a changed `start4.elf` or `config.txt`) |
| **R-PROBE-FRAGMENT** | recommendation §6 (keep OFF), decision at Gate 2 |
| **R-SMP-PREFETCH** | untouched (Q6 keeps the prefetch fields as found); Q7's measurement remains R0536/R0538's |
| **R-0008-D25** | owner R0535: Gate 1 adds the annotation (§8.1) |
| **R-PLAIN-WERROR** | **fires** in R0535 (it edits `main.c`'s status-line code): the one-line guard rides with it |
| **R-MEMCPY-UNALIGNED** | (b)'s Device and Normal rules are now [read] (§4.1); (a) not fired; row stays with *Components on Cores* |
| **R-TEST-WS** | not fired (no test using the shared card-image directory is planned) |
| new **R-SMP-ASYNC** (proposed) | asynchronous aborts on a secondary are invisible (`PSTATE.A` masked); owner: the release that unmasks interrupts on secondaries (R0539) |
| new **R-SMP-STACKSIZE** (proposed) | 16 KiB per secondary is chosen, not derived; owner: *Components on Cores*' Gate 0 |

---

## 11. Gate 0 protocol, applied (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`)

### Family A — completeness

**A-i/A-ii, S5 sweeps.** Names searched as plain substrings over every extracted page with whitespace
flattened (a list command); context printed by a separate command (A-iv-quinquies). Ranges: PDF pages
0–119, 195–214, 290–359, 7195–10199, 10800–11399 (the D24.3–D24.5 debug/trace/PMU register chapters,
10200–10799, the instruction set C and AArch32 parts were **not extracted**: §12).

| name | pages | disposition |
|---|---|---|
| `Event Register` | 7221, 7222, 7265, 7266, 7267 | **used** 7221 (exception return sets it), 7265–7267 (D1.7.1); 7222 continues the exception-return list (consulted, nothing further on the event register) |
| `Send Event` / `SEVL` | 343, 7265, 7267, 9357 / + 9354, 9356 | **used** 7267; 343 (B2.12.6 spin-locks: the global-monitor event, consulted — not used, no exclusives here); 7265 (the list); 9354–9357 `SCTLR_EL2`/`SCTLR_EL1` field text naming SEVL (consulted, irrelevant: EL0 controls) |
| `DC CVAC` | 308, 7657, 7658, 7664, 7671, 8940, 9072, 9703, 9736 | **used** 7664 (Table D7-8, the VA ops' scope); 308 (B2.7 overview), 7657–7658 (instruction definitions and PoC terms), 7671 (example code) consulted; 8940, 9072, 9703, 9736 register field text (`HCR_EL2` trap bits etc.), listed, not individually read |
| `Point of Coherency` | 307, 7653, 7654, 7657, 7658, 7669, 7672, 8387, 8940 | **used** 7659 via D7.5.9.5 (it names "PoC"); 307, 7653–7654, 7657–7658 definitions consulted; 7669, 7672 example code consulted; 8387 (RAS) irrelevant; 8940 as above |
| `Mismatched memory attributes` | 5, 13, 321, 326, 330, 331, 332, 7598, 7649, 7702, 7875, 7876, 8297 | **used** 330–331; 5, 13 contents; 321, 326 (B2.10 cross-references, consulted); 332 (rule 2/3, different shareability, consulted — not our case); 7598, 7649, 7702, 7875–7876, 8297 cross-references (listed) |
| `VBAR_EL1` / `VBAR_EL2` | 22 / 12 pages (7263 … 10092) | **used** 10085 (VBAR_EL1); 7215 via "Exception vectors"; the rest are the register index, VHE aliasing (7826–7834, irrelevant: E2H = 0), trap tables and reset lists, **listed, not individually read**; VBAR_EL2's own page (10087) consulted: same layout |
| `CPACR_EL1.FPEN` / `CPTR_EL2.TFP` | 11 / 9 pages | **used** 8584, 8605–8606; the rest (8583, 8585, 8593, 8640, 8659, 8713, 8732, 8787, 8806, 8876) are `ESR_ELx` EC-table rows and SME/SVE controls naming the same trap, consulted for EC `0x07` only |
| `HCR_EL2.FB` | 7663, 7665 | **used** 7663; 7665 (Table D7-8 continuation) consulted |
| `EVNTEN` | 7941, 11210, 11217, 11218, 11222, 11223, 11282, 11286 | **used** 11217, 11286; 7941 (event streams overview, consulted); 11210, 11218, 11222–11223 (`CNTHCTL_EL2`'s other layouts and summary), 11282 (`CNTKCTL_EL1` summary), consulted |
| `Device-nGnRnE` | 19 pages | **used** 7730; the rest are memory-type definitions (322, 326, 330: consulted), MAIR encodings (7796–7801), PMU/trace (9435–9460, 9702, 9735, 10955) listed, not read |
| `set/way` | 23 pages | **used** 7652, 7655, 7663, 7669; the rest are instruction lists, trap controls (8570, 8572, 8951–8952) and SCTLR fields, listed, not individually read |
| `Exception vectors` | 7215, 8404 | **used** 7215; 8404 (RAS, SError vectoring) consulted, irrelevant (A masked) |
| `SMPEN`, `spin-table` | none | expected: SMPEN is an A72 name (S1, R0533 §7), spin tables are firmware convention (S3); **A-v:** what S5 states adjacent is the per-PE event and the IMPLEMENTATION DEFINED reset of caches and TLBs (D7.5.6, D8.16.1), used |

*S1:* no new sweep; R0533 §7 swept `SMPEN`, `CPUECTLR`, `ACTLR_EL2/3`, `CPACR_EL1`, `CPTR_EL2/3`,
`WFE`, `SEV`, `Inner Shareable`, `exclusive monitor`; R0534 swept `CPUACTLR`, `L2CTLR`, `CBAR`, the
cache ID registers. Their dispositions are reused; the passages cited here are among their **used**
pages. *S3:* the whole of `armstub8.S` at `fc0e73c1` (240 lines) read; its Makefile is R0534's
(identical to the pin's, `stub_revision_search.md` method 3).

**A-iii:** no completeness claim beyond the sweeps shown. **A-iv (text layer):** the D24 register pages
are tables whose columns the extractor separates; values were read field by field and **one pairing is
graded [inferred]** (ESR EC `0b100101` ↔ "Data Abort exception taken [without a change in Exception
level]", by adjacency, `ddi0487_md_esr_el1_ec.txt`). The vector offset table (D1.4) is likewise
flattened; the offsets used (`0x000`–`0x780` in `0x80` steps, 2 KiB per table) follow from the 16
values plus `VBA, bits [63:11]` [read]. No page carrying cited content is an image. **A-iv-quater:**
no figure is cited. **A-v:** every "not stated" above names what the source states adjacent.

### Family B — weighting

- **B-i.** *Reset values:* the TRM gives fixed resets (`CPTR_EL2` `0x33FF`, FPEN `0b00`), the
  architecture "UNKNOWN"; the board shows the TRM's on core 0 (V6, V8). The design writes both
  explicitly, so it rests on neither. *Caches at reset:* S5 says IMPLEMENTATION DEFINED, S1 says
  invalidated; S1 is the authority on the implementation (ADR-0073 S1), and the design does a local
  TLBI/IC anyway. *The release sequence:* each step has its own S5 rule (B2.11 rule 1, D7.5.9.5, B2.6.9,
  D1.7.1.5); the stub's side is hypothesis, checked by P1.
- **B-ii, conflicts.** (1) *R0533 §3 said `link.ld` gains substrate sections*; this record finds none
  needed (`.bss` arrays, `.balign` in the `.S`) — the later, specific reading wins and R0533 (frozen)
  is not edited. (2) *Who may write `CPUECTLR_EL1`*: S1's note `ay` is the only text; S5 has nothing
  (an IMPLEMENTATION DEFINED register). Resolved by design: no write in the expected case.
  (3) *R0533's pin vs A2's*: one instruction group differs; A2 governs, R0533's quotes that differ
  (`CPTR_EL3`) are not used.
- **B-iii:** no claim rests on a count.
- **B-iv:** R0534's MIXED verdict is superseded by A2's match **as to the bytes**, not as to behaviour
  on cores 1–3 — this record does not inherit "MATCH" as "confirmed".

---

## 12. Limits — what could not be verified

- **Everything about cores 1–3 is unobserved** until the sitting: their entry EL, SMPEN, `TCPAC`,
  `HCR_EL2`, whether they wait on the spin table at all.
- **S5 was read only in the ranges named in §11**; the formal concurrency model (B2.3), the A64
  instruction pages for `SEV`, `WFE`, `DC`, `LDAR`/`STLR` (C6), the AArch32 parts and the debug/PMU
  register chapters were not extracted. The acquire/release statement used is B2.6.10's opening only.
- **What an EL2 write of `CPUECTLR_EL1` does without `ACTLR_EL3.CPUECTLR`** is not stated in the text
  read (S1); the design avoids the write in the expected case.
- **Whether DRAM accessed as Device supports unaligned access** is not stated by S4; the design avoids
  it.
- **The arrival time** (≈ 100 µs) and **the timeout** (10 ms) are estimates; the sitting measures the
  first.
- **The ESR EC pairing** is read from a flattened table (graded [inferred]).
- **No host or board build, test or run was made**; `reference/` untouched; nothing committed.
