# R0539 R-SMP-FLIP - Gate 0 research record (2026-10-10)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy rules 10, 11 and 13). **Escalation decision, stated once (rule 10) and with its reason (rule 14): Gates 1-5 stay on Sonnet; Gates 2-3 do not escalate to Opus** (section 7). Core 0's `CPTR_EL2.TFP` / `CPACR_EL1.FPEN` write is CPU state on the shipped image and I considered it explicitly; my reading is that it is a *reuse* of a mechanism the project has implemented and observed on three cores, not new CPU state in rule 13's sense. That is a judgement and section 7 gives the case against it. No fallback was observed. Research only: no `src/`, `include/`, `tests/`, `tools/`, `CMakeLists.txt` change, no ADR text, nothing committed, nothing run on the board, no build run.

**Grades.** **[read]** the cited source, repository line or board capture carries the claim. **[inferred]** derived from [read] facts by a stated step. **[hypothesis]** rests on the firmware stub or on something not yet observed. **[proposal]** a design choice offered to Francesco, not a finding.

---

## 0. Answers in one line each

| # | question | answer | grade |
|---|---|---|---|
| 1 | What "flip" means | `AMINDS_SMP` becomes default ON for **every** image of `src/hal/rpi4/` (plain, Kickstart bench, ...). `AMINDS_SMP_FAULT_TEST`, `AMINDS_SMP_BARRIER`, `AMINDS_LINE_PROFILE` stay OFF-default. `AMINDS_BOARD_HASH` and `AMINDS_SUBSTRATE_PROBE` images **refuse ON and are built with an explicit `-DAMINDS_SMP=OFF`**: the refusals stay, the hash images are not lifted (no consumer until *Components on Cores*; lifting needs a new hash-image sitting). | [read] sites; [proposal] resolution |
| 2 | What a default image prints | ADR-0074 D10's three 554-byte `[SMP] core n: arrived ...` lines and the ` smp=3/3 wk=3/2/1` field were decided for sitting images ("no shipped image prints it", D1). They are the largest block between `[BOOT] 4` and `[BOOT] 5`. **Proposal (Q3):** one short boot line on a nominal release, the three detailed lines only when a core deviates or in the research images; the status field stays. | [read] sizes; [proposal] |
| 3 | Core 0's FP/SIMD enable | Seven instructions in `boot.S`'s EL2 path, after the `MDCR_EL2` clear (`boot.S:99-101`) and before `SCTLR_EL1` is set (`:106`): `CPTR_EL2.TFP` cleared, `CPACR_EL1.FPEN` |= `0b11`, `isb`. On this firmware it changes one register (`CPACR_EL1` 0 -> `0x00300000`; `CPTR_EL2` is already `0x33FF`). Same sequence as `smp_entry.S` steps 11-12, observed on three cores. | [read] observed state; [inferred] effect |
| 4 | Does it change generated code | No compiler input changes: `-mgeneral-regs-only` stays, no C source or flag is touched by the enable. The only line of defence that changes is the **runtime trap**: today a stray FP/SIMD instruction faults; after the enable it executes. The static scan `tools/check_rpi4_boot_image.sh:104-112` becomes the only guard and its mnemonic list is partial (section 3.5). | [read] scan; [inferred] |
| 5 | Gating of the boot.S edit | **Under `#ifdef AMINDS_SMP`** (proposal Q4). Then the `AMINDS_SMP=OFF` images stay byte-identical to R0538's by hash (a proof by hash that nothing else moved), R0534's `boot_S_baseline.pp` (R6) passes unedited, and the probe fragment is not edited. | [proposal]; [inferred] R6 |
| 6 | The benchmark | A cross-image comparison, **shipped-before (S) against shipped-after (F)**, on the two phases where the board is below real time (*State of the Art* to `t=180s`, *Capricorn One* to `t=205s`), four boots in the order S F F S, the `pmu:` field in both, a pre-declared three-tier rule (section 4). There is **no in-image control for the flip as a whole**; the in-image measurements that exist (R0536) measure the barrier, not the released cores. | [read]; [proposal] |
| 7 | Layout lottery | Cannot be removed from a cross-image figure (R0460: about 6.3 % between images of one source, branch predictor, "the ~6.3 % image-level variance stands"). Handled by (a) pre-declaring the tiers, (b) the `brmis` attribution at R0532 A2's 10-20 cycles a mispredict, (c) a contingency control image F' built only if tier 3 is reached. | [read]; [proposal] |
| 8 | Identity | With `-DAMINDS_SMP=OFF` the plain and Kickstart images are expected byte-identical to the R0538 base by hash. Every ON image changes (by the declared hunk and, for the default image, by the new defaults). The Frozen Reference, `src/machine/`, `include/aminds/`, the Oracle and `verify` are untouched. R0535-R0537's frozen sitting images (K-SMP, K-BAR, K-LP) are no longer reproducible bit for bit from HEAD; their captures stay valid. | [inferred] |
| 9 | Tests that change | `check_smp_release.sh` R8, R18; `check_smp_barrier.sh` B11, B12, B13 (and its configure combinations); `check_line_profile.sh` LP5 and its combinations; the R0535-R0537 `offbuild_identity.sh` baselines; `tools/check_rpi4_boot_image.sh` comment and message text. List in section 5. | [read] |
| 10 | The ADR | A new, short **ADR-0078** (proposal Q6): it amends ADR-0074 D1.1, D1.3, D1.4, D1.5, D5.4 and D10, annotates ADR-0057 D6.0, ADR-0075 D1.4, ADR-0076 D1.4, ADR-0008 and ADR-0077 D5. | [proposal] |
| 11 | Model | Sonnet for Gates 0-5; no escalation; Fable (`gate-deep-investigation`) only for a Gate 4 finding of the kind listed in section 7. | rule 13 |
| 12 | After R0539 | **R0540 = the GIC only if Francesco wants R0510-B's timer before *Components on Cores*** (my recommendation: no, defer); the closure audit at the freeze of the last release, as R0532's was; his "Chiudo SMP Substrate". | [read] ADR-0077 D5 |
| 13 | R-SMP-ASYNC, R-SMP-DDI0487 | The A/B tables are read (three new excerpts): with `HCR_EL2.{IMO,FMO,AMO}` = 0 and `SCR_EL3.{IRQ,FIQ,EA}` = 0, a physical IRQ/FIQ/SError is class **B at EL1** (maskable) and class **C at EL2** (never taken). R0539 unmasks nothing on any core, so R-SMP-ASYNC's trigger ("the release that unmasks interrupts on secondaries (R0539)") does not fire; **its owner has to be re-assigned** (Q7). | [read] tables; [hypothesis] SCR_EL3 |
| 14 | R-PROBE-L2CTL | Nothing in the flip reads or writes an L2 control register. Carry to *Components on Cores*' Gate 0 (the L2 under store traffic), with a one-line statement in ADR-0078. | [proposal] |
| 15 | Questions | Q1-Q9 (section 9). | |

---

## 1. Method, and the two families of the protocol (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`)

The sources are the project's own records, the ratified ADRs, the committed captures and the committed DDI 0487 / A72 TRM excerpts. One new Arm reading was needed (the *Asynchronous exception masking* tables, which R0535 left [inferred]); it is excerpted in `docs/sources/` and checked by `docs/sources/verify_quotes.sh`. No second Arm document was consulted.

**Family A (completeness): every name was searched across the whole repository, not by directory presumption.**

