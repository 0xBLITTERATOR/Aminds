# R0533 — SMP Substrate, Gate 0: research record

**Model in force for this step: Opus (Opus 5.5)** — a recorded rule-14
deviation from the Gate Model Policy's Sonnet default
(`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, "Gate Model Policy", rules 11,
13, 14): rule 13 keeps Gate 0 on Sonnet even in an escalated release; this Gate 0
was run on Opus by the orchestrator's instruction because it opens a milestone
that is genuinely new architecture (releasing cores, coherency, an interrupt
controller) with primary sources to acquire and pin. Settings read, not assumed:
`.claude/settings.json` carries a `permissions` block only; `~/.claude/settings.json`
carries no `model`, `fallbackModel` or `effortLevel` key. No fallback was observed.

**Date:** 2026-10-08. **Scope:** research only (`GATE0_RESEARCH_PROTOCOL.md`); no
`src/`, `include/`, `tests/`, `tools/`, ADR, Manifest or Roadmap change;
`reference/` untouched; nothing committed; nothing run on the board.

**Grades used on every claim:** **[read]** — the cited source (or the cited line
of this repository, or a recorded board capture) carries the claim, verbatim
where quoted; **[inferred]** — derived from [read] facts by a stated step;
**[hypothesis]** — rests on a hypothesis-grade source (the firmware stub, ADR-0073
S3; the Raspberry Pi documentation, not admitted, Q1) or on nothing yet observed.
Every quotation below is checked against a committed excerpt by
`docs/sources/verify_quotes.sh` (Arm and Broadcom documents) or against the
pinned stub by `docs/sources/verify_stub_pin.sh` (the stub is cited, never
copied: ADR-0073 S3).

---

## 1. Sources and pins

| id | document | pin | grade (ADR-0073 / §4.3.1) | how obtained |
|---|---|---|---|---|
| **S1** | Arm Cortex-A72 MPCore Processor TRM | **ARM 100095_0003_06_en**, "Revision: r0p3", issue 0003-06 "Second release for r0p3", 01 December 2016; PDF sha256 `47f52c93806507962c2cd0b77991d7aebacfaae5734ac617fc45a5babdff738f`, 575 pages by `pdfminer` | primary for the A72 implementation (ADR-0073 S1) | the public copy R0460 used (`https://www.scs.stanford.edu/~zyedidia/docs/arm/cortex_a72.pdf`), re-fetched 2026-10-08 |
| **S2a** | Arm CoreLink GIC-400 Generic Interrupt Controller TRM | **ARM DDI 0471B (ID081812)**, "Revision: r0p1", issue B, 07 August 2012; sha256 `15463e9ac6c82114378b4dc7cee1fb4eaa545f4b5073af4bf8a57d22b9403c52`, 59 pages | primary for the GIC-400 (ADR-0073 S2, ratified item 1) | `https://documentation-service.arm.com/static/5e8f15e27100066a414f7424`, 2026-10-08 (no click-through) |
| **S2b** | Arm Generic Interrupt Controller Architecture Specification, GIC architecture version 2.0 | **ARM IHI 0048B.b (ID072613)**, issue B.b, 26 July 2013 ("a re-issue of issue B incorporating the updated Propriatary Notice", the document's own spelling); sha256 `ab1874e354b3ca1c522ea0f53f8cb6174b6caeff1e4d055dcdf18bca5bc20ce1`, 214 pages | primary for the GICv2 programming model (ADR-0073 S2) | `https://documentation-service.arm.com/static/5f8ff196f86e16515cdbf969`, 2026-10-08 (no click-through) |
| **S3** | Raspberry Pi firmware boot stub `armstubs/armstub8.S` | repository `raspberrypi/tools`, **commit `439b6198a9b340de5998dd14a26a0d9d38a6bcac`** (2022-07-11, the last commit touching `armstubs/` and the branch head on 2026-10-08); file blob `30eb238ea659260070bcc8fadc398b58c60a4ea0`, **sha256 `a8b323ec705e12d4dbfe8140cc935e30c6028f927a732c7d32928a9a57ccc09a`**, 5,582 bytes; with it `armstubs/Makefile` blob `e603571949a327ae15383b737cfce4c0465a4dd0`, sha256 `d81b2c964dbec67df084d32065059e3a108d8587184f4f3afbfac7835e6ae945` | **hypothesis-grade**; quoted, never copied (ADR-0073 S3, ratified items 2, 3) | GitHub API listing and `raw.githubusercontent.com` at the commit; the blob hashes recomputed locally with `git hash-object` and equal to the API's |
| **S4** | BCM2711 ARM Peripherals | release 4 (18 Jan 2022), "build-version: githash: cfcff44-clean"; sha256 `d6e16ea089a1716e80621f99a26e130a2379f0a81d945dc22e4f80dc49dcdc78` — **the same file R0440 pinned** (`releases/R0440_Display_DMA_Line_Copy/docs/sources/README.md`) | primary, host platform (Manifest §4.3.1) | `https://datasheets.raspberrypi.com/bcm2711/bcm2711-peripherals.pdf`, 2026-10-08 |
| **S5** | Arm Architecture Reference Manual for A-profile, **DDI 0487** | **NOT OBTAINED** — `developer.arm.com/documentation/ddi0487/latest/` answers 403 "Access Denied" to the session; the old static host does not resolve | primary, host platform (§4.3.1) | **hand-off H1** (§6) |
| **S6** | board captures in the repository | `releases/R0460_Image_Layout_Policy/tests/target/01-boot1_c0-rpo.log` (Francesco's sitting of 2026-09-12; the same `[PMU]` line in boot logs 02–08 and in R0463's, R0466's, R0467's captures); `releases/R0463_SD_Storage_Path/docs/gate4_board/uart_boot1_load.txt` | validated observations (§4.3.1) | already committed |
| **S7** | Raspberry Pi documentation, `config.txt` | repository `raspberrypi/documentation`, commit `48c5036e9dee0d5edda9c4bca253e70cb8243764`: `documentation/asciidoc/computers/config_txt/boot.adoc` sha256 `d0348cc8df9e117c037ff5b68e5e9cf04001d46993ff6c9a701269bf075655ce`; `…/legacy_config_txt/boot.adoc` sha256 `89f471a14be1243320220c5a6114998e961263561c88db42c6e75b5f7aa8de68` | **NOT ADMITTED** by ADR-0073 (S5 of that ADR: "Nothing else"); read as context only, every claim from it marked [hypothesis]; its admission is **Q1** | `raw.githubusercontent.com` at the commit |

Not admitted and not used (ADR-0073 S5): the Linux GIC driver and device trees,
QEMU, the closed firmware binaries, and the earlier multi-core design document.
They exist; none was opened.

**Licence of S3 [read: `armstub8.S:1-27` at the pin].** "Copyright (c) 2016-2019
Raspberry Pi (Trading) Ltd. / Copyright (c) 2016 Stephen Warren", followed by a
three-clause BSD licence ("Redistribution and use in source and binary forms, with
or without modification, are permitted provided that…", three conditions, the
third the non-endorsement clause). The repository has no top-level licence file at
the pin (`LICENSE` answers 404). The licence would permit adaptation with notice;
**ADR-0073 S3's terms forbid it regardless** — quote, never copy; any intent to
adapt the code is a separate ruling (the third-party code policy admits FatFs
alone).

**The silicon's A72 revision [read, S6 + S1].** Every recorded boot prints
`[PMU] midr=0x410FD083` (`01-boot1_c0-rpo.log:61`). S1 Table 4-16 decodes it:
implementer `0x41` "ARM Limited", variant 0, architecture `0xF`, primary part
number `0xD08` "Cortex-A72 processor", revision 3 — **r0p3**; and S1 Table 4-1
gives `MIDR_EL1`'s reset value as `0x410FD083`, the same word (B-i: two
independent statements of one fact, one from silicon). **The pinned TRM matches
the silicon.** Read on core 0 only; cores 1–3 have never executed project code.
That they are the same r0p3 is [inferred] (one cluster; `MPIDR_EL1` [1:0] "Indicates
the core number in the Cortex-A72 processor", S1 Table 4-17) — the probe (R0534)
reads it on each core.

**The GIC-400's revision on the silicon: unknown.** S4 names the GIC-400 but not its
revision. S2a §1.6: between r0p0 and r0p1 the "ID register value changed", r0p1's
`GICD_IIDR` reading `0x0200143B` and `GICC_IIDR` `0x0202143B` [read]. The pin S2a
(r0p1) is provisional until a sitting reads `GICD_IIDR` (owed, R0534).

**The stub in effect.** (a) This project's `config.txt` has **no `armstub=` line and
no `enable_gic=` line** (`src/hal/rpi4/config.txt:1-49`) [read]. (b) S7 says "The
default Arm stub is stored in firmware and is selected automatically based on the
Raspberry Pi model and various settings" and that `enable_gic` "default value is
`1`" on the Pi 4B [hypothesis: S7]. S4 states the same default from the admitted
side — "interrupt controller is selected by default, but the legacy interrupt
controller can be selected with a setting in config.txt" (§6.1) [read]. (c) S3's
`Makefile` builds `armstub8-gic.bin` from `armstub8.S` with `-DGIC=1 -DBCM2711=1`
and gathers every stub into `armstubs.h` as C arrays (`Makefile:23-24, 78-99`)
[read: S3]; that the closed firmware embeds that array is [inferred] from the
artefact's shape, not stated. **Conclusion: the built-in stub is in effect
[read]; that it is the code of `armstub8.S` built with `GIC` and `BCM2711`, at
this pin, is [hypothesis]**, convergent with two board observations — the firmware
enters core 0 at EL2 (`[BOOT] … firmware entry EL=2`, `01-boot1_c0-rpo.log:6`),
which is the stub's `eret` to EL2h (`armstub8.S:74-80, 143-148`), and `CNTFRQ_EL0`
reads 54,000,000 (`[PMU] … cntfrq=54000000`), the stub's `OSC_FREQ` for BCM2711
(`armstub8.S:53-57, 110-112`). Convergent is not confirmed: a different stub could
do both. The firmware on the card reported revision `fw=1779362425` at R0463's
sitting (`uart_boot1_load.txt`; read as a Unix time it is 2026-05-21 — the
encoding is not stated by any admitted source); the card may have changed since.
Confirmation needs the board (R0534, H2).

---

## 2. The milestone's questions, answered

### 2.1 How cores 1–3 are parked and released on the Pi 4; at which EL; what `boot.S` does today

- **Every core runs the stub from reset, at EL3** [hypothesis: S3]. The stub has a
  single entry `_start` (`armstub8.S:91-92`) and splits by `MPIDR_EL1` only after it
  has dropped to EL2 (`:149-153`, "mrs x6, MPIDR_EL1" / "and x6, x6, #0x3"); the
  EL3 configuration above that point (`:98-148`) therefore runs on every core.
- **Park.** A secondary core (MPIDR [1:0] ≠ 0) loops: `wfe`, then loads the
  8-byte word at `spin_cpu0 + 8 × core` and loops again while it is zero
  (`:155-159`, "adr x5, spin_cpu0" / "ldr x4, [x5, x6, lsl #3]" / "cbz x4,
  secondary_spin") [hypothesis: S3]. The words are at **`0xd8` (core 0), `0xe0`
  (core 1), `0xe8` (core 2), `0xf0` (core 3)** (`:175-189`, `.org 0xd8` … `.org
  0xf0`); `0xf0` is shared with `stub_magic`/`stub_version`, and the stub's comment
  says "FW clears the next 8 bytes after reading the initial value, leaving the
  location suitable for use as spin_cpu3" (`:190-192`) [hypothesis: S3]. The stub
  is linked at address 0 (`Makefile:38-45`, `--section-start=.text=0`), so these
  are physical addresses `0xd8`–`0xf7` [inferred]. ADR-0073's recollection ("low
  words of RAM near `0xd8`") is thereby confirmed as to the source; as to the board
  it stays a hypothesis.
- **Release** [hypothesis: S3, with [inferred] steps]. When the word becomes
  non-zero the core branches to it with `x0 = 0` and `x1`–`x3` = 0 (`:160-171`).
  The waiter executes `wfe` before each load, so the releaser must (1) store the
  entry's physical address to the core's word, (2) make that store visible to a core
  whose **MMU and caches are off** — the stub writes `SCTLR_EL2` = `0x30c50830`,
  "LE, no WXN/I/SA/C/A/M" (`:136-141`) — and (3) generate an event. On (2): with
  the MMU off "all memory accesses are treated as Device-nGnRnE memory type" [read:
  Arm guide quoted in `releases/R0374_Target_Configuration/docs/gate0_arm_ground_truth.md:22-23`],
  and S1 §6.4.2 grants coherence only to "pages that are marked as Inner Shareable
  in the page tables and are Write-Back Cacheable" [read]; core 0 runs with its
  data cache on and maps the low gigabyte Normal Write-Back (`mmu.c:84-88, 109`)
  [read], so its store to `0xe0` may sit in its cache, invisible to a non-cacheable
  load — **the releaser must clean the line to the Point of Coherency (`dc cvac`)
  and complete it (`dsb`) before the event** [inferred]. On (3): S1 §2.4.1, "When
  any of the cores in the processor executes an SEV instruction, an event is
  signaled to all the cores in the processor" [read]. The exact architectural
  rules — the event register, which barrier orders the clean before `sev`, whether
  `dc cvac` on Inner Shareable memory is broadcast — are DDI 0487's (S5, **H1**).
- **Entry state of a released core** [hypothesis: S3]: **EL2**, AArch64 (SCR_EL3
  sets `RW`, `HCE`, `NS`, `:59-66, 121-123`), `SPSR_EL3` = D, A, I, F masked with
  mode EL2h (`:74-80`) — so **interrupts masked**; MMU, caches, alignment checking
  off at EL2 (`:136-141`); **no stack pointer set** (the stub never writes `SP_EL2`)
  [inferred from the code read]; `x0` = 0. Core 0 enters the kernel at EL2 the same
  way, with `x0` = the device tree pointer (`:163-171`) — and **core 0's entry at
  EL2 is observed** [read: S6, `firmware entry EL=2`].
- **What this project's `boot.S` does with them today: nothing reaches it.** `boot.S`
  sends any core whose MPIDR [1:0] ≠ 0 to `park_loop` (`wfe; b park_loop`,
  `boot.S:26-32`), but under the stub hypothesis no secondary ever executes
  `_start`: the stub releases a core only through its word, and **no code in
  `src/hal/rpi4/` writes `0xd8`–`0xf7` or executes `sev`** [read: a grep of the
  directory for those addresses, `spin_cpu` and `sev` returns only 68000 guest
  image bytes]. `boot.S`'s park loop is a defence against a core arriving at
  `0x80000`, and **it has no release path**: a core parked there can never leave
  (`boot.S:30-32`) [read]. R0123's boot sequence stated the stub's parking as fact
  ("The firmware's own stub already parks cores 1-3 in a spin-table wait loop",
  `releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md:15-17`); this record
  grades it a hypothesis under ADR-0073 S3.

### 2.2 `CPUECTLR_EL1.SMPEN`: what it is, when, at which EL, and whether the stub sets it

- **What [read: S1 §4.3.67, Table 4-79].** Bit [6]: "Enables the processor to
  receive instruction cache and TLB maintenance operations broadcast from other
  processors in the cluster." Reset 0: "Disables receiving of instruction cache and
  TLB maintenance operations. This is the reset value." The note: "This bit has no
  impact on data cache maintenance operations" and "the L1 data cache and L2 cache
  are always coherent", "regardless of the value of the SMPEN bit". The register's
  reset value `0x0000 001B 0000 0000` (S1 Table 4-15) has bit 6 clear [read].
- **When [read].** S1 §4.3.67: "You must set this bit before enabling the caches
  and MMU, or performing any cache and TLB maintenance operations." S1 §5.5: "You
  must set CPUECTLR.SMPEN to 1 before the caches and MMU are enabled, or any
  instruction cache or TLB maintenance operations are performed." Power-down clears
  it (§2.4.3, step "7. Clear the CPUECTLR.SMPEN bit.").
- **At which EL it is writable [read: S1].** The accessibility table gives EL1(NS)
  "RWax", EL2 "RWay", EL3 "RW", with "ax Write access if ACTLR_EL3.CPUECTLR is 1 and
  ACTLR_EL2.CPUECTLR is 1, or ACTLR_EL3.CPUECTLR is 1 and SCR.NS is 0" and "ay Write
  access if ACTLR_EL3.CPUECTLR is 1." `ACTLR_EL3.CPUECTLR` (bit 1) resets to 0, "The
  register is not accessible from a lower Exception level. This is the reset value."
  (§4.3.39); `ACTLR_EL2` resets to `0x00000000` (Table 4-15) and its bit 1 reads
  "The register is not accessible from Non-secure EL1" when 0 (§4.3.33). **So: at
  reset only EL3 may write it; after the stub, EL2 may write it if EL3 set
  `ACTLR_EL3` bit 1; Non-secure EL1 may write it only if EL2 also set `ACTLR_EL2`
  bit 1 — which `boot.S` never does** (`boot.S:49-93` writes `HCR_EL2`,
  `CNTHCTL_EL2`, `CNTVOFF_EL2`, `MDCR_EL2`, `SCTLR_EL1`, `SPSR_EL2`, `ELR_EL2` and
  nothing else) [read + inferred].
- **Does the stub set it? [hypothesis: S3]** Yes, on every core, at EL3, before
  the drop: `ACTLR_EL3` ← bits 0, 1, 4, 5, 6 (`:68-69, 125-127`, "msr ACTLR_EL3,
  x0") and `CPUECTLR_EL1` ← `SMPEN` (`:71-72, 129-131`, "msr CPUECTLR_EL1, x0"),
  both before `eret` (`:143-148`). The stub's whole `CPUECTLR_EL1` write is the one
  bit (`mov x0, #CPUECTLR_EL1_SMPEN`), so it also clears the prefetch fields the
  reset value sets [inferred: the reset value `0x0000001B00000000` has bits 32, 33,
  35 and 36 set — [36:35] "L2 instruction fetch prefetch distance" at `0b11` and
  [33:32] "L2 load data prefetch distance" at `0b11`, each "This is the reset
  value" in Table 4-79; written as `0b00` they read "0 requests, disables
  instruction prefetch" and "16 requests" instead of 22 — the write has none of
  them] — a performance fact, recorded, not decided here (Q7).
- **Consequence for the design [inferred].** If the hypothesis holds, a released
  core arrives with SMPEN already set and needs nothing; if it does not, SMPEN can be
  set only at EL2 (the `ay` path, if the stub set `ACTLR_EL3` bit 1) and must be set
  before that core's `mmu_enable`-equivalent — on the EL2 path, where `boot.S`
  already makes the writes its comments say must precede the drop (`boot.S:56-80`). **The probe reads it**:
  reading at EL2 is unconditional in S1's table ("RWay" constrains writes only, by
  the note's wording) [inferred]. Core 0 today enables its MMU and caches
  (`mmu.c:193-220`) without ever reading SMPEN: it relies on the stub [inferred].

### 2.3 Coherency: the attributes each core needs, what `mmu.c` does, what each secondary replicates

- **The condition [read: S1 §6.4.2].** "All memory requests for pages that are
  marked as Inner Shareable in the page tables and are Write-Back Cacheable,
  regardless of allocation policy, are coherent in all the caches that comprise the
  inner domain. At a minimum, this includes the L1 data cache of the executing core,
  the L2 cache, and all other L1 data caches in the processor." Mechanism (§7.5):
  "The L2 memory system contains a Snoop Tag array that is a duplicate copy of each
  of the L1 data cache directories." Non-shareable is not to be relied on either way
  ("No code must assume that Non-shareable pages are incoherent among the caches").
- **What `mmu.c` does [read].** `MAIR_EL1` index 1 = `0xFF`, "Normal, Inner/Outer
  Write-Back Non-transient, Read-Allocate Write-Allocate" (`mmu.c:22-27`); every
  RAM block descriptor carries `DESC_SH_INNER` (`:41, 84-88`); 0–3 GiB and the
  fourth gigabyte below `0xFE000000` are Normal, the rest Device-nGnRnE with PXN/UXN
  (`:108-125`, `mmu.h:289`); table walks Inner Shareable Write-Back
  (`TCR_SH0_INNER`, `TCR_IRGN0_WBWA`, `TCR_ORGN0_WBWA`, `:50-60`). **All RAM is
  therefore Inner Shareable Write-Back: it meets §6.4.2's condition as written**
  [inferred]. The GIC-400 (`0xff840000`) and ARM_LOCAL (`0xff800000`) in Low
  Peripheral mode (S4 §6.5.1, §6.5.2) fall inside the Device window [inferred:
  both ≥ `0xFE000000`].
- **What `mmu_enable` also does, and why a secondary must not call it [read +
  inferred].** It rebuilds the tables (`build_tables`, `mmu.c:99-126` — storing into
  `g_level1`/`g_level2_top`, which core 0's walker uses), then cleans and
  invalidates **every** cache level by set/way, L2 included (`:139-191`, the loop
  over `CLIDR_EL1` levels), then local TLB and I-cache invalidation (`:206-209`).
  A second core calling it while core 0 runs would rewrite live tables and run
  set/way maintenance over the cluster-shared L2. Whether set/way operations on a
  shared level are safe while another core runs is a DDI 0487 question (**H1**);
  the design does not need the answer if no secondary performs them. S1 §2.3:
  "During a core reset, the following memory arrays in the core are invalidated",
  among them "L1 instruction and data caches" and the TLBs [read] — a released
  core's private caches start invalid; L2 is not reset by a core reset (only "during
  a powerup reset") [read].
- **What each secondary replicates [inferred, for Gate 1's specification]:** its
  own EL2 settings before the drop, as core 0's path does (`HCR_EL2.RW`,
  `CNTHCTL_EL2`, `CNTVOFF_EL2`, `MDCR_EL2` TPM/TPMCR, a known `SCTLR_EL1`;
  `boot.S:49-93`) — these are per-core registers [inferred; DDI 0487, H1]; SMPEN
  (§2.2); then the same `MAIR_EL1`, `TCR_EL1`, `TTBR0_EL1` values pointing at the
  **tables core 0 built** (never rebuilt), a local TLB and I-cache invalidation, and
  `SCTLR_EL1` M, C, I. **Before its MMU is on, a secondary must read nothing core 0
  wrote through its cache unless core 0 cleaned it to the PoC** (the spin-table
  argument of §2.1 applies to any hand-off word: entry argument, stack top), and
  it must not use exclusives: S1 §6.4.5, "If synchronization primitives are used
  for memory pages that are Device, or Inner-Shareable Normal Non-cacheable, a global
  monitor must be provided in the interconnect"; whether the BCM2711 interconnect
  has one is not stated by S4 (A-v: S4 §1.3's adjacent text gives only the
  peripheral memory-barrier advice) — so **no lock or atomic before the core's MMU
  and caches are on** [inferred]. After that, exclusives on Shareable Normal
  Write-Back memory use the internal monitor ("the external monitor on AXI is not
  used", §6.4.5) [read].
- **Shared L2 [read: S1 §7.5; inferred].** All four cores share one L2 and its
  snoop-tag array. Its size on the BCM2711 is not in the admitted text read: S4's
  "1MB system L2 cache, which is used primarily by the GPU" (§1.2.3, R0440's excerpt
  `bcm2711_1.2.3_arm_physical_addresses.txt`) is the VideoCore's, not the A72
  cluster's (B-ii, §7). The A72's L2 geometry is readable from `CCSIDR_EL1` on the
  board — `mmu.c:160-166` already reads it for the set/way loop but never prints it
  (owed, R0534). It matters to the go/no-go: `sizeof(am_machine_t)` is 1,486,032
  bytes (`main.c:220`), and a second core's working set competes for the same L2.

### 2.4 FPU/SIMD enable, and the `-mgeneral-regs-only` consequence

- **Three trap controls, one per level [read: S1].** `CPACR_EL1.FPEN` [21:20]:
  `0b00` "Trap any instruction in EL0 or EL1 that use registers associated with
  floating-point and Advanced SIMD execution. The reset value is 0b00."; `0b11` "No
  instructions are trapped." (§4.3.32). `CPTR_EL2.TFP` [10]: "Instructions are not
  trapped. This is the reset value." (§4.3.35; reset `0x000033FF`, Table 4-13).
  `CPTR_EL3.TFP` [10]: "Instructions that access registers associated with
  floating-point and Advanced SIMD execution are trapped. This is the reset value."
  (§4.3.40; reset `0x00000400`, Table 4-12). **At reset the unit traps to EL3.**
- **The stub clears EL3's trap on every core [hypothesis: S3]**: "/* Enable FP/SIMD */
  /* Bit 10 (TFP) is set to 0 */ msr CPTR_EL3, xzr" (`armstub8.S:117-119`; the
  commit history names it, "armstub8: Initialize CPTR_EL3 with zeros (#123)",
  `2e59fc67`, 2021-07-05).
- **This project [read].** No `CPACR_EL1` write exists anywhere (a grep of
  `src/hal/rpi4/` for `cpacr` returns nothing) and the whole board image is compiled
  `-mgeneral-regs-only` (`src/hal/rpi4/CMakeLists.txt:49-54`; also in
  `tools/check_rpi4_driver_syntax.sh:13` and `tests/check_fatfs_vendoring.sh:152`),
  so the compiler emits no FP/SIMD register use and the trap is never met — today's
  image is correct with the unit off. `CPTR_EL2` is never written: its `TFP` = 0 is
  the reset value, an assumption of the same kind `boot.S:65-80` refuses for
  `MDCR_EL2` [inferred].
- **What "enabled on every core" (the Roadmap's words) takes [inferred].** Per core: `CPACR_EL1.FPEN` = `0b11` at EL1
  (writable at EL1(NS), §4.3.32 table "RW"; not trapped by `CPTR_EL2.TCPAC`, reset 0);
  `CPTR_EL2.TFP` = 0 written explicitly on the EL2 path; `CPTR_EL3.TFP` = 0 is the
  stub's (unreachable from EL2). **Enabling the unit changes no instruction the
  compiler emits while `-mgeneral-regs-only` stays**; lifting the flag is a
  separate change with four consequences: (1) at `-O3 -mcpu=cortex-a72` the
  compiler may vectorise `src/machine` loops and inline SIMD `memcpy`/`memset` —
  a new image layout (R0460's layout lottery, ≈6.3 % between images of one source,
  `SMP_SUBSTRATE_MILESTONE_STATE.md:171`), integer results unchanged (Roadmap §9B
  *SIMD Paths*: "Integer SIMD reproduces the integer result"); (2) exception
  handlers must then save the FP/SIMD registers they or anything they call may
  touch, or be compiled general-regs-only themselves; (3) the flag also governs
  FatFs's kernel-flag build check (`tests/check_fatfs_vendoring.sh:145-152`); (4)
  floating point in the published state stays forbidden unless proved identical
  (Manifest §17.8). **Recommendation: enable the unit in this milestone, keep the
  flag; lift it per translation unit in *SIMD Paths*** (Q3).

### 2.5 Signalling between cores: which mechanism, which source

| mechanism | what it gives | source that covers it | state |
|---|---|---|---|
| **shared memory + `SEV`/`WFE`** | a wake-up broadcast to every core; data passed in Inner Shareable WB memory, coherent by §6.4.2 | S1 §2.4.1 for the implementation ("an event is signaled to all the cores in the processor"; "The WFE instruction ensures that all explicit memory accesses occurred before the WFE instruction in program order, have completed") [read]; **the event register and barrier semantics: DDI 0487 (S5, H1)**; S1 itself defers: "for information about the various WFE wake-up events" see the Architecture Reference Manual [read] | usable with no interrupt controller and no vectors; `HCR_EL2.TWE` resets so that WFE is not trapped ("WFE instruction is not trapped", S1 §4.3.34) [read] |
| **GIC-400 SGIs** | a directed interrupt to one, several, or "all CPU interfaces except that of the processor that requested the interrupt" (S2b `GICD_SGIR` TargetListFilter `0b01`) [read] | S2a (the GIC-400's map and reset values), S2b (programming model); S4 §6.3 (it is on the BCM2711, "enabled by default"; base `0xff840000` in Low Peripheral mode, `NUM_CPUS=4`, `NUM_SPIS=192`) [read]; the Group-1 configuration the stub performs [hypothesis: S3] | needs vectors, unmasked IRQ, and the stub's Secure-side GIC setup (§2.6) |
| **BCM2711 ARM_LOCAL mailboxes** | 16 mailboxes, "four per ARM core"; "Mailboxes 4C to 4C+3 'belong' to core number C"; "Each mailbox may raise an interrupt to its core when any bits in the 32-bit word are set to '1'"; write-set `MBOX_SET` at `0x80`–`0xbc`, read/clear `MBOX_CLR` at `0xc0`–`0xfc` from `0xff800000` | S4 chapter 13 and §6.4 [read]; under the GIC-400 they arrive as "ARM Mailbox IRQs" "SPI IDs 32-47" (S4 Figure 7 labels) [read] | an IRQ path again (vectors + GIC SPI, or the legacy controller via `MAILBOX_CNTRLn`, S4 §6.4); as plain words they are a Device-memory alternative to a shared cache line [inferred] |

A per-line barrier needs **no interrupt**: a counter in a cache line, polled or
waited on with `WFE`, suffices [inferred]; interrupts are what an *asynchronous*
event needs (R0510-B's flip at vsync, a timer). Hence Q5.

### 2.6 What the GIC-400 requires to deliver an SGI to Non-secure EL1

| requirement | source | who does it today |
|---|---|---|
| The SGI is **Group 1** on the target: "SGIs are Group 0 on reset, so the reset value for Non-secure reads is 0x00000000" (S2a Table 3-2, note g); `GICD_IGROUPRn` "accessible by Secure accesses only. The register addresses are RAZ/WI to Non-secure accesses" (S2b §4.3.4); "GICD_IGROUPR0 is banked for each connected processor" (S2b §4.3.15) | [read] | **Only Secure software can do it** [inferred]: the stub, at EL3, on each core, writes all ones to `GICD_IGROUPR0`–`7` ("group 1 all the things", `armstub8.S:228-234`; `IT_NR` 8, `:87`) [hypothesis: S3]. The BCM2711's 192 SPIs make 224 IDs, seven registers (S2a note d: ITLinesNumber = NUM_SPIS/32) [inferred]; the eighth is RAZ/WI ("A register bit corresponding to an unimplemented interrupt is RAZ/WI", S2b §4.3.4) [read] |
| SGIs enabled | "SGIs are always enabled" (S2a note g) [read] | — |
| **Distributor forwarding**: the Non-secure `GICD_CTLR` bit 0 "controls only the forwarding of Group 1 interrupts" (S2b §4.3.1); the Secure copy holds EnableGrp1 | [read] | stub: "Enable group 0 and 1 IRQs from distributor" (`armstub8.S:220-221`) — **executed by secondary cores only**: core 0 branches past it (`:217-218`, "b.eq 2f // primary core") [hypothesis: S3]; under the stub hypothesis the secondaries run it at power-up, so the distributor is enabled [inferred] |
| **CPU interface enable** (banked; "the Non-secure copy of the register can control only Group 1 interrupts", S2b §4.4.1 GICC_CTLR) | [read] | stub writes `0x1e7` to `GICC_CTLR` from Secure state on every core (`:223-225`) [hypothesis: S3]; the bit-by-bit meaning of `0x1e7` in the Secure copy is S2b Table 4-31's, to be decoded at the GIC release's Gate 0 |
| **Priority mask**: "Only interrupts with higher priority than the value in this register are signaled to the processor"; "a Non-secure access to this register can only read or write a value that corresponds to the lower half of the priority range" (S2b §4.4.2) | [read] | stub writes `0xff` to `GICC_PMR` (`:226-227`) [hypothesis: S3]; the SGI's own priority (`GICD_IPRIORITYRn`, reset 0, S2a Table 3-2) and its Non-secure view are for the GIC release's Gate 0 |
| **The write**: "Any Non-secure write to the GICD_SGIR generates an SGI only if the specified SGI is programmed as Group 1, regardless of the value of bit[15] of the write." (S2b §4.3.15) | [read] | — |
| **The core takes it at EL1**: `HCR_EL2.IMO` = 0, "Physical IRQ while executing at Exception levels lower than EL2 are not taken at EL2" (S1 §4.3.34) — `boot.S:52-54` only ORs `RW` into `HCR_EL2`, so IMO keeps the value the stub left [inferred]; `PSTATE.I` unmasked (today masked: `SPSR_EL2` `0x3C5`, `boot.S:88-90`); **`VBAR_EL1` vectors — none exist** (no `vbar` in `src/hal/rpi4/`) [read]; acknowledge `GICC_IAR`, end `GICC_EOIR` (S2a Table 3-6) | [read]/[inferred] | — |
| The external GIC is the one in use: S1 §8.2.4, "When using an external standalone interrupt controller such as the ARM GIC-400 … you must set the GICCDISABLE signal HIGH"; the A72's own CPU interface is GICv3 ("as described in the Generic Interrupt Controller (GICv3) architecture", §8.1) | [read] | an integration choice of the SoC; the GICv3 system-register interface is therefore not this board's path [inferred]; `CBAR_EL1` (§4.3.70) reads the base the SoC tied, readable in the probe |

**The firmware's `enable_gic` setting:** default 1 on the Pi 4B [hypothesis: S7];
the admitted statement is S4 §6.1/§6.3's "selected by default" [read]. The stub
guards `setup_gic` with `#ifdef GIC` (`armstub8.S:133-135, 212`); the GIC build is
the one the Makefile names `armstub8-gic` [hypothesis: S3].

### 2.7 The barrier's cost and the go/no-go protocol

**What is asked [read: `Aminds_Strategic_Roadmap_v2.1.md:306`].** "the **per-line
critical path over the line's dependency graph** (Manifest v2.1 §17.3: bus process
→ Denise pipelined; Paula's output, the HAL-side models' host-facing halves and
presentation beside them), measured on this Cortex-A72 against the single-core line
time"; "A barrier alone is expected to cost well under a microsecond on this
cluster [I, unmeasured] and would decide nothing by itself"; the estimate "1/(1 −
0.27) ≈ 1.4× to 1/(1 − 0.33) ≈ 1.5×" from host shares; "If it does not pay, the track
stops here with an honest number." Manifest §13.5: "Inside a line the schedule has
exactly one dependency: the bus process before Denise, pipelined; **no cross-core
wait exists inside a line**" [read].

**Scale [read + arithmetic].** A PAL line is 227 colour clocks at 3,546,895 Hz
(`include/aminds/am_timing.h:58`) = 64.0 µs. The A72 runs at 1.507 GHz on the board
(R0375's run: 17,863,180,392 PMU cycles, `01-boot1_c0-rpo.log:62`, against 11.851 s of generic-timer wall clock, `:58` — the PMU block brackets that run, `main.c:609-611` — [inferred]),
so a **real-time line is ≈ 96,000 cycles**. R0499's estimate for one cross-core
hand-off is 40–200 ns per round trip [E] (`releases/R0499_Architecture_Decision/docs/architecture_decision.md:840-845`)
= 60–300 cycles = 0.06–0.3 % of a line [inferred]; the `WFE` wake-up "has no figure
at all" (same place). So the decision lies in the critical path, as the Roadmap says.

**The model to be measured [inferred from §13.5 and §17.3].** Let, per line, `B` =
the bus process's time, `D` = Denise's replay of the previous line's record, `P` =
Paula's output stage, `R` = presentation's per-line drain, `H` = the HAL halves'
per-line share, `S = B + D + P + R + H` the serial line on one core (today's
schedule), and `X` = the per-line synchronisation cost on the parallel schedule
(barrier publish + wait + the record's cache-line transfers). On *k* cores with the
bus on one, Denise pipelined one line behind on another and the rest grouped
(*Components on Cores* decides the grouping, Manifest §13.5), the steady-state line
period is `T = max(B, D, P + R + H) + X` (the pipeline's throughput bound), plus
`C`, the inflation of `B` caused by the other cores' traffic on the shared L2 and
DRAM. **Speed-up `G = S / (max(B, D, P + R + H) + X + C)`.** The Roadmap's Amdahl
figure is this `G` with `X = C = 0` and the bus's share taken from host profiles.

**The benchmark protocol (proposed, for R0538's specification).**

1. **Per-process, per-line cycle counts on the board, one image, one core** — a
   research build in the E-PROF pattern (`include/aminds/am_engine_profile.h`:
   "OFF BY DEFAULT, BYTE-IDENTICAL WHEN OFF"; a named, expiring exception): `PMCCNTR_EL0`
   brackets (the ADR-0057 D2 instrument, `am_pmu_rpi4.c`) around the bus process's
   line, Denise's replay, Paula's output, the drain and the HAL halves; the bracket
   overhead measured by an empty bracket and subtracted (the CAL slot: "9.000 cycles
   on the A72, deterministic", `am_engine_profile.h`); per-process **histograms**
   accumulated on the board and printed per status line (the UART cannot carry
   per-line records: R-0070-MOUSE's lesson). Runs: the acceptance set — *State of the
   Art*, *Capricorn One* (whose `bplcon0=$2000` heavy phase is "the demo's heavy
   phase", benchmark 1, the board's recorded deficit: `ratio` 95 on `r0496-bench`,
   R0499-OQ1, `DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md:47-50`), *Workbench 1.3* boot.
2. **`X`, measured with two cores and nothing else**: core 0 and core 1 hand a counter
   back and forth through one 64-byte-aligned Inner Shareable WB line, 10⁶ round trips,
   `PMCCNTR_EL0` on core 0; variants (a) spin on load, (b) `WFE` + `SEV`, (c) after the
   GIC release, an SGI round trip; report min, median, p99, max.
3. **`X` and `C` in situ**: the same handshake **at every line end while core 0 runs
   the machine**, core 1 doing only the handshake (then, as a second variant, core 1
   also streaming through a buffer the size of one line's record and row, so that `C`
   — the bus's slowdown from L2 and DRAM sharing — is seen); compared **inside one
   image** with a runtime switch (handshake off/on), never across images, because
   R0460's layout lottery (≈ 6.3 %) is larger than the effect sought.
4. **Compute** `G` per phase from 1–3 (median and p95 per phase, plus the heavy
   phase's worst field) and state it with its uncertainty (bracket overhead, the
   probe's own perturbation, run-to-run spread).

**Go/no-go [proposal; the Roadmap does not give a number — Q4].** The Roadmap's
words fix the comparison ("whether the longest chain … plus synchronisation beats
the serial line") but not the margin. Proposed: **go** if, on the heaviest
phase of the acceptance set (today *Capricorn One*'s `$2000` phase, benchmark 1; *State
of the Art* has no board profile yet), the measured `G` exceeds 1 by more than its
stated uncertainty **and** reaches the factor that would carry that phase to real time
(`G ≥ 100 / r`, `r` its `ratio` read in the same image at the go/no-go sitting — about
1.05 for the 95 last recorded); **no-go** otherwise, recorded as the Roadmap's "honest number".
Q4 asks which.

---

## 3. The include / dependency audit — what assumes one core

Method: every file the Roadmap names, plus everything a released core would
execute or share, read for (i) includes of the machine's headers, (ii) file-scope
mutable state, (iii) stack and vector assumptions, (iv) boot-order assumptions.
"Bound" means bound to the machine's headers or layout (the Roadmap's sentence);
"single-core" means unsafe if a second core executes or shares it.

| file | bound to the machine? | what assumes one core | when a second core runs |
|---|---|---|---|
| `boot.S` | no machine header | one stack `_stack_top` (`:96-97`); `.bss` cleared by the entering core (`:110-117`); the EL2→EL1 settings made once on core 0's path (`:49-93`); `x19` carries core 0's entry EL (`:43-44`); secondaries parked with no release (`:30-32`) | a secondary must never re-run the `.bss` clear or take core 0's stack; each core needs its own EL2 path (per-core registers) — a separate entry point, not `_start` |
| `link.ld` | **yes**: under `AMINDS_LAYOUT_PIN` it pins the machine's hot functions by name (`am_machine_step`, `am_bus_*`, `am_chipset_tick`, `am_memory_read16`, `handle_subq_l_dn`, `handle_bne`; `:59-76`) — the binding to the Reference machine's *layout* | "16 KiB stack, core 0 only - no other core reaches C code" (`:93`); no vector-table section; one `__bss` range | per-core stacks and an aligned vector table need sections here; the layout-pin patterns are the only machine binding and must stay apart from the substrate's sections |
| `main.c` | **yes**: includes `am_machine.h`, `am_memory.h`, `am_cpu.h`, `am_bus.h`, `am_present.h`, `am_chipset.h`, `am_timing.h`, `am_input_bridge.h`, `am_kbd_model.h`, `am_disk_*` (`:16-53`); asserts the machine's layout (`sizeof(am_machine_t) == 1486032u`, `:220`; `offsetof(am_chipset_t, …)`, `:247-269`) | every object single-instance and static: `g_machine` (`:274`), `g_fb`, `g_fb_sink`, `g_audio`, `g_audio_sink` (`:774-807`), `g_kbd_model`, `g_pointing_model`, `g_pres_log` (`:1404-1424`), `g_disk_medium`, `g_sd`, `g_disk_io`, `g_swap` (`:1517-1607`), `g_kbd_bridge` (`:2642`); `kernel_main` is core 0's (`:2754`) | safe while no secondary touches them (this milestone runs no machine work off core 0); **the substrate's code must not live in `main.c`** — it would inherit every machine binding |
| `am_fb_rpi4.h` | **yes**: includes `aminds/am_chipset.h` and `aminds/am_display_sink.h` (`:27-29`); geometry from `AM_CHIPSET_PAL_STD_WINDOW_*` (`:58-59`) | `am_fb_rpi4.c`: `g_wait_hook`, `g_clean_stride`, `g_xrgb_lut` (`:128-147, 368`); VideoCore mailbox calls single-requester | not neutral; a secondary's code must not include it; the framebuffer's `dc cvac` cleans (`:169-180, 778-782`) from another core than the writer is a DDI 0487 question (broadcast of maintenance by VA, H1) |
| `am_pmu_rpi4.c` | **yes**: includes `aminds/am_engine_profile.h` (`:33`) — the machine-side declaration of `am_engine_prof_now` (E-PROF) | bookkeeping `g_wraps`, `g_cycle_flag`, `g_begun` (`:48-50`) is global while the PMU registers are per core (S1 §10.10 lists a PMU per core; S4 Figure 7 "Core n PMU IRQ") [read] | two cores measuring at once corrupt each other's wrap counts; each core also needs `MDCR_EL2` TPM/TPMCR cleared on its own EL2 path (`boot.S:78-80` does core 0's) — the go/no-go instrument (§2.7) needs per-core state |
| `mmu.c`/`mmu.h` | no ("one core running C", `mmu.c:12-13`) | tables built and set/way maintenance on every level by the caller (§2.3) | split into "build once" (core 0) and "join" (per core, no rebuild, no set/way) |
| `uart0.c` | no | single-producer TX ring with plain indices `g_uart0_tx_head`/`_tail` (`:114-118`); one wait hook (`:164`) | a print from a second core corrupts the ring: **secondaries never print**; they report through per-core words core 0 prints |
| `freestanding.c` | no | no mutable file-scope state (only `static const` digits, `:202`) [read] | re-entrant; usable from any core |
| `guest.c`, `kbd_input.c`, `board_hash.c`, `am_audio_rpi4.c`, `am_storage_rpi4.c`, `am_sd_rpi4.c`, `am_pwm_dma_rpi4.c` | `guest.c`, `kbd_input.c` include machine headers | file-scope rings and state (e.g. `board_hash.c:12-48`; the audio ring's own note, "Today all of them run on Core 0 in one loop; a multicore build…", `am_audio_rpi4.c:765`) | untouched by this milestone; their cross-core rows are *Components on Cores*' (R-IC-PORTCORE, R-IC-DISKCORE, R-PRES-CORES, R-DN4, C-0067-CORES) |
| exception vectors | — | **none**: no `VBAR_EL1` write anywhere; every core runs with D, A, I, F masked (`boot.S:88-90` for core 0; the stub for all, §2.1) | the first fault or interrupt on any core is silent; vectors (per-core `VBAR_EL1`) must precede any unmasking — the Roadmap's "disclosed fault handling" |

**Rule the audit yields [inferred]:** the substrate — the secondary entry, per-core
stacks and vectors, the MMU join, the inter-core words and the GIC driver — is
written in files that include **no `aminds/` header**, a property a structural
check can pin (the R0524 pattern: `tests/check_component_observation.sh`). The
board's existing machine-bound files (`main.c`, `am_fb_rpi4.*`, `am_pmu_rpi4.c`,
`link.ld`'s pins) stay as they are; only `link.ld` gains substrate sections.

---

## 4. The milestone's order, risks and models

### 4.1 Proposed release sequence (each small, each board-tested)

| release | scope | ADR | board | model (Gates 2–3) |
|---|---|---|---|---|
| **R0533** (this) | Gate 0: pins, audit, plan | none | none | Opus by instruction (deviation recorded) |
| **R0534 Substrate Probe** | read-only observation on core 0 at EL2 and EL1: `CurrentEL`, `MPIDR_EL1`, `MIDR_EL1`, `CPUECTLR_EL1` (SMPEN and prefetch fields), `ACTLR_EL2`, `CPTR_EL2`, `HCR_EL2`, `CBAR_EL1`, `CCSIDR_EL1` per level (the L2's size), `GICD_TYPER`, `GICD_IIDR`, `GICC_IIDR`, the words at `0xd8`–`0xff`, the firmware revision; in a new substrate file with no machine header + its structural check. No core released, nothing written | small amendment to ADR-0008 (a new board file, read-only) — or none, if Gate 0 of the release finds ADR-0008 covers it | **yes**: one sitting converts the stub's state on core 0 from hypothesis to observation | Sonnet (no new CPU state is *written*) |
| **R0535 Secondary Release** | per-core stacks and `VBAR_EL1` vectors with disclosed fault handling (the faulting core records `ESR_EL1`/`ELR_EL1`/`FAR_EL1` in its report word and halts; core 0 prints and voids the run); the secondary EL2 path (as core 0's plus `CPTR_EL2.TFP` explicit); the spin-table release (`dc cvac`, `dsb`, `sev`) with a timeout on core 0; the MMU join; **`CPACR_EL1.FPEN` = `0b11` on every core** (flag kept); each released core reads the R0534 registers for itself, reports, and waits in `WFE`. Machine untouched | **new ADR** (a new boot path; Manifest §6.3) | **yes**: cores observed released (ADR-0073's register row "Park-and-release protocol confirmed on silicon"); a benchmark showing core 0's `ratio` unchanged | **Opus** (new CPU state, new boot path) |
| **R0536 Barrier Instrument** | the inter-core word protocol (cache-line ping-pong, `WFE`/`SEV`), measured (§2.7 steps 2 and 3, the in-situ variant with a runtime switch) | new ADR or an amendment of R0535's (the memory-ordering rules it rests on are DDI 0487's — H1 must land first) | **yes** | **Opus**; Fable for one finding if a DDI 0487 ordering question arises (rule 13) |
| **R0537 Line Profile** | the per-process per-line cycle histograms (§2.7 step 1), research build, byte-identical when off | E-PROF-style named exception (an ADR-0057 amendment) | **yes**: three titles | Sonnet |
| **R0538 Go/No-Go** | computation and record of `G` per phase from R0536–R0537; Francesco's decision | none (a decision record) | none new (uses R0536/R0537's sittings) | Sonnet |
| **R0539 GIC** *(placement: Q5)* | GIC-400 driver for SGIs and an SPI (the timer R0510-B waits for), on the stub's Group-1 setup, read back first | **new ADR** | **yes** | **Opus** |

Every release that changes the image passes the host `verify` and the Oracle at
ε = 0 on the acceptance set (no machine change is planned, so this is the
regression proof), the board build's boot checks, and a board benchmark against
the previous image **plus an in-image control** (layout lottery). R-TEST-WS (this
milestone's own row) fires on the first release that edits a test using the shared
card-image directory; none above is planned to.

### 4.2 Risks

1. **The stub hypothesis is wrong** (another built-in stub, different spin-table
   addresses, SMPEN or the GIC not configured): a release hangs or a core never
   answers. *Mitigation:* R0534 reads before R0535 writes; R0535's core 0 waits for
   each core with a timeout and continues.
2. **Hand-off words invisible to an MMU-off core** (§2.1): the release appears to
   fail. *Mitigation:* `dc cvac` + `dsb` before `sev`, specified from DDI 0487 (H1).
3. **Set/way maintenance or table rebuild on a secondary** (§2.3): silent
   corruption of core 0. *Mitigation:* the "join" path; a structural check that the
   secondary path cannot reach `mmu_enable`.
4. **Faults with no vectors**: silent hang. *Mitigation:* vectors before anything
   else on each core.
5. **Exclusives before caches** (S1 §6.4.5): a lock that never resolves.
   *Mitigation:* no lock before the join.
6. **Shared L2 contention (`C`)**: the parallel schedule slower than the computed
   critical path suggests. *Mitigation:* R0536's in-situ variant measures it.
7. **The layout lottery** (≈ 6.3 % between images): every release moves the image.
   *Mitigation:* in-image controls; the PMU line on every status line (ADR-0072 A2).
8. **Heat**: four cores at the locked 1.5 GHz (`config.txt:42`). *Mitigation:* idle
   cores in `WFE`, never spinning; the `[health]` temperature read at every sitting.
9. **DDI 0487 not in hand** (H1): R0536's ordering rules and R0535's vectors and
   maintenance cannot be cited until it is. *Mitigation:* H1 before R0535's Gate 1.
10. **A no-go**: *Components on Cores* never opens; its 24 D rows, the C rows and
    R0510-B need new owners (state file, "acceptance").

### 4.3 Model recommendation (Gate Model Policy, rules 10–14)

**This milestone is genuinely new architecture and new CPU state** — released cores,
per-core exception vectors, the coherency join, an interrupt controller, the FP/SIMD
enable. By rule 13, the releases that *write* such state — **R0535, R0536, R0539** —
escalate: **Gates 2 and 3 on Opus**, Fable for one DDI 0487 finding if one arises
(rule 13's second bullet); **Gate 1 stays on Sonnet** (rule 13: "Gates 0, 1, and 5
stay on Sonnet even in an escalated release"). **R0534, R0537, R0538** read or
measure and introduce no CPU state: **Sonnet** throughout. Each release's own Gate 0
confirms or revises this once (rule 10). This Gate 0 itself ran on Opus by
instruction: a recorded deviation, not a precedent.

---

## 5. Questions for Francesco

**Q1 — Admit the Raspberry Pi `config.txt` documentation as a hypothesis-grade
source for firmware settings?** S4 (admitted) itself sends the reader there ("refer
to raspberrypi.com documentation for further details", §6.1), and R0440 already
cites the firmware's mailbox wiki. ADR-0073 S5 admits nothing else without asking.
It would carry: which stub the firmware selects, `enable_gic`'s default, and
`armstub=`'s meaning. **Recommendation: yes, hypothesis-grade, pinned by commit, on
the stub's terms** — because "which stub is in effect" otherwise rests on S3's
Makefile alone until the board answers; and nothing will be decided on it that the
probe does not confirm. *If no:* the record drops S7 and the stub question waits on
R0534's sitting (nothing else changes).

**Q2 — Will you download DDI 0487 for the project?** (Hand-off H1.) It is the
authority for the event register (`SEV`/`WFE`), barriers and ordering, the
shareability domains and whether maintenance by address is broadcast, set/way
scope, the exception vector layout and `ESR_EL1`; R0535 and R0536 cannot cite their
mechanisms without it, and R-MEMCPY-UNALIGNED (b) is waiting for the same document.
**Recommendation: yes, before R0535's Gate 1.**

**Q3 — FP/SIMD: enable the unit on every core now, but keep `-mgeneral-regs-only`
until *SIMD Paths*?** The Roadmap requires the unit enabled on every core; enabling
it (`CPACR_EL1.FPEN`) changes no instruction the compiler emits. Lifting the flag
lets the compiler vectorise the machine and the libc routines — a new layout, new
exception-handler obligations, and a FatFs check to revise (§2.4).
**Recommendation: yes — enable in R0535, keep the flag; lift it per translation
unit in *SIMD Paths*, where its gain is measured.**

**Q4 — What number decides the go/no-go?** The Roadmap fixes the comparison, not the
margin (§2.7). Options: (a) any measured gain beyond its uncertainty (`G > 1 + δ`);
(b) a gain that would bring the heaviest phase of the acceptance set to real time
(`G ≥ 100 / r`, ≈ 1.05 for *Capricorn One*'s `$2000` phase at its last reading, 95); (c) a fixed figure of your choosing (e.g.
the Amdahl estimate's lower end, 1/(1 − 0.27) ≈ 1.4×). **Recommendation: (b), with (a) as a floor**
— it ties the decision to the one deficit the board shows (benchmark 1) and to the
milestone *State of the Art* needs; (c) would make the Roadmap's estimate a
criterion, which it says it is not ("an estimate and not a measurement").

**Q5 — The GIC before or after the go/no-go?** The per-line barrier needs no
interrupt (§2.5); the GIC's setup rests on the stub's Secure-side configuration (a
hypothesis until read); R0510-B's timer interrupt waits for *Components on Cores*
by your decision of 2026-10-02. **Recommendation: after** — R0539 opens only on a
"go"; on a "no-go" the GIC's single consumer would be R0510-B, a separate decision.
The Roadmap lists the GIC in this milestone; placing it after the measurement keeps
it in the milestone but conditional, which is your call.

**Q6 — Fault policy on a secondary core in this milestone.** Options: (a) the core
records `ESR`/`ELR`/`FAR`, halts, core 0 prints a `WARNING` on every status line and
the run's benchmark is void, the machine continues; (b) the whole board stops.
**Recommendation: (a)** — secondaries run no machine work here, so the machine's
output is not at risk, and a sitting still yields its other measurements.

**Q7 — The prefetch fields the stub clears.** If the stub is what runs, it writes
`CPUECTLR_EL1` = SMPEN only, zeroing the L2 prefetch distances the reset value sets
(§2.2). Restoring them is a performance change, not a correctness one, and it is
possible only at EL2 under `ACTLR_EL3` bit 1. **Recommendation: measure first** (the
probe reads the value; a later release may compare in one image) — no action now.
Asked only so that it is not decided silently.

---

## 6. Hand-offs (Francesco's hands)

- **H1 — DDI 0487.** From `https://developer.arm.com/documentation/ddi0487/latest/`
  download the PDF of the *Arm Architecture Reference Manual for A-profile
  architecture* (the latest issue the page offers; note its issue letter, e.g. "L.b",
  as printed on its title page). Place it **outside the repository**, e.g.
  `/home/francesco/aminds-sources/ddi0487/`, and tell the session the path; the
  session extracts and commits only cited excerpts (R0460's practice).
- **H2 — The R0534 probe sitting** (after that release's Gates 1–3): boot the probe
  image and paste the capture. Before it, a free check: **list the SD card's boot
  partition** (`ls -l` of the FAT partition) — whether any `armstub*.bin` is present
  and the date of `start4.elf` — which settles part of §1's "stub in effect" without
  booting anything.
- No click-through was met: S1, S2a, S2b, S3, S4 and S7 were fetched by the session.

---

## 7. Gate 0 protocol, applied (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`)

### Family A — completeness

**A-i/A-ii, the sweeps and their dispositions.** Text extracted per page with
`pdfminer` (scratchpad, outside the repository; Python run with `-I`); each name
searched over every page of the document, case-sensitive, line breaks flattened.

*S1 (575 pages):*

| name | pages returned | disposition |
|---|---|---|
| `SMPEN` | 42, 53, 56, 57, 58, 207, 208, 281, 538 | **used**: 208 (definition), 281 (MMU enable), 53 (power-down step 7); 207 figure labels (consulted, bit position only); 42 TOC line; 56 Dormant-mode step (same rule as 53, not needed); 57–58 SMPEN as a power-mode *output* signal (irrelevant to software); 538 signal table (irrelevant) |
| `CPUECTLR` | 46, 48, 53, 56, 87, 130, 131, 144, 145, 206, 207, 208, 225, 238, 281, 294, 307, 538 | **used**: 206–208, 87 (reset value), 130–131, 144–145 (access controls), 281, 53; 46, 48 (retention field [2:0]: irrelevant), 56 (Dormant), 225, 238 (AArch32 views: irrelevant), 294, 307 (prefetch fields: consulted, §2.2's prefetch note), 538 (signal) |
| `ACTLR_EL3` | 86, 143, 144, 145, 169, 173, 189, 195, 206 | **used**: 86 (reset), 143–145, 206 (note `ax`); 169, 173, 189, 195: the same note pattern for L2CTLR, L2ECTLR, L2ACTLR, CPUACTLR (consulted, other registers) |
| `ACTLR_EL2` | 79, 83, 86, 130, 131, 143, 169, 173, 189, 195, 206 | **used**: 86, 130–131, 206; 79, 83 summary rows (consulted; 83 is Table 4-13 whose reset column the extractor scrambles — 86 is cited instead); 143 (`ACTLR_EL3` "is used in conjunction with the ACTLR_EL2 register", consulted); 169–195 as above |
| `CPACR_EL1` | 79, 129, 130, 145, 146, 247 | **used**: 129; 79 summary; 130 access instruction; 145–146 `CPTR_EL3.TCPAC` (consulted: reset "not trapped"); 247 AArch32 `CPACR` (irrelevant) |
| `FPEN` | 129 | **used** |
| `CPTR_EL2` | 83, 137, 138, 263 | **used**: 83 (reset `0x000033FF`), 137–138; 263 AArch32 `HCPTR` (irrelevant) |
| `CPTR_EL3` | 83, 145, 146, 251 | **used**: 83, 145–146; 251 `NSACR` (AArch32, irrelevant) |
| `MIDR_EL1` | 75, 89, 90, 92, 95, 364 | **used**: 75 (reset `0x410FD083`), 89–90; 92, 95 ("interpreted in conjunction with", consulted); 364 memory-mapped debug view (irrelevant) |
| `WFE` | 42, 43, 46, 47, 48, 52, 127, 135, 202, 205, 245, 249, 257, 538, 539 | **used**: 43, 135 (`HCR_EL2.TWE`); 42 TOC; 46–48, 52 retention/power modes (irrelevant); 127, 245 `SCTLR_EL1.nTWE`/AArch32 (EL0 trapping, irrelevant: no EL0); 202, 205 `CPUACTLR` bit 7 "Execute WFE instruction as a NOP" (**consulted**: reset 0 is not shown on the extracted page; the stub writes no `CPUACTLR`; the probe may read it — noted for R0534); 249 `SCR.TWE` (AArch32 view; the stub's `SCR_EL3` value sets no TWE, [hypothesis: S3]); 257 AArch32 `HCR`; 538–539 signals |
| `SEV` | 42, 43, 111, 118, 287, 297, 306, 320, 383, 428, 429, 430, 431, 538, 539 | **used**: 43; 111 `ID_ISAR5` `SEVL` field and 118, 287, 297, 306, 320, 383, 428–431 are substring hits ("SEVERITY", "several", "SEVL", …; consulted, irrelevant); 538–539 signals |
| `Inner Shareable` | 29 pages (79 … 555) | **used**: 291 (§6.4.2); the rest are TLB-maintenance encodings, memory-attribute register fields and signal descriptions (consulted by context print; none states a coherence rule beyond 291) |
| `exclusive monitor` / `global monitor` | 43, 196, 199, 313, 380, 538 / 292 | **used**: 292; 43 (`CLREXMON`), 196, 199 (`CPUACTLR` bits), 313 (L2), 380, 538: consulted, irrelevant to the rule cited |
| `GIC-400` / `GICCDISABLE` | 320, 323, 325 / 75, 95, 112, 215, 226, 227, 323, 324, 536 | **used**: 319, 320, 323; 325 (programmers' model intro), 324 (`nVIRQ`), 536 (signal): consulted; 75, 95, 112, 215, 226–227: ID-register fields reflecting GICCDISABLE (consulted, readable on the board via `ID_AA64PFR0_EL1` — not needed) |
| `CBAR_EL1` (via "Configuration Base Address") | 212–213 | **consulted**: names the register the probe reads |

*S4 (166 pages):* `GIC` → 3, 4 (table of contents), 86, 90, 93 (**used**);
`Mailbox` → 4 (TOC), 86, 87, 90, 91 (**used**), 92 (legacy status bits, consulted),
93, 94 (register list, **used**), 100 (`IRQ_SOURCE` bits, consulted), 104–111 (the
**ARMC/VPU** mailbox bits — a different block, S4 §6.1's own warning; irrelevant),
164–165 (**used**); `MBOX` → 98–99 (`MAILBOX_CNTRLn`, legacy routing: consulted, needed
only under the legacy controller), 164–165; `ARM_LOCAL` → 3, 4 (TOC), 86, 87, 91–93,
164 (used/consulted as above); `spin`, `SGI`, `PERIPHBASE`, `IPI`, `enable_gic`:
**no page** — A-v: what S4 states adjacent is the controller choice "with a setting in
config.txt" (§6.1) and the GIC-400's configuration (`NUM_CPUS=4`, `NUM_SPIS=192`,
§6.5.1); `exclusive`/`monitor`/`coheren`/`snoop`: no statement on an exclusive monitor
or on ARM-side coherency; adjacent, §1.3's memory-barrier advice for peripherals.

*S2a (59 pages):* `IGROUPR` → 21, 33, 34 (**used** 33, 34; 21 functional description,
consulted); `SGI` → 11, 12, 14, 20, 25, 28, 30, 33, 34, 35 (**used** 11, 34, 35; 12,
14 interfaces/configurable options, 20, 25, 28, 30 functional descriptions — consulted:
no rule beyond S2b's); `IIDR` → 17, 34, 40 (**used**), 36, 41, 44, 45, 59 (register
descriptions and index, consulted); `GICC_PMR` → 40 (**used**).

*S2b (214 pages):* `GICD_SGIR` → 21 pages; **used** 113–114, the register's own
description; the others (19, 24, 40, 42, 75, 78, 79, 81, 84, 111, 116, 118, 135, 146,
202–209) are cross-references, summary tables, pseudocode and indices — consulted by
context print, none states a rule the record relies on. `GICD_IGROUPR` → used 91,
consulted the rest (cross-references). `GICC_PMR` → used 131. `GICC_CTLR` → used
125; its bit tables (126–130) consulted for the Secure copy only to the extent of §2.6
(the decode of `0x1e7` is deferred, stated). `GICD_CTLR` → used 85.

*S3:* the whole of `armstub8.S` (240 lines) and `Makefile` (100 lines) read; `armstub.S`
and `armstub7.S` (AArch32 stubs) consulted and irrelevant to a 64-bit Pi 4 boot.

**A-iii (completeness claims):** none made beyond the sweeps shown.

**A-iv (text layer):** pages with under 200 characters were listed and examined:
S1 page 1 (title); S4 pages 1, 108, 112 (short register tables, text present) and 166
(back cover: 118 vector curves, no text, no image); S2a page 1; S2b pages 1, 4, 32, 156,
200, 206 (header/footer only; no image objects by `pdfminer`'s layout tree). No page
carrying content exists only as an image. The figures cited (S4 Figures 5, 7, 8; S1
Figure 4-75) are vector drawings whose labels the extractor returns as text; they are
quoted only as labels.

**A-iv-bis/ter/quinquies:** sweeps by Python over the extracted text with newlines
flattened; the list of pages and the printing of context are separate operations
(the page list from `in`, the context from a separate print).

**A-iv-quater (figures):** S4 Figure 7 (GIC IRQ routing) was read from its extracted
labels; that "ARM Mailbox IRQs" map to "SPI IDs 32-47" is a reading of label adjacency
in a vector figure — **[read] as to the labels, the pairing [inferred]**; the figure
was not rendered (no rasteriser on the host). The pairing matters only if mailbox
IRQs are used under the GIC (not proposed before R0539).

**A-v:** every "not stated" above names what the source states adjacent.

### Family B — weighting

- **B-i, single-source claims and their cross-checks.** The silicon is r0p3:
  board capture + S1 Table 4-16 + S1 Table 4-1's reset value (three statements). The
  stub ran on core 0: two board observations (entry EL2, `cntfrq` 54 MHz) consistent
  with S3, recorded as convergent, **not** as confirmation. SMPEN's rule: S1 §4.3.67
  and §5.5 state it independently. The GIC-400's presence and default: S4 §6.1 and
  §6.3 (one document, two sections) and S7 (not admitted).
- **B-ii, conflicts and how they were resolved.**
  1. *SMPEN and coherency.* S1 §2.4.3 says clearing SMPEN "enables the core to be taken
     out of coherency"; S1 §4.3.67's note says L1D and L2 "are always coherent",
     "regardless of the value of the SMPEN bit". Resolution: the register description
     is specific (what the bit gates: broadcast I-cache/TLB/BTB maintenance), the
     narrative is a summary of a power-down sequence that also empties the L1 (its
     step 6); both hold. The record follows the register's note.
  2. *Who may read `CPUECTLR_EL1`.* S1's note `ax`/`ay` speaks of **write** access;
     S1 §4.3.33 says `ACTLR_EL2` bit 1 = 0 means "not accessible from Non-secure EL1".
     Unresolved for EL1 reads; **the probe reads it at EL2**, where both texts agree it
     is readable. Recorded, not guessed.
  3. *The kernel's load address.* S7 says 64-bit kernels load at `0x200000` by default
     (`legacy_config_txt/boot.adoc:40`); R0123's spec and every board boot run an image
     linked at `0x80000` with absolute addresses (`link.ld:38`, `boot.S:96`), and the
     boots succeed. The observation outranks a non-admitted document; the discrepancy
     is recorded (S7's statement may concern images with a Linux header — not checked)
     and decides nothing here.
  4. *R0460's page count.* R0460's README says the same document has 577 pages; this
     extraction counts 575 from the same URL. Document number, revision and issue are
     identical; the difference is unexplained (R0460 recorded no hash) and affects no
     citation (sections are cited, not page numbers alone).
  5. *"L2" on the BCM2711.* S4's "1MB system L2 cache … used primarily by the GPU" is the
     VideoCore's; S1's L2 is the A72 cluster's. Not a conflict once the two are named;
     the cluster L2's size is left to the board (§2.3).
- **B-iii:** no claim rests on a count of agreeing sources.
- **B-iv:** no recorded outlier is followed. R0123's "the firmware's own stub already
  parks cores 1-3" is re-graded a hypothesis here, explicitly.

---

## 8. Limits — what could not be verified

- **DDI 0487 was not obtained** (H1). Every architectural rule on the event register,
  barriers, shareability-domain broadcast of maintenance, set/way scope, vector layout
  and alignment, `ESR_EL1` and the per-core banking of system registers is **[inferred]
  or deferred** above, never [read].
- **Everything the stub does is [hypothesis]** until R0534/R0535 observe it; that the
  firmware on the card embeds `armstub8.S` at this pin is not established.
- The GIC-400 revision on the silicon, the cluster L2 size, `CPUECTLR_EL1`'s actual
  value, `ACTLR_EL2`, `CPTR_EL2` and the spin-table words are unread on the board.
- S4 Figure 7's SPI pairing was read from labels, not a rendered figure.
- No host or board build, test or run was made; `reference/` was not touched.
- The go/no-go protocol's numbers (`S`, `B`, `D`, `X`, `C`) are unmeasured; the only
  figures given are the Roadmap's estimate, R0499's [E] estimate and arithmetic.