| searched name | where it was searched | disposition |
|---|---|---|
| `AMINDS_SMP` (every spelling: `AMINDS_SMP`, `-DAMINDS_SMP`, `smp=on`, `#ifdef AMINDS_SMP`) | `src/`, `tests/`, `tools/`, `releases/R05[34]*/tests`, `CMakeLists.txt`, `NEXT_BENCH_SITTING.md`, `docs/` | **read**: option and refusals `src/hal/rpi4/CMakeLists.txt:227-241, 573-575`; sources `:697-706`; banner `:345-357`; `main.c:22,2012,2813,2827`; tests that assert the default or configure with it: `tests/check_smp_release.sh` R18 (`:856-904`), `tests/check_smp_barrier.sh` B13 (`:1010-1072`), `tests/check_line_profile.sh` (`:393-417`). No run sheet, guide or README names a hash or probe recipe (`grep` of `docs/guides`, `NEXT_BENCH_SITTING.md`, `README*` for `AMINDS_BOARD_HASH`, `AMINDS_SUBSTRATE_PROBE=ON`: no hit) |
| `boot.S` and every check that reads it | `tests/check_smp_release.sh:632,1035,1076`; `tests/check_smp_barrier.sh:958`; `tests/check_substrate_probe.sh:38,243-261`; `tests/check_pmu_confinement.sh:3,24`; `tools/check_rpi4_boot_image.sh` | **read**; consequences in section 5 |
| `cpacr`, `cptr_el2`, `fpcr`, `FPEN`, `TFP`, `TCPAC` | `src/`, `tools/`, `tests/`, `releases/R053[3-8]*/docs` | **read**: the only writers are `smp_entry.S` (secondaries) and the probe (reads); core 0 never writes either (`grep` of `src tools tests CMakeLists.txt` outside the SMP and probe files: only `tools/check_rpi4_boot_image.sh` comments and `smp_layout.h` offsets) |
| `daifclr`, `daifset`, `msr daif` | `src/hal/rpi4` | **0 hits**: no code ever unmasks interrupts on any core [read] |
| `PM_RSTC`, `watchdog`, `reboot`, `kernel_main(` | `src/hal/rpi4` | **no reboot or re-entry path** in the HAL [read]: the once-only release (ADR-0074 D2.1) cannot be run twice |
| `R-SMP-FLIP`, `R-SMP-FP0`, `R-SMP-COMMENTS`, `R-SMP-MAPCOUPLE`, `R-SMP-ASYNC`, `R-SMP-DDI0487`, `R-PROBE-FRAGMENT`, `R-PROBE-L2CTL`, `R0510`, `R-BAR-*`, `E-LPROF`, `R-GNG-*`, `R-LAYOUT-LOTTERY`, `R-DN6` | `SMP_SUBSTRATE_MILESTONE_STATE.md`, `PLATFORM_INPUT_MILESTONE_STATE.md:128`, ADR-0074/0075/0076/0077 Registers | **read**, dispositions in section 8 |
| the Asynchronous exception masking tables (A/B/C) | DDI 0487 M.d, PDF pages scanned 7200-7290 for the heading and `context synchronization event`; pages 7247-7250 read | **read** (`docs/sources/ddi0487_md_d1_*`); table rows reconstructed by x/y position because no PDF renderer exists on this host (stated in `docs/sources/README.md`) |
| the shipped-image benchmark obligation | Roadmap v2.1 `:302`; ADR-0074 D1.5, A-Q3, Context 7.5 (G0 `releases/R0535_Secondary_Release/docs/gate0_research.md:559-577`); ADR-0075 Context 14; ADR-0077 D5 | **read**; the three statements disagree in what they ask for: section 4.1 |
| Francesco's "riduci al minimo le evidenze di boot" | `releases/R0497_Bench_Image_Short_Path/specs/bench_image_short_path.md:1-8` | **read** (it names "stampe, colori, scale, cavalcata delle valchirie" as the evidence to reduce) |

**Not read in full, with the reason (A-ii).** The Cortex-A72 TRM beyond the excerpts R0533-R0535 committed (nothing new is claimed from it; `CPTR_EL2`, `CPACR_EL1` and the `0x33FF` reset are cited from R0533's excerpts by path); the GIC documents (R0540 is not decided; nothing here uses them); `SCTLR_EL2.EOS` (bit 11) and the definition of "context synchronization event" for `ERET` were found at PDF p7222/p7223 (D1.4.4.1) but not extracted into a committed excerpt: the design below does **not** rely on `ERET` as a context synchronisation event, it adds an explicit `isb` (section 3.2); the BCM2711 peripherals document (no peripheral is touched).

**Family B (source weighting): where two statements could be set against each other.**

| claim | candidates | which governs, and why |
|---|---|---|
| `CPTR_EL3.TCPAC` on core 0 (would a core-0 write of `CPACR_EL1` / `CPTR_EL2` trap to EL3 and hang before the UART exists?) | (a) architecture: `TCPAC` resets UNKNOWN (`ddi0487_md_cptr_el3_tcpac.txt`, R0534); (b) A72 TRM reset values, `CPTR_EL2` = `0x33FF`; (c) board: the probe read `CPTR_EL2` = `0x000033FF` and `CPACR_EL1` = 0 at EL2 on core 0 (`releases/R0534_Substrate_Probe/tests/target/01-probe.log:70,72`); the same probe's reads are traps if `TCPAC` = 1: "EL2 accesses to the CPTR_EL2 or HCPTR, and EL2 and EL1 accesses to the CPACR_EL1 or CPACR, are trapped to EL3" | **(c) governs** (primary board observation of the very core and firmware; the TCPAC text covers reads *and* writes of both registers, so an untrapped read is an untrapped write). The residue is a firmware or `config.txt` change (R-PROBE-FWREV's trigger), after which a re-probe is the instrument |
| whether an idle shipped core is woken by interrupts | (a) R0535's D8.3 reading, graded [inferred] because the A/B tables were not extracted; (b) the tables, now read; (c) the board: `wk` constant at 3/2/1 for 185 s in K-SMP (`releases/R0535_Secondary_Release/tests/target/02-k-smp.log`: 37 status lines carry `wk=3/2/1`, last `t=185s`) | (b) and (c) agree and **replace (a)**: section 5 of this record |
| what the benchmark must carry | (a) Roadmap `:302`: "every step passes the Reference build's host verification and a board benchmark before it ships"; (b) ADR-0074 D1.5: the flip "must carry the in-image on/off measurement (R0536's handshake: "never across images")"; (c) G0 R0535 7.5: "a shipped-image benchmark of this change could not show anything" (layout lottery); (d) ADR-0077 D5: "the shipped-image benchmark (Roadmap `:302`) - a board benchmark that is Francesco's sitting" | **(a) and (d) govern what is owed**, the ratified texts; (b)'s measurement exists but measures the barrier (R0536's `cpl_k - cpl_OFF`), not the cores' release; (c) is the *limit* of any answer, not a reason to omit it. Section 4.1 |
| what "shipped" means | the Kickstart bench image Francesco sits; the plain image (no ROM); the hash image; the probe image | the Kickstart bench image is the one every sitting and `ratio` figure uses (R0532's sitting images, `NEXT_BENCH_SITTING.md`); the plain image is a bring-up/boot-check image; hash and probe are diagnostic. All four are built from the same CMake project, so the flip's default reaches the first two and is refused by the last two |
| core 0's FP state in the OFF opt-out | (a) A-Q3 (a): "core 0's FP/SIMD enable stays inside *SMP Substrate*, owned by the release that flips `AMINDS_SMP` on by default"; (b) Roadmap `:302`: "enabled on every core" | both are satisfied by gating the enable under `AMINDS_SMP`: with the substrate off there are no other cores, and "every core" is the set of cores the image runs. Offered as Q4, since a reader of (b) could ask for the enable in every build |

---

## 2. What "flip" means precisely (deliverable 1)

### 2.1 The option matrix after the flip [proposal, with the present state [read]]

| option | now | after | why |
|---|---|---|---|
| `AMINDS_SMP` | OFF (`CMakeLists.txt:227`) | **ON** | A-Q3 (a); ADR-0077 D5; Francesco's "Go per SMP Substrate" |
| `AMINDS_SMP_FAULT_TEST` | OFF (`:228`) | OFF | deliberately faults cores 2 and 3 (ADR-0074 D8.4); the sitting image only. Needs SMP: with SMP default ON `-DAMINDS_SMP_FAULT_TEST=ON` alone is now accepted |
| `AMINDS_SMP_BARRIER` | OFF (`:252`) | OFF | an instrument without a shipped consumer; ADR-0075 D1.1, D1.4: "K-BAR is a sitting image" |
| `AMINDS_LINE_PROFILE` | OFF (`:272`) | OFF | E-LPROF is a named, expiring exception in `src/machine/am_bus.c` and passes to *Components on Cores*' Gate 0 (ADR-0077 D5); a shipped image must not carry it (ADR-0076 D1.4) |
| `AMINDS_BOARD_HASH` | OFF (`:564`) | OFF; **configuring it with the default SMP ON stops** at `:573-575` | see 2.2 |
| `AMINDS_SUBSTRATE_PROBE` | OFF (`:181`) | OFF; **configuring it with the default SMP ON stops** at `:232-234` | see 2.2 |
| `AMINDS_ENGINE_PROFILE`, `AMINDS_VSYNC_PROBE`, `AMINDS_NO_MUSIC`, `AMINDS_LAYOUT=pin` | OFF / default | unchanged | not refused with SMP today and no check says they conflict. **[open for Gate 1]** `AMINDS_ENGINE_PROFILE` is a research image whose purpose is core 0's per-engine cycle profile compared with older profiles; to keep that series comparable it should be built with `-DAMINDS_SMP=OFF`, which nothing enforces. Not a refusal, a line in the run sheet |

The doc string at `CMakeLists.txt:227` ("OFF = byte-identical shipped images") and the comment block at `:210-220` ("OFF by default, and with it OFF the shipped images are BYTE-IDENTICAL ... Flipping the default is R-SMP-FLIP's") become false and are reworded by the release (comment-only, plus the one `OFF` -> `ON`).

**A hazard the flip creates [inferred from how CMake caches options].** A build directory configured before the flip has `AMINDS_SMP:BOOL=OFF` in its `CMakeCache.txt`; re-running `cmake` there keeps OFF. Every sitting recipe in the repository uses a fresh, named directory (`build-r05xx-...`), and the configure prints `R0535 secondary release: ${AMINDS_SMP}` (`:241`), so the effective value is visible; the sitting run sheet must say "fresh directory" and show that line.

### 2.2 The hash image and the probe image [read, then proposal]

**Does the flip break the hash images? Yes, as a configure.** `AMINDS_BOARD_HASH=ON` with `AMINDS_SMP` ON is a `FATAL_ERROR` (`CMakeLists.txt:573-575`: "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused - the hash image's capture is parsed by a tool (ADR-0070) and the [SMP] lines would corrupt it"). With the default ON, `cmake -DAMINDS_BOARD_HASH=ON ...` stops at configure with that message. The probe is refused likewise (`:232-234`, ADR-0074 m9: the probe clears `.bss` again at EL2). Nothing builds silently wrong: it stops.

**Is the stated reason still true? Partly not.** The tool is `tools/board_compare.sh`. It reads the capture with `tr -d '\r\000'`, takes provenance from the banner line by the regular expression `' board-hash=on id=\([^] ]*\)'`, and consumes only lines that begin `[BI]`, `[BK]` or `[BH]` (`awk ... /^\[BH\] / { flush_meta($0); next }`). A `[SMP]` boot line does not begin with those tags and a ` smp=on` token in the banner's bracket does not disturb the id regular expression [read]. So "the [SMP] lines would corrupt it" is, for the boot lines, **not what the parser does** [inferred; I did not run the tool on an ON capture]. What an ON hash image could still change is the thing the hash image exists to prove: that the board computes what the host computes, field by field. R0537's LT checks showed the host hash stream equal ON and OFF for the profile builds ("hash stream ON = OFF", `SMP_SUBSTRATE_MILESTONE_STATE.md:129`) but no board capture of a hash image with the substrate has been compared.

**Resolution options.**

| | what | proof it needs | cost |
|---|---|---|---|
| **(a) keep the refusal; build hash and probe images with `-DAMINDS_SMP=OFF`** [recommended] | nothing in the hash path changes; with the option OFF the image is the R0538 base's by hash (identity script, section 5) | a build recipe line; a refusal message that says what to type (`... pass -DAMINDS_SMP=OFF`) | one flag on two recipes; a forgotten flag is a loud configure error, not a wrong image |
| (b) lift the refusal | a hash image with the substrate | (1) a host proof that the hash stream is independent of the substrate (R0537's LT-style test on a hash build); (2) **a board hash-image sitting with `AMINDS_SMP` ON that `tools/board_compare.sh` passes over n fields** (R0522 compared 17,702); (3) the stale reason text in the refusal and in `check_smp_release.sh` R18 amended | a Francesco sitting for no consumer today; *Components on Cores* will need exactly this proof (the Oracle at epsilon = 0 with Denise on a core), so it belongs there |
| (c) compute the default (OFF whenever hash or probe is ON) | `if(AMINDS_BOARD_HASH OR AMINDS_SUBSTRATE_PROBE)` selects the option's default | none | a default that depends on other options is context-dependent behaviour: easy to get right, but it hides the fact that the image has no substrate; I rank it below (a) on No Magic (Manifest 7.2) |

### 2.3 What a default image prints [read, then proposal]

**What ON prints today** (R0535's capture, `tests/target/02-k-smp.log`): three boot lines `[SMP] core n: arrived arr_us=.. seen_us=.. el=.. midr=.. ... hyp=ABC`, each 554 bytes (the log shows them between `[BOOT] 4` and `[BOOT] 5`); one field ` smp=3/3 wk=3/2/1` (17 characters) on every Kickstart status line; ` WARNING smp: ...` latched only after a fault; one `FATAL` line only if core 0 faults; the banner token ` smp=on`. About 1.7 KB and 0.15 s of UART at 115,200 baud (ADR-0074 Consequences). ADR-0074 D1.5/D10 decided this for sitting images and said "No shipped image prints any of it" (D10); Francesco's Q3 "yes" (2026-10-09) was given on that premise. His instruction of 2026-09-24 asks to minimise "stampe, colori, scale, cavalcata delle valchirie" - the boot evidence - "per contenere i tempi dei test su RPi4" (R0497 spec). The flip changes the premise.

**Options** [proposal]:

| | boot | status line | WARNING / FATAL | cost |
|---|---|---|---|---|
| A. unchanged | 3 detailed lines | ` smp=a/3 wk=..` | as today | no code; 3 long lines in every boot |
| **B. compact nominal, detail on deviation and in research images** [recommended] | one line when all three cores arrive at EL2 with `fp=ok join=ok stk=ok` (e.g. `[SMP] cores 1-3 released, joined 3/3, fp ok; core 0 fp ok`); the three detailed lines only if any core deviates, and always in `AMINDS_SMP_FAULT_TEST`, `AMINDS_SMP_BARRIER`, `AMINDS_LINE_PROFILE` images (their captures and checkers parse them) | ` smp=3/3 wk=3/2/1` kept (17 characters; the wake counter is the only continuing evidence that the cores stay idle, and it costs nothing) | as today | a new grammar rule and unit-test seam for the compact line; `smp_rpi4.c` prints in two forms |
| C. silent on success | nothing | nothing | as today | the evidence that the substrate is on disappears from the shipped boot; the banner's ` smp=on` stays |

B costs one line where today's ON costs three of the largest in the boot, keeps what a regression needs (a missing core is loud), and leaves the research images' grammar untouched. The choice between A, B and C is Francesco's (Q3).

**The banner.** ` smp=on` stays in the configuration string for ON images (ADR-0057 D2: "every image announces its name"); an OFF image prints nothing new, which is what keeps it byte-identical.

**Core 0's vectors and the `FATAL` line** (ADR-0074 D6.5) become part of every default image: a core-0 fault that used to hang silently now prints one `[SMP] FATAL core 0 ...` line and halts. Same outcome (the board stops), now named. Disclosed in ADR-0078.

---

## 3. Core 0's FP/SIMD enable (deliverable 2)

### 3.1 State, as found [read]

Core 0 at EL2 on this card and firmware (`releases/R0534_Substrate_Probe/tests/target/01-probe.log:70,72`): `[SUBSTRATE] cptr_el2=0x000033FF`, `[SUBSTRATE] cpacr_el1=0x00000000`; `HCR_EL2` = 0 (so `E2H` = 0 and `TGE` = 0), entry EL = 2 (`[BOOT] 1-2 ... firmware entry EL=2`). `0x33FF` has bit 10 (`TFP`) clear and bit 31 (`TCPAC`) clear. On cores 1-3 the same two registers read `cptr_el2=0x000033FF/0x000033FF cpacr_el1=0x00000000/0x00300000` before/after `smp_entry.S` steps 11-12, `fpcr=0x00000000 fp=ok` (`02-k-smp.log`).

### 3.2 The exact change [proposal; the arithmetic is the project's own pattern]

Where: `boot.S`'s EL2 path, after the `MDCR_EL2` clear (`boot.S:99-101`) and before `SCTLR_EL1` is set (`:106`), because both controls are EL2-owned and "can only be done before the drop" (the comment at `:77-80` says that of `cnthctl_el2`; `:90-92` of `mdcr_el2`). Everything inside `#ifdef AMINDS_SMP` (proposal Q4).

| # | action | register / value | basis |
|---|---|---|---|
| 1 | read, clear bit 10, write | `CPTR_EL2.TFP` = 0 | `ddi0487_md_cptr_el2_tfp.txt` (R0535): "This control does not cause execution of any instructions to be trapped."; resets UNKNOWN [read]. The write is a read-modify-write: the RES1 bits that make `0x33FF` stay as read. On this firmware it writes back `0x33FF` |
| 2 | read, OR `3 << 20`, write | `CPACR_EL1.FPEN` = `0b11` | `ddi0487_md_cpacr_el1_fpen.txt`: "This control does not cause execution of any instructions to be trapped."; resets UNKNOWN [read]. Written **at EL2**, as `smp_entry.S` step 12 does (ADR-0074 D5.2): the `MSR CPACR_EL1` pseudocode traps an **EL1** write to EL2 when `CPTR_EL2.TCPAC` is 1, and an EL2 write to EL3 only when `CPTR_EL3.TCPAC` is 1 (`ddi0487_md_cpacr_el1_msr.txt`) [read]; `CPTR_EL3.TCPAC` is observed 0 on this core (section 1, Family B) |
| 3 | `isb` | - | the write must be effective before anything that depends on it. `eret` is a context synchronisation event only if `SCTLR_ELx.EOS` is 1 (DDI 0487 D1.4.4.1, PDF p7222: "If the Effective value of SCTLR_ELx.EOS is 1, the exception return is a Context synchronization event"); the observed `SCTLR_EL2` = `0x30C50830` has bit 11 set, which is `EOS` as I remember the layout [hypothesis: the bit position was not extracted]. One explicit `isb` costs nothing, once, and relies on neither |

Seven instructions, 28 bytes: `mrs/bic/msr` (3) and `mrs/orr/msr/isb` (4). Scratch register `x0` only (it is dead there: `boot.S:99` already reuses it); `x19` (the entry EL) is not touched; the logical immediates `1<<10` and `3<<20` are encodable. Result on this firmware: `CPACR_EL1` 0 -> `0x00300000`, nothing else changes [inferred from section 3.1 and from the three secondaries' identical read-back].

**If the core entered at EL1** (`boot.S:67-68`: `cmp x19,#2; b.ne at_el1`) the EL2 path is skipped and nothing is enabled. That is not this platform (`firmware entry EL=2` in every capture) and the proof below would report it (`fp0` not ok).

**The proof, on the silicon [proposal].** At EL1, after the drop, `smp_rpi4_core0_vectors()` (`smp_rpi4.c:361-364`, called before `mmu_enable`, `main.c:2813-2816`) gains `mrs xN, fpcr` after `VBAR_EL1` is written: an FP register access that both `FPEN` and `TFP` trap, as R0535's secondaries prove (ADR-0074 D5.3). With the core-0 vectors already installed, a failure is a named `FATAL` (EC `0x07`) rather than a silent hang. The result is reported in the one boot line (option B) as `fp ok`. No new call site in `main.c` (R7 stays as it is). If `CPTR_EL3.TFP` were set the access would trap to EL3 and hang with no output (ADR-0074 D5.3, [inferred]); that is the residue the Gate 4 sitting exists to observe.

### 3.3 Is `-mgeneral-regs-only` untouched? Does the enable change any generated instruction? [read, then inferred]

- No compiler flag, C source or linker input changes with the enable. `-mgeneral-regs-only` is in `add_compile_options` (`CMakeLists.txt`, cited by ADR-0074 Context 7) and stays "until *SIMD Paths*" (R0533 Q3, `releases/R0533_SMP_Substrate_Gate0/R0533_SMP_Substrate_Gate0.md:100`). The enable is a **hardware state change in the EL2 prologue**; it is not an input to cc1.
- The image does change in two ways that are not about instruction selection: `.text.boot` grows by 28 bytes (so every later symbol moves, `link.ld` places `.text.boot` first), and the default image gains the SMP units. Both are address and layout changes. The instructions of every C-compiled function are the compiler's output for the same sources and flags, so they are the same **modulo address-dependent operands** (`adrp`/`add` pairs, literal pools, branch displacements across the moved boundary) [inferred; compilers are deterministic functions of their inputs].
- **What Gate 3 can check mechanically** [proposal]: build the same configuration with the gated hunk and without it (`-DAMINDS_SMP=ON` against a scratch tree that lacks the hunk); disassemble both; compare, per symbol other than `_start`/`primary_core`, the instruction stream with addresses and `adrp`/`add`/literal immediates masked. Expected: equal. The existing static scan (below) and the compile-flag files (`flags.make` of the two builds equal) are the other two legs.

### 3.4 What the enable removes: a guard [read, then inferred]

Before the enable, any FP or SIMD instruction that reached the image would trap at runtime (the project's "CPACR_EL1 is never configured" premise, `tools/check_rpi4_boot_image.sh:41`). After it, such an instruction **executes silently**. The compiler guarantee covers C only; hand-written assembly (`boot.S`, `smp_entry.S`, `smp_bar_worker.S`) is covered only by the scan.

### 3.5 The scan's mnemonic list is partial [read, inferred]

`tools/check_rpi4_boot_image.sh:104-112` matches `^(fmov|fadd|fsub|fmul|fdiv|fcvt)\b`, `\b(ldr|str)[[:space:]]+[qds][0-9]` and `\bdup[[:space:]]+v[0-9]`. It does not name `movi`, `eor v`, `ld1`/`st1`, `fcmp`, `scvtf`, `fneg`, `fabs`, `fsqrt`, `umov`/`ins` or `ldp/stp q`. [inferred] A vector instruction outside that list passes the scan today and is caught only by the runtime trap, which the enable removes. **Proposal for Gate 1:** replace the list by a rule over operands (any `v0-v31`, `q0-q31`, `d0-d31`, `s0-s31`, `h0-h31`, `b0-b31` register token in an instruction other than the `mrs/msr` of `fpcr`/`fpsr`/`cpacr_el1`/`cptr_el2`), with a mutant per class; the check's header sentences (`:41`, `:100-104`, `:111`) restated ("core 0's `CPACR_EL1` is still never configured" is false in the default image). This is a guard weakened by the release, so the release strengthens it; I judge it inside the release's scope (a precondition of making the enable safe), and Q4 asks.

### 3.6 The comments to reword (R-SMP-COMMENTS) [read; the wording is proposal]

| # | where | what it says now | what it must say | kind of edit |
|---|---|---|---|---|
| 1 | `boot.S:5-11` | cores 1-3 "are independently re-checked and parked here via MPIDR_EL1 rather than relying on the firmware's own undocumented spin-table parking behavior ... correct standalone regardless of what the firmware does" | the park loop remains what any core that reaches `_start` does; in `AMINDS_SMP` images core 0 then *releases* cores 1-3 from the firmware's spin table (a hypothesis-grade protocol confirmed on the board by R0535, ADR-0074 D2) | comment only; invisible to the assembler (the preprocessed token stream is unchanged), visible to R8 and B12's byte equality |
| 2 | `releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md:20-24` | a future release "would replace this parking loop with real spin-table wakeup logic, not remove it" | the loop was kept and the wake-up added beside it (ADR-0008 Amends 1 already says so) | R0123 is frozen: **annotate in place**, as ADR-0072 A2 and ADR-0074 did for `pmu_instrument.md`, do not rewrite |
| 3 | `smp_entry.S:214-215` | the fault image's 2 s wait lets "the boot lines and the first status lines" out first | the first status line already carries the WARNINGs; the 2 s lets the `[SMP]` boot lines and the Kickstart stage's first lines out (R0535 Gate 4 F3, `gate4_board_sitting.md` section 6) | comment inside `#ifdef AMINDS_SMP_FAULT_TEST` |
| + | `tools/check_rpi4_boot_image.sh:41,100-104,111`; `CMakeLists.txt:210-220,227` | "CPACR_EL1 is never configured", "OFF = byte-identical shipped images", "Flipping the default is R-SMP-FLIP's" | restated | comment / message text |

### 3.7 R-PROBE-FRAGMENT [read; inferred]

Its deletion trigger is "this milestone's closure audit, or the first release whose `boot.S` change would have to edit the fragment" (ADR-0074 D11). The fragment is the `#ifdef AMINDS_SUBSTRATE_PROBE` block at `boot.S:37-66`, above `cmp x19,#2`. The enable goes below it, inside the EL2 path; the comments at `:5-11` are above it. **The trigger does not fire** [inferred]. Because the new hunk is gated by `AMINDS_SMP` and the probe is refused with SMP ON, `tests/check_substrate_probe.sh` R6/R6b (which preprocess `boot.S` without `AMINDS_SMP` and compare with `releases/R0534_Substrate_Probe/tests/host/boot_S_baseline.pp`) keep passing unedited [inferred: `-E -P` drops comments and the gated hunk]. Were the hunk **not** gated, R6's baseline would have to be re-cut (R0535 G0 7.5 (B) said the same). The probe becomes buildable only with `-DAMINDS_SMP=OFF` (section 2.2); that is a usability cost on the instrument R-PROBE-FWREV's trigger needs, and the closure audit decides keep or delete.

---

## 4. The shipped-image benchmark (deliverable 3)

### 4.1 What is owed, and what cannot be shown [read]

Three ratified statements, which do not ask for the same thing:

1. Roadmap v2.1 `:302`: "every step passes the Reference build's host verification and a board benchmark before it ships".
2. ADR-0074 D1.5: the flip "must carry the in-image on/off measurement (R0536's handshake: "never across images")". R0536 built an in-image on/off, but of the **barrier** (workers signalled or not, with two OFF classes as the A/A control); its OFF class still has the workers released and waiting. `SMP_SUBSTRATE_MILESTONE_STATE.md:279` records that "the in-image on/off measurement now exists (`cpl_k - cpl_OFF`: 731-733 cycles a line at k = 1, 856-913 at k = 3)": that is the cost of signalling, not of releasing.
3. ADR-0077 D5: "the shipped-image benchmark (Roadmap `:302`) - a board benchmark that is **Francesco's sitting**".

**There is no in-image control for "cores released" against "cores not released"**: the release is a one-shot at boot (`smp_rpi4_release_all`, once only, ADR-0074 D2.1) and there is no runtime input on the board that could skip it. What exists about the idle cores' cost: R0535's cross-image bound (**+0.0 points of `ratio`, -0.12 % `cyc/inst`**, `gate4_board_sitting.md` section 7) at `ratio` 100, where a paced image hides any cost in the governor's busy poll; R0536's A/A noise (positional effects up to +-4,000 cycles a line, window by window); the shadow barrier's whole cost 0.76-0.95 % of the real-time line. None is a measurement of the shipped image on a phase where the board is below real time.

### 4.2 Design [proposal]

**Arms.** S = the shipped image before the flip: the Kickstart bench built from the R0538 base (`2f9bf3c6`), or from HEAD with `-DAMINDS_SMP=OFF` once the identity script has shown the two are byte-identical by hash. F = the shipped image after the flip: the same configuration at HEAD with the default. Equal-length image names (`r0539-bench-s`, `r0539-bench-f`), so that `.rodata` does not shift by the name's length. Same ROM, same card, same firmware (R-PROBE-FWREV's inputs recorded: `start4.elf` date, no `armstub*.bin`).

**Workloads: where the board is below real time** (a paced phase hides a cost in the governor's wait; R0535's own reading, `gate4_board_sitting.md` section 7 point 2). *State of the Art* (`ratio` about 83) to `t=180s`; *Capricorn One* (the `$2000` phase, `t` 185-200 s, `ratio` about 75-77) to `t=205s`: the same stop times as R0537's sitting, so the phases are already characterised. *Workbench 1.3* (`ratio` about 84-88) is optional: it is the lightest on Denise and adds two boots. **Boots:** S F F S (order chosen so that the board's warm-up, `temp_mC` 28 -> 49 degrees C over R0535's three boots with `throttled` 0 throughout, cannot favour one arm), with the SD card's disk swapped between titles: four boots for two titles (about 25 minutes at `t` = 180/205 s, which run slower than wall time), six for three. Deterministic machine: repeating a boot of the same image adds almost nothing (R0537: the two *State of the Art* boots agree to 5 cycles a line in `D-bar`), so no repeats.

**Instrument.** Nothing new on the board: the Kickstart `pmu:` field on every 5-second window (`inst`, `cyc`, `brmis`, `brpred`, `l1d`, `ipc_x100`) plus `ratio`, `throttled`, `temp_mC`, `smp=`/`wk=`, `aw: fields=`. A host script (`flip_sitting_rule.py`, with `--selftest`, in R0539's own `tests/host/`, following `lprof_sitting_rule.py`) reads the captures, aligns the two arms **by Amiga time** (the `t=` label), not by window index, because a slower arm reaches the same `t` in more windows, and reports per phase: `ratio`, cycles per Amiga field (`cyc` over `fields`, which does not depend on pacing), `inst` per field, `brmis` per field.

**Pass rule, pre-declared at Gate 1 and ratified before the sitting** (Francesco's A-Q, as R0538's method was). Thresholds are R0535 P6's, which he accepted as the "no candidate effect" line (1 point of `ratio`, 2 % of `cyc/inst`), applied now as a rule rather than a recording:

| tier | condition on the heaviest windows of each title | outcome |
|---|---|---|
| 1 | F - S: `ratio` within 1 point and cycles per field within 2 % | PASS: no candidate effect; the flip ships |
| 2 | outside tier 1, **and** the difference is covered by the change in `brmis` priced at R0460's declared 10 to 20 cycles a mispredict, with `inst` per field and `l1d` per field unmoved (R0532 A2's P3 reading) | layout signature: **the numbers go to Francesco** with the attribution; he decides to accept the cost knowingly or to refuse the flip. The session never accepts a tier-2 result on its own |
| 3 | outside tier 1, not covered by tier 2 | a candidate real effect of the idle cores or of the enable: **stop**; build F' (below); Fable (`gate-deep-investigation`) for the finding |

Why tier 2 is not a pass: the lottery is a standing 6.3 % either way (R0460: "the ~6.3 % image-level variance stands", `PLATFORM_INPUT_MILESTONE_STATE.md:128`), 6.3 % of a `ratio` of 76 is about 4.8 points, and the project's Historical-Fidelity priority puts real-time speed above convenience: a visible loss belongs to Francesco whatever its cause.

**F' (contingency, built only if tier 3 is reached) [hypothesis as to value]:** the flip image with a build-time `AMINDS_SMP_HOLD` that returns from the release before releasing, everything else equal. Same hot-path layout as F except one function in a `-fno-lto` unit; it isolates "cores released" from "layout moved". It needs a new option, a rule and a build, and is **not** built unless needed. A run-time version (a token over the UART) was considered and rejected as gold-plating.

### 4.3 What this benchmark can and cannot say [stated, not asserted]

It bounds the **total effect of the flip on the board's speed** on the two slowest phases, to the extent the layout lottery allows. It does not prove the idle cores cost nothing (R0535 said the same). It is the benchmark Roadmap `:302` and ADR-0077 D5 ask for; it is not the in-image measurement ADR-0074 D1.5 describes, and section 4.1 says why that one cannot exist.

### 4.4 The sitting [Francesco alone, CLAUDE.md]

Gate 4. Run sheet in `NEXT_BENCH_SITTING.md` at Gate 3 (the sitting is owed at that point, as R0535-R0537's were). The session stops and hands off at that step. The captures are checked by `check_log_grammar.sh` in the form of R0535-R0537's (R0532's lesson: a capture with a lost byte is repeated, not repaired).

---

## 5. Identity and tests (deliverable 4)

### 5.1 What stays byte-identical [inferred unless noted; to be shown by hash at Gate 3]

| object | after R0539 | why |
|---|---|---|
| plain and Kickstart-bench images built with **`-DAMINDS_SMP=OFF`** | **identical by hash to the R0538 base** (kernel8.img and ELF, at a fixed image name) | the boot.S hunk, the compact-print code and the status additions are all inside `#ifdef AMINDS_SMP`; comment edits do not reach the object; the CMake option default and text do not enter compile commands. This is why the hunk is gated |
| the hash image and the probe image (both with `-DAMINDS_SMP=OFF`) | identical to the base's, by hash | same |
| default plain and default Kickstart (ON) | **differ** from the base, and equal R0535's K-SMP configuration plus exactly: the boot.S hunk, the core-0 `fpcr` proof, and whatever Q3 decides about printing | declared |
| K-SMP-FAULT, K-BAR, K-LP (explicit options) | **differ** from R0535-R0537's frozen images by the same hunk (the boot.S hunk is gated by `AMINDS_SMP`, which they all have) | declared; the frozen sitting images (`509263cd...` and the three K-LP kernels) are no longer rebuildable bit for bit, which matters to nobody: R0538 decided from captures, not images |
| `reference/`, `src/machine/`, `include/aminds/`, `mmu.c`, `mmu.h`, `link.ld`, `uart0.*`, `config.txt` | unchanged | nothing in the plan edits them (R-SMP-MAPCOUPLE: no `mmu.c` edit) |
| the Frozen Reference, the Perceptual Oracle, host `verify` | unaffected | host builds do not compile `src/hal/rpi4`; `check_reference_frozen.sh` must pass (it will) |

### 5.2 Tests that assert the old default, and how each is amended [read; the amendments are Gate 3's]

The rule (CLAUDE.md): an older release's assertions are amended where they live, in the old release's file, when a ratified rule changes; new tests go in `releases/R0539_SMP_Flip/tests/`.

| script / rule | what it asserts now | why it fails after the flip | amendment [proposal] |
|---|---|---|---|
| `tests/check_smp_release.sh` **R8** (`:625-644`) | `mmu.c mmu.h boot.S link.ld uart0.c uart0.h` equal the base `base_commit.txt` byte for byte | `boot.S` gains a hunk and three comments change | drop `boot.S` from R8's byte list; add a rule R30 in R0539's own file: `boot.S` preprocessed (`-E -P -x assembler-with-cpp`) **without** `AMINDS_SMP` equals the R0538 base's; **with** it equals the base's plus exactly the declared seven instructions, at the declared position, and no other `msr`/`mrs` |
| `check_smp_release.sh` **R18** (`:856-904`) | `AMINDS_SMP` and `AMINDS_SMP_FAULT_TEST` are "options defaulting OFF"; the scratch configure "fault test without SMP" passes only `-DAMINDS_SMP_FAULT_TEST=ON` and expects the refusal | `AMINDS_SMP` now defaults ON; with SMP ON the fault-test-alone configure succeeds | `AMINDS_SMP` expected default ON, `AMINDS_SMP_FAULT_TEST` OFF; that configure gains `-DAMINDS_SMP=OFF`; the probe and hash configures that pass `-DAMINDS_SMP=ON` explicitly remain valid; add configures with the **default** and the probe / hash (expect the refusal) and with `-DAMINDS_SMP=OFF` and the probe / hash (expect success) |
| `check_smp_release.sh` R7, R24, R26, R29 | call sites; guard texts; the four copied constants read from `boot.S`; PMU registers named only in the allowed files | R7 unchanged if no new `main.c` call (the `fpcr` proof lives inside `smp_rpi4_core0_vectors`); R26 reads `boot.S` through `strip_comments`: the hunk adds no matched pattern | none expected; Gate 3 confirms by running them |
| `tests/check_smp_barrier.sh` **B11, B12, B13** (`:950-1072`) | B11: the edited files "have no removed line" against R0536's base commit; B12: `boot.S`, `check_smp_release.sh`, `check_pmu_confinement.sh`, ... equal the base; B13: `AMINDS_SMP_BARRIER` defaults OFF and its scratch configures are refused, among them "without AMINDS_SMP" (`-DAMINDS_SMP_BARRIER=ON` with the ROM, no `-DAMINDS_SMP`) | the option line `OFF` -> `ON` is a removed line (B11); `boot.S` and `check_smp_release.sh` differ (B12); the "without AMINDS_SMP" configure now succeeds (B13) | an explicit, closed R0539 exception list in each rule (as R0537 did with `R0537_EXC` for `am_bus.c`), not a moved base: the removed line is exactly the `AMINDS_SMP` option line, the changed files are exactly `boot.S` and `check_smp_release.sh`; the "without AMINDS_SMP" configure gains `-DAMINDS_SMP=OFF` |
| `tests/check_line_profile.sh` **LP5** (`:440-475`) and **LP4**'s configures (`:393-417`) | LP5: `CMakeLists.txt` has no removed line against R0537's base commit; LP4: six scratch configures refused, among them "without AMINDS_SMP" (`-DAMINDS_SMP_BARRIER=ON` + ROM + profile, no `-DAMINDS_SMP`) | same two reasons | same closed exception; the "without AMINDS_SMP" configure gains `-DAMINDS_SMP=OFF` |
| `tests/check_substrate_probe.sh` R6/R6b, R7 | `boot.S` (probe macro undefined) token-identical to `boot_S_baseline.pp`; an OFF configure does not name the unit | R6 passes unedited if the hunk is gated; R7's configure is the default one and does not enable the probe | none expected |
| `tests/check_pmu_confinement.sh` | PMU registers only in the allowed files | the hunk names no PMU register | none |
| `tools/check_rpi4_boot_image.sh` | the FP/SIMD scan and its prose | prose false; the list partial (3.5) | text; the scan rule widened with mutants |
| R0535-R0537 `offbuild_identity.sh` (`tests/host/`, not in ctest) | the OFF-default images equal their base; K-BAR rebuilt equals the frozen `509263cd...` | they build "plain" and "kickstart" with no option (now ON) and compare to a base that was OFF | these are release-local evidence scripts bound to their `base_commit.txt`; **not amended**: R0539 has its own `offbuild_identity.sh` recording the R0538 base and checking the OFF builds and the declared diff of the ON ones |
| the mutation runners `mutate_smp.sh`, `mutate_smp_bar.sh`, `mutate_lprof.sh` | 54 / 79 / 61 mutants each killed | an amended rule needs its mutants | each amended rule keeps its mutants and gains one for the new clause |

### 5.3 New tests of R0539 (in its own `tests/host/`) [proposal]

T1 `offbuild_identity.sh`: record at the base, check OFF-identity and the declared ON diff. T2 `boot.S` structure (R30 above). T3 FP-neutrality: compile-flag equality, widened scan, per-symbol masked instruction streams (3.3). T4 option matrix by scratch configures (default, `-DAMINDS_SMP=OFF`, probe/hash with and without). T5 grammar of the compact boot line (if Q3 = B) and its unit test through the existing seams. T6 `flip_sitting_rule.py --selftest` and its mutants. T7 `verify` (Release) and `check_reference_frozen.sh`.

---

## 6. The asynchronous-exception tables, read (closes R-SMP-DDI0487's remaining part)

`docs/sources/ddi0487_md_d1_22_irq_fiq_masking.txt` and `..._d1_24_serror_masking.txt`. The configuration of an idle shipped core: `SCR_EL3.NS` = 1, `.RW` = 1, `.IRQ` = `.FIQ` = `.EA` = 0 (the stub's `SCR_VAL = SCR_RW | SCR_HCE | SCR_SMD | SCR_RES1_5 | SCR_RES1_4 | SCR_NS`, `verify_stub_fc0e73c_r0535.sh:23` - **[hypothesis: S3]**, hypothesis-grade as a source, supported on the board by core 3's `hvc` reaching EL2 (`HCE` = 1)); `HCR_EL2.TGE` = 0, `E2H` = 0, `IMO` = `FMO` = `AMO` = 0 (core 0 read 0, then `RW` is ORed in; the secondaries write `RW` alone, ADR-0074 D3 step 8); `PSTATE.{D,A,I,F}` all masked at EL1 (`SPSR` `0x3C5`) and never unmasked (no `daifclr`/`msr daif` anywhere in `src/hal/rpi4`).

| exception | row | executing at EL1 | executing at EL2 | reading |
|---|---|---|---|---|
| physical IRQ, FIQ | Table D1-22, `NS`=1 `IRQ/FIQ`=0 `RW`=1 `TGE`=0 `IMO/FMO`=0 | **B** (subject to `PSTATE.{I,F}`) | **C** (not taken regardless of the mask) | at EL1 with `I`,`F` = 1 the interrupt is masked, not taken; at EL2 (the secondaries' arrival sequence, DAIF masked) the target EL1 is lower than the current EL: "the interrupt is masked" (D1.4.6.4) |
| physical SError | Table D1-24 first row, `EA`=0 `TGE`=0 `AMO`=0 | **B** (subject to `PSTATE.A`) | **C** (not taken, remains pending) | masked by `A` = 1 at EL1: invisible; pending at EL2 |

R0535's D8.3 rule for a WFE wake-up is "marked as B ... and the corresponding PSTATE mask bit is 0, or marked A" (`ddi0487_md_d1_7_event_register_sev.txt`, R0535). Neither holds: no A anywhere, and every B has its mask bit at 1. **So a physical interrupt or SError is not a WFE wake event for an idle shipped secondary**, and the previously [inferred] reading is now [read] for the mask part and still [hypothesis] for the `SCR_EL3` bits. The board agrees: `wk` stayed 3/2/1 for 185 s. This also means **R-SMP-ASYNC's disclosure stands unchanged**: an asynchronous abort on any core stays invisible while `A` = 1; the flip makes that true of every shipped image, as it already is of core 0.

---

## 7. Model, dependency analysis (rule 10 and rule 13)

**Dependency analysis.** R0539 touches: the default of one CMake option (and the two refusals' messages); `boot.S` (a gated EL2 hunk, three comments); `smp_rpi4.c` (the core-0 proof inside an existing function; the compact print if Q3 = B); `smp_entry.S` (a comment); `tools/check_rpi4_boot_image.sh`; five `tests/` scripts and their mutation runners; the run sheet. It touches no model file, no `mmu.c`, no `link.ld`, no new inter-core protocol, no new register that has not already been written on another core in this project, no new mechanism.

**Is core 0's FP enable "genuinely new ... CPU state" (rule 13)?** It is CPU state on the shipped boot path, and the harm of a mistake is a silent hang before the UART exists (`boot.S:90-92`: "a trap here would hang with no output"). But the *mechanism* is `smp_entry.S` steps 11-12 and the proof of step 15, implemented, reviewed blind by Opus (R0535 Gate 2), and observed on cores 1-3 (`fp=ok`, `cpacr_el1` read back `0x00300000`); core 0's `TCPAC` is observed 0; the write is three instructions of the same shape as the three EL2 read-modify-writes already in `boot.S` (`hcr_el2`, `cnthctl_el2`, `mdcr_el2`), the last of which R0460 added as an ordinary release. Rule 11 gives Sonnet "a direct reference handler to derive the specification from": there is one. **Decision: no escalation. Gates 1-5 on Sonnet.**

**The case against, so that it is on the record.** The reasons to escalate would be (a) rule 3 calls a release with new CPU state a singleton and R0535 was escalated for FP enable on the secondaries; (b) a mistake here is unrecoverable without the card; (c) the default flip is a Manifest 6.3 act. Answers: (a) R0535 introduced the mechanism, R0539 reuses it; (b) the Gate 4 sitting is exactly the observation, the fallback is a build with `-DAMINDS_SMP=OFF`, and the previous image stays on the card; (c) 6.3 asks for Francesco's ratification, not for a larger model. If he reads core-0 CPU state in the shipped path as new, the only policy-conform alternative is Opus for Gates 2-3 together (rule 13 does not split them) and the Gate 2 reader stays blind.

**What would change the decision (rule 13's second bullet, a documented Gate 3/4 finding, for `gate-deep-investigation` / Fable):** the board hangs or traps on core 0 at the new hunk (a `CPTR_EL3.TCPAC` or `TFP` surprise), the `fpcr` proof reports `FATAL` EC `0x07`, or `cpacr_el1` on core 0 reads other than `0x00300000` where the design predicts it. **For the Gate 2 blind reader** the brief should name: the EL3 trap exposure (the reader attacks section 1 Family B), the partial scan (3.5), the R8/B12/B11 exception lists (the amended rules must not become vacuous), and the hash/probe decision.

---

## 8. Register dispositions (proposed; the register is Francesco's to ratify through the ADR)

| row | disposition at R0539 |
|---|---|
| **R-SMP-FLIP** | closes at the freeze if Gate 4's tier is 1 (or 2 accepted by Francesco) |
| **R-SMP-FP0** | closes at the freeze: core 0's enable delivered; the Roadmap `:302` item "the FPU and SIMD unit enabled on every core" is met for the images that run the substrate; Roadmap named, not edited |
| **R-SMP-COMMENTS** | the three comments reworded (3.6); closes |
| **R-SMP-MAPCOUPLE** | stays OPEN; its weight changes: the **shipped** images now depend on `mmu.c`'s map (the `0xC0` Normal WB Inner-Shareable block, `g_level1[64]` invalid, `VA_BITS` 39, cacheable walks); the trigger (the first later `mmu.c` edit) is unchanged |
| **R-SMP-ASYNC** | trigger as written ("the release that unmasks interrupts on secondaries (R0539)") does not fire - R0539 unmasks nothing. Proposed: owner = the first release that unmasks an interrupt on any core (R0540 if the GIC is built, else *Components on Cores*); Q7 |
| **R-SMP-DDI0487** | closes (the A/B tables are read, section 6) |
| **R-PROBE-FRAGMENT** | trigger not fired (3.7); the closure audit decides keep or delete. R0539 requires the probe to build with `-DAMINDS_SMP=OFF` and its checks to pass unedited |
| **R-PROBE-L2CTL** | carried to *Components on Cores*' Gate 0 (Q8): the flip touches no L2 control register |
| **R-BAR-*, R-LPROF-*, E-LPROF, R-GNG-*, R-DN6, R0510** | unchanged; none is touched. E-LPROF and the barrier/profile options stay OFF-default and are handed to *Components on Cores*' Gate 0 as ADR-0077 decided |
| **R-LAYOUT-LOTTERY** | gains one reading (the tier-2 attribution) |
| **R-SMP-PREFETCH, R-SMP-LOADADDR, R-PROBE-FWREV** | unchanged; the sitting records the firmware inputs |

---

## 9. Questions for Francesco

**Q1 - What the flip covers.** `AMINDS_SMP` becomes default ON for every image of the board project; `AMINDS_SMP_FAULT_TEST`, `AMINDS_SMP_BARRIER`, `AMINDS_LINE_PROFILE` stay OFF-default. Yes? **Recommendation: yes.** Reason: A-Q3 (a) and your "Go per SMP Substrate" put the substrate into the shipped images; the three research options have no shipped consumer (ADR-0075 D1.4, ADR-0076 D1.4) and E-LPROF must not ship. The plain image gets the substrate too; one default is simpler than two.

**Q2 - The hash and probe images.** Keep their refusal of the substrate and build them with an explicit `-DAMINDS_SMP=OFF`; lift the refusal later, in *Components on Cores*, with a hash-image sitting that `board_compare.sh` passes? **Recommendation: yes, keep.** Reason: the hash image's job is to prove the board computes what the host computes; nothing in this release needs it with cores, *Components on Cores* will, and the proof for lifting is a board sitting of yours that today has no consumer. A forgotten flag stops at configure.

**Q3 - What a default image prints.** (A) as today: three long `[SMP]` boot lines and ` smp=3/3 wk=3/2/1`; (B) one short line on a nominal release, the three long lines only on a deviation and in the research images, the status field kept; (C) nothing on success. **Recommendation: B.** Reason: your "riduci al minimo le evidenze di boot" (2026-09-24) and the fact that your Q3 "yes" of 2026-10-09 was given while "no shipped image prints it"; B keeps the evidence that matters (a missing core is loud, `wk` is a free idle witness) and removes about 1.6 KB.

**Q4 - Core 0's FP/SIMD enable.** Seven instructions in `boot.S`'s EL2 path, **only in `AMINDS_SMP` images**, proved by an `fpcr` read at EL1 with the core-0 vectors already installed, and the boot-image scan widened to every FP/SIMD register operand (because the enable removes the runtime trap that guarded it). Yes? **Recommendation: yes, all three.** Reason: gating keeps every `-DAMINDS_SMP=OFF` image byte-identical to today's by hash (a proof that nothing else moved) and leaves R0534's probe baseline unedited; the enable is part of the substrate, and with the substrate off there are no other cores to match. The alternative, the enable in every build, widens the blast radius to the hash and probe images for no gain. The scan is a guard the release weakens, so the release strengthens it.

**Q5 - The benchmark.** *State of the Art* to `t=180s` and *Capricorn One* to `t=205s`, shipped-before against shipped-after, four boots in the order S F F S, the `pmu:` field, and the three-tier rule of section 4.2 (tier 1: 1 point of `ratio` and 2 % of cycles per field, your R0535 thresholds; tier 2: a difference explained by `brmis` goes to you, never accepted by the session; tier 3: stop). Three titles instead of two (six boots)? **Recommendation: two titles, this rule.** Reason: these are the phases where the board is below real time, so a cost can show; a paced phase hides it. No in-image control exists for the release as a whole (section 4.1), so a cross-image figure with the attribution is the honest form; a control image F' is built only if tier 3 is reached.

**Q6 - The ADR.** A new short **ADR-0078** (default, hash/probe, core 0's enable, output, benchmark rule; annotations to ADR-0074 D1/D5/D10, ADR-0057 D6.0, ADR-0008, ADR-0075/0076 D1.4, ADR-0077 D5) rather than an amendment A1 to ADR-0074? **Recommendation: ADR-0078.** Reason: it changes what the shipped images are (Manifest 6.3), amends five ratified clauses and has its own decisions to ratify; the permanent identifier is how ADR-0073 and ADR-0077 recorded decisions of this kind. An A1 to ADR-0074 works too and I will follow your choice.

**Q7 - R-SMP-ASYNC.** R0539 unmasks no interrupt on any core, so the row's owner ("the release that unmasks interrupts on secondaries (R0539)") has nothing to do here; the A/B tables confirm that masked interrupts are not wake events. Re-assign the row to the first release that unmasks an interrupt (R0540 if the GIC is built, else *Components on Cores*)? **Recommendation: yes.** Reason: leaving it on R0539 would close it without the thing it is about; nothing is lost.

**Q8 - R-PROBE-L2CTL.** `L2ECTLR_EL1` and `L2ACTLR_EL1` have never been read. Carry the row to *Components on Cores*' Gate 0 (the L2 under store traffic, which the tripwire measures) rather than read them in R0539 through a probe image and a sitting? **Recommendation: carry.** Reason: the flip writes no L2 control register and idle cores generate no L2 traffic of their own; a probe sitting would buy a number nobody uses until the tripwire.

**Q9 - R0540, the GIC.** Do you want the GIC (and a timer interrupt for R0510-B's vblank-aligned flip) **before** *Components on Cores*? **Recommendation: no; defer it there.** Reason: R0510-B's only consumer is the asynchronous flip, and your decision of 2026-10-02 was to wait for presentation on another core; a GIC release is new architecture (a new ADR, Opus Gates 2-3, a sitting) that also unmasks interrupts in the shipped image and reopens R-SMP-ASYNC, for a cosmetic band that stands disclosed. If you want the band gone sooner, say so and R0540 opens as the GIC; the closure audit then follows it.

---

## 10. What could not be verified

- **No build, no test, no hash was run** (Gate 0 writes no code): the byte-identity claims (5.1), "R6 passes unedited", "R7/R24/R26/R29 need no edit" and the per-symbol masked comparison (3.3) are [inferred] and are Gate 3's to show.
- **The Table D1-22 / D1-24 rows are reconstructed from text-box coordinates**; there is no PDF renderer on this host (`pdftoppm`, `mutool` absent), so the rows were not looked at as images. The geometry is unambiguous (one cell per column, 17 rows in D1-22) but the grade is [read] with that caveat.
- **`SCR_EL3`'s `IRQ`/`FIQ`/`EA` = 0 and `NS`/`RW` = 1** rest on the stub source (hypothesis-grade by ADR-0073) and on indirect board evidence (`HCE` observed, EL2 arrival). Not observable from EL2.
- **`SCTLR_EL2.EOS` = bit 11** was not extracted; the design does not depend on it (an explicit `isb`).
- **`CPTR_EL3.TFP`** on core 0 is unobserved (a trap would go to EL3 and hang); the secondaries' `fp=ok` is the evidence for cores 1-3 and the stub is one program for all cores [inferred]; Gate 4 is the observation for core 0.
- **Whether `tools/board_compare.sh` accepts an ON capture** was read, not run; no ON hash image exists to run it on.
- **The size of the layout effect of this specific change** (28 bytes of `.text.boot` plus about 23 KB of code) is unknown until Gate 4; R0535's cross-image bound (-0.12 % `cyc/inst` at `ratio` 100) is not evidence about the unpaced phases.
- **Wall time of the sitting** (about 25 minutes for four boots) is an estimate from R0537's stop times.
- **The mutant counts and the exact lines of the amended tests** are not fixed here; the amendments are described by intent.
