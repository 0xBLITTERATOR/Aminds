# ADR-0075 (R0536) — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent on **Opus 5.5** (rule 13), blind, on 2026-10-10 against Gate 1 at `85094a87`. Recorded verbatim (the reviewer has no Write tool).

---

**Model in force: Opus (Opus 5.5, `claude-opus-5-5`).** Gate Model Policy rule 13 applies: this release brings the first cross-core synchronisation primitive. I read the settings rather than assuming them. `/home/francesco/projects/Aminds/.claude/settings.json` holds a `permissions` block only. `~/.claude/settings.json` holds `modelSettings: {claude-opus-5-5: {effortLevel: high}}` and no `model`, `fallbackModel` or `effortLevel` key. The subagent frontmatter is `model: opus`. The Machine Timing design-phase override is closed and does not apply. I observed no fallback. The review is blind, against `main` at `85094a87`. It is a recommendation for Francesco's approval, not a gate-pass.

# Gate 2 Architecture Review: R0536 Barrier Instrument (ADR-0075, PROPOSED, revision 1)

## Verdict: FAIL (recommended). Re-attempt Gate 2 on a Gate 1 revision that closes BL-1 to BL-3.

Most of the release is well built:
- OFF-image identity holds by hash (I rebuilt all four configurations).
- The ordering rules O1–O7 are correctly drawn from DDI 0487.
- The lost-wake-up argument holds; I checked its chain on the PDF itself.
- The 17/49/12/61 counts are true.
- The departures from Gate 0 are stated and justified.

It cannot pass as drafted, for three reasons:
- **BL-1 is a correctness defect in the primitive itself.** In its own pipelined use (D7.2), core 0 rewrites the control payload while the worker may still be reading it. I reproduced this on the real code.
- **BL-2:** the classification Francesco is asked to ratify under §6.3 (D12.3) rests on a citation that does not carry it, and the Amends list contradicts itself about it.
- **BL-3:** the one new instruction R0536 puts in `smp_entry.S` is checked by no rule. R0535's rules "pass" on K-BAR only because they never read the K-BAR variant. A call on a secondary survives every rule.

BL-1 needs a design change: a new ordering rule and a new message layout. That is why I recommend a re-attempt rather than PASS WITH CONDITIONS. The re-attempt can be narrow: BL-1 to BL-3 plus conditions C1–C9.

## What I ran

- **Listings against the prototype.** I extracted SPEC §2.2–§2.4 (`smp_bar.h`, `smp_bar_worker.S`, `smp_bar.c`). They are byte-identical to `docs/prototype/gate1_scratch.patch`.
- **Builds.** I made two `git archive 85094a87` copies in my scratchpad (`g2base`, and `g2tree` with the patch applied) and built 11 images with the board toolchain:
  - plain `9983fa9c…` (609,028 B), Kickstart `01ad4fa8…` (891,956), K-SMP `697d1c3b…` (915,108), K-SMP-FAULT `358953eb…` (915,132): the `kernel8.img` **and** `.elf` hashes are equal base↔tree for all four, and match SPEC §4.2's prefixes.
  - K-SMP with the *State of the Art* disk: equal base↔tree.
  - K-BAR: 941,156 B, as stated.
- **Text-level OFF equivalence (B11 b).** I stripped every `#ifdef AMINDS_SMP_BARRIER` block from the five edited C/asm files; all five equal the base.
- **Existing checks on K-BAR.**
  - `tests/check_smp_release.sh` on the real K-SMP and K-BAR build directories: 30 rules, 0 failed on both (but see BL-3).
  - `check_pmu_confinement.sh`: PASS. `check_component_observation.sh`: rc 0 (R15 (f) and R18 hold). `check_substrate_probe.sh`: 19/0 (not in SPEC's list; minor note m7).
  - `tools/check_rpi4_boot_image.sh` on K-BAR: 40 PASS / 0 FAIL.
- **Objects.** `nm -S`: `g_bar_ctl`/`g_bar_dat`/`g_bar_ack` are 0x180 each and `g_bar_ring` is 0x80, all 128-aligned. The worker object is 748 B with 4 `str`, 1 `stlr`, 1 `ldaxr`, 2 `ldar`, 2 `wfe`, 2 `dmb`, 2 `mrs`. `bar_sev_publish` holds `stlr; dsb ish; sev`.
- **`verify_quotes.sh`:** 187 checks, "ALL QUOTATIONS PRESENT". I separately checked 22 key Arm quotations against the excerpts.
- **DDI 0487 M.d PDF** (pdfminer, `python3 -I`):
  - p336: B2.12.2. "Any successful write to the marked block by any other observer … is guaranteed to clear the marking", and the memory types for which a global monitor is guaranteed.
  - p343: B2.12.6, the event on Exclusive→Open.
  - p7265: D1.7.1.1, the Event Register set by the monitor's clearing; "completes immediately".
  - p7267: D1.7.1.4.
- **Two experiments of my own.**
  - A host harness that runs the real `smp_bar.c` and the real worker over pthreads (BL-1).
  - A mutant in K-BAR's `smp_idle` (BL-3).
  - An atomics probe with the project's flags (C1).
- **Not done:** host `verify`; the Debug configuration; nothing on the board.

## 1. What is genuinely new

1. **The first cross-core synchronisation primitive.** A star with epochs:
   - single-writer control and acknowledgement cells;
   - an `STLR` publish, a packed single-copy-atomic acknowledgement;
   - an `LDAXR`+`WFE` monitor wait on the secondaries.

   New CPU state in use: the exclusive monitor and the Event Register become a wake mechanism.
2. **A new class of shared memory.** Coherent barrier cells used with no cache maintenance, beside R0535's maintained records.
3. **The first time a second core reads machine memory** (the record ring), *while the bus process runs*.
4. **Code on a secondary beyond the idle loop**: a second assembly file.
5. **A per-sample, ISB-bracketed PMU read.**
6. **An in-image, field-interleaved A/B measurement method** (the period-8 schedule, with an A/A control).

## 2. Priority order (§7.3, with scanline determinism above it)

- **Historical Fidelity.** No model file changes. K-BAR's real-time cost lives in a sitting image only.
- **Architectural Correctness.** This is where BL-1 sits: the primitive's payload reuse.
- **Performance.** OFF images pay nothing (byte-identical).
- **Maintainability.** The constants are shared macros with `_Static_assert`s. The exceptions are C6 (untied widths) and m2 (untied prototypes).
- **Reproducibility / determinism.** Structurally argued (Q3 (a)), and sound in substance: reads by another core cannot change a value on coherent Normal WB memory. The structural proof has the BL-3 hole.
- No convenience-driven choice was found.

## 3. Boundaries

- **§14.2 Layer Responsibility: touched, and not named by the ADR.**
  - The worker reads `am_den_record_t`'s internals (Denise's entries and words, Paula's list) through raw offsets. That is a HAL-side observer bypassing the components' interfaces.
  - It is admissible only as a ratified instrument class. That is D12.3's question, which is Francesco's under §6.3 (see BL-2).
- **§14.3 No Leakage:** not touched (no model file changes).
- **§14.4 HAL:** the HAL gains no Amiga behaviour.
- **§15.6 State Ownership:** the record stays the bus process's. The worker only reads.
- **§16.2 Component Isolation:** `smp_bar.c` is testable through seams.
- **§16.3 No Hidden Coupling: touched.** The descriptor ties the worker to the record layout and to the host schedule's two-slot ring (C6). The g_bar_* cells are new global mutable state, listed as INFO by `check_component_observation.sh`, with the same precedent as `g_smp_rec`.
- **§4.4:** unaffected by construction, subject to BL-3.

## 4. ADR determination

An ADR is required (§7.5), and ADR-0075 is the right vehicle: a new primitive, a new memory class, and a HAL-boundary classification (§6.3). No *additional* ADR is needed. ADR-0075 must be revised as below, notably with a new ordering rule (BL-1) and a corrected D12.3 (BL-2).

## 5. The seven checks requested

**1. Memory model.**
- Publish/acquire (O1/O2), acknowledgement (O3), the `DMB` and `SEV` variants (O4/O5), timestamps (O7) and alignment are correct and carry their excerpts.
- The packed 64-bit acknowledgement stored last removes torn reads on the acknowledgement side.
- 128 B cells: correct against buddy-pair prefetch (see m4).
- Exclusives: the cells are `0xFF` Inner/Outer WB, Inner Shareable (`mmu.c:23,41`), which is the memory type B2.12.2 guarantees a global monitor for. The 64 B ERG matters for cost only, as D5.3 says.
- **O6 (no lost wake-up) is sound.** The chain is: LDAXR marks → any other observer's write clears the mark (B2.12.2) → the Exclusive→Open transition generates an event (B2.12.6) → the event sets the Event Register (D1.7.1.1) → WFE completes immediately (D1.7.1.1). It needs the memory-type precondition stated (C8).
- **The pipelined wait is broken on the control side: BL-1.**

**2. Determinism and the read of the real record.**
- The read cannot change a machine value. That is stated (D12.3, SPEC §5.5).
- The hook names no machine word: `watch.serial` belongs to the HAL-owned `am_line_watch_t` (`am_machine.h:557-560`), and R18 passes on the patched tree.
- Torn reads are stated as tolerated, but D12.5 overstates their visibility (C4).
- The classification is mis-cited (BL-2).
- A-Q2: option (a) is acceptable once D12.3 is honestly worded. Note that "R15 (f) holds unedited" is literally true only because R15 (f) checks names. The worker reads Paula's list by offset arithmetic, which is exactly R-IC-OBS-X (i)(viii) (C5).

**3. Measurement design.**
- Part A's 18 variants and the data check are sound. Each round's data differs, so a stale cell is detected.
- Part B's estimator has three unstated biases and a mis-claimed noise floor (C3).
- The 8-field void is balanced and sufficient (about 950 characters is about 82 ms, 4 fields or fewer).

**4. Identity.**
- Four OFF images are byte-identical, verified.
- All refusals are present. I verified R0535's board-hash refusal fires: R18's scratch configures ran.
- `am_pmu_rpi4_cycles_sync` is confined (the guard passes, no allow-list change).

**5. Amends completeness.** The eight annotation items match the ratified texts I opened. Gaps:
- ADR-0072 D9 is changed in meaning while the header calls it "named, not changed" (BL-2).
- R0535 spec I6, R-IC-OBS-X (i)(v)/(viii) and R-PRES-INSTR-CORES are unnamed (C5).
- ADR-0074 D1 and D9 are not changed in meaning. The milestone's standing constraints are respected.

**6. Verification.**
- Counts are true: 17 rules and 49 mutants (B1:2, B2:5, B3:3, B4:4, B5:2, B6:4, B7:2, B8:3, B9:4, B10:3, B11:3, B12:2, B13:5, B14:2, B15:3, B16:1, B17:1), plus 12 unit/live mutants, 61 in all.
- Holes: BL-3, C1 (B7 cannot kill M21/M22 with this toolchain), C2 (B3 does not pin its base registers).
- P1–P6 are falsifiable. P4's `ms` bound uses mismatched denominators (C4).
- The rules are consistent with Q4 and Q5 (one image; `r` re-read in the go/no-go image), apart from the note in m6.

**7. Departures from Gate 0.** All eleven are stated with reasons in SPEC §0: the period-8 schedule (0.3), the packed acknowledgement (0.2), Part A after the PMU begin (0.4). Two of the stated reasons are flawed:
- 0.11 rests on a vacuous pass (BL-3).
- 0.3's premise is partly mis-cited (BL-2 (b)).

## BLOCKING findings

**BL-1 — Core 0 rewrites the control payload while the worker may still be reading it. The primitive is unsafe in its own pipelined use.**
- **The race.**
  - `bar_shadow` publishes round p+1 (`bar_publish` stores `CMD`, `A0`, `TPUB` into line 1, then `STLR`s) **before** waiting for the acknowledgement of round p (`want = p[n] - 1`; SPEC §2.4).
  - The worker reads `TPUB` at the **end** of its round, after streaming the record: `bw_ack: … ldr x3, [x9, #BAR_C_TPUB]` (SPEC §2.3).
  - Whenever the next boundary arrives before the worker's `bw_ack`, it reads round p+1's stamp. Then `x_d = t_seen − t_pub(p+1) < 0` saturates to 0, silently. `A0` (the expected serial) is exposed in the same way, over a smaller window.
- **Reproduced.** My scratch harness `g2race/race.c` runs the prototype's pthreads setup with the real `smp_bar.c` and the real worker, 200,000 STREAM rounds on a full record:

  | regime | rounds with `x_d==0` | rounds with `x_d>0` |
  |---|---|---|
  | wait for ack p (not pipelined) | 23 | 199,960 |
  | **wait for ack p−1, as `bar_shadow` does** | **199,871** | **76** |

- **What it costs.**
  - On *State of the Art*'s heavy lines (about 70 µs against a stream of a few µs) the overlap is probably rare.
  - It is unbounded and unflagged in fast-line phases. Nothing (P1–P6, T7, T10) detects it.
  - `x_d` feeds R0538's `T_N` formula.
  - D2 is "the primitive the scanline machine's per-line synchronisation needs". A real payload (which record to process) rewritten under its consumer would corrupt a machine.
- **The asymmetry.** ADR Alternative 2 makes exactly this argument for the acknowledgement ("the pipelined wait *invites* it") and misses it for the control line. D3 claims to close R-SMP-DDI0487's ordering part without a payload-reuse rule.
- **Close by:**
  - (a) A rule O8, payload reuse. Either double-buffer the control payload by sequence parity, or use a seqlock.
    - Parity buffering is safe: at boundary p+1 core 0 already holds ack ≥ p−1, so buffer `(p+1) mod 2` is free.
    - With a seqlock, the worker loads every payload word immediately after the acquire, re-reads the sequence, and flags a torn round in the acknowledgement word.
  - (b) Move the `TPUB` load to `bw_got` either way.
  - (c) Add a live test that runs back-to-back pipelined boundaries and asserts payload consistency and `x_d > 0`, with a mutant (the `TPUB` load moved back after the stream).
  - (d) Keep R-SMP-DDI0487's ordering part open until O8 is ratified.

**BL-2 — Citations that do not carry their claims, and an Amends list that contradicts itself (§6.4; BL-1/BL-2 class).**
- **(a) D12.3 and Amends item 8.** They classify the worker's read as "an instrument in ADR-0072 D9's sense (read-only, **at a step boundary**, …)".
  - The worker reads during the **next** step, concurrently with the bus process. That is why D12.5 needs torn-read tolerance.
  - D9's class (I) is defined as "all read-only, at a step boundary" (`docs/adr/0072-presentation-detached.md:41`). Its Register already names class (I) reads on cores as races (R-PRES-INSTR-CORES, `:110`).
  - So this is an extension that changes D9's meaning. Yet the ADR header (line 9) says "ADR-0072 D9 (named, not changed)" and D12.1 says "annotated, not changed".
  - **Close by:** restating D12.3 as a new, explicitly defined member: a concurrent, read-only observer of a closed record on another core, whose values may be torn and are used only for timing statistics, never as an input. Name §14.2. Make item 8 an amendment of D9's definition, named as one. Name R-PRES-INSTR-CORES.
- **(b) Context 11.** "Fields alternate long and short (ADR-0040, G0 §2.3)." ADR-0040 has alternation only under LACE: "the non-interlaced frame IS the short field" (`docs/adr/0040-interlace-timing.md:71`). G0's "312.5 lines a field" (`gate0_research.md:113-114`) has the same flaw, a 0.16 % effect on the 115,500-cycle figure. The balanced schedule stays a good idea: any period-2 workload, such as a 25 Hz double-buffered effect, justifies it. **Close by:** rewording and conditioning on LACE.

**BL-3 — The K-BAR `smp_idle` is checked by no rule. R0535's R4/R14 pass on K-BAR vacuously (harness not running the specified form).**
- **Why they pass.** `tests/check_smp_release.sh` preprocesses `smp_entry.S` only with no define and with `-DAMINDS_SMP_FAULT_TEST=1` (`:286`), never with `-DAMINDS_SMP_BARRIER=1`. R14 therefore asserts "smp_idle is wfe, ldr, add #1, str, b smp_idle", which is false in K-BAR images, and passes.
- **The mutant.** I inserted `bl smp_core0_fatal` inside the `#ifdef AMINDS_SMP_BARRIER` block of `smp_idle`:
  - R4 printed "the only call is bl smp_core0_fatal inside smp_core0_fault; every branch target is a label of the file (both variants)".
  - R14 passed.
  - Only R15 failed, and only because I also added a `sev`. Without it, all 30 pass.
  - By inspection all 17 B-rules pass too: B2–B5 read the worker object only; B11 (b) deletes the block.
- **Consequences.** The "no call on a secondary" proof (D8.1 as annotated, J6, Q1), which is Francesco's §6.3 item, has a hole at the one new instruction. SPEC 0.11 and §4.2 item 3 ("R0535's 30 rules pass … on K-BAR objects unedited") and Amends item 9 overstate what was checked. Gate 0 had said R14 must be amended.
- **Close by:** a rule (B18) that does all of the following, each with a mutant (a `bl` and a `str` inside the gated block):
  - preprocesses `smp_entry.S` with `-DAMINDS_SMP_BARRIER=1` and pins `smp_idle` to exactly `b smp_bar_worker`;
  - checks the K-BAR `smp_entry.S.obj` branch set (its only external target is `smp_bar_worker`);
  - runs R4/R9/R14's assertions over that variant with the annotated allowance.

  Also correct the three overstatements.

## Conditions (binding on the Gate 1 revision, before ratification)

**C1 — B7's premise is false for this toolchain.** SPEC B7 says "on this core the compiler lowers `__atomic` read-modify-writes to an exclusive loop". With the project's flags (`-O3 -mcpu=cortex-a72 -fno-lto -ffreestanding -mgeneral-regs-only`), `aarch64-none-elf-gcc 15.2` emits `bl __aarch64_ldadd4_acq_rel` and `bl __aarch64_swp4_acq_rel` (outline atomics). B7's mnemonic list would not kill M21/M22. **Fix:** B7 also forbids calls to `__aarch64_(cas|swp|ldadd|ldclr|ldeor|ldset)*`, or an undefined-symbol allow-list for `smp_bar.c.obj`. Correct the sentence.

**C2 — B3 pins store base registers but not their definitions.** A mutant `mov x10, x14` placed before a store passes "every store has base x10 or x26". **Fix:** in the worker object, `x10` is written only by its three-instruction prologue and `x26` is never a destination. Add the mutant.

**C3 — The estimator of C: state or remove three biases, and correct the noise-floor claim (D7.5).**
- **(a) Carry-over is not bounded by A/A.** In `AB13BA31`, A is preceded by {1, B} and B by {A, 3}. Each OFF class has exactly one ON predecessor per period, so a common carry-over cancels in `cpl_A − cpl_B` and biases `cpl_OFF` up, and C down. A/A sees only the k-dependence of carry-over. D7.5's "bounds the noise plus any carry-over" is untrue.
- **(b) ON-only instrument cost lands in `cpl_k`.** The bracket's outer halves, the post-bracket statistics loop, the class logic and the pipeline refill after the ISBs all fall outside `X`, so C is biased high. This is conservative, but it must be disclosed (extend R-BAR-SERIAL) or measured, for example with an ON-k=0 class.
- **(c) Period-4 and period-8 aliasing.** Modulo 4, OFF occupies residues {0,1} and ON occupies {2,3}. A 4-field (12.5 Hz) or 8-field periodic workload aliases fully into C and is invisible to A/A. Either balance the schedule mod 4 (for example a period-16 table with each class at every residue), or register the residual (R-BAR-SCHED) with this content.

**C4 — Correct the slot-race claims and P4's arithmetic.**
- D12.5's "checks of the slot's serial … and the `ms` counter make the race visible" is overstated. The worker checks the serial only before streaming, so a rewrite *during* the stream is invisible.
- P4's "`ms` ≤ 1 % of `nbv`" mixes units:
  - `ms[cls]` counts worker-rounds over all fields, tainted ones included;
  - `nbv` counts boundaries in counted fields only;
  - for class 3 that is up to three rounds per boundary.
- SPEC §4.1's causes for `ms` omit core 0 finishing line S before the worker looks (fast lines; one-CCK steps while STOPped, Manifest §17.3).
- **Fix:** use the same field set and per-round denominators, add the cause, and state the mid-stream race as undetected by design.

**C5 — Name what is touched (BL-2 class).**
- R-IC-OBS-X (i)(v) (memory ordering across cores) and (i)(viii) (a record reached through a byte-pointer alias), from `SMP_SUBSTRATE_MILESTONE_STATE.md:228`: this release creates the first instance of both. Give each a disposition.
- R-PRES-INSTR-CORES.
- R0535's approved spec invariant I6 ("never touch the UART, the PMU globals or `.bss`", `secondary_release.md:71`): the worker writes `g_bar_ack` (.bss) and reads `g_machine` (.bss).

**C6 — Copied widths, and an unrecorded coupling.** D12.2 and SPEC §8 C1 say no layout constant is copied. Yet the worker loads `serial` with a 64-bit `ldr` and `n`/`n_words` with `ldrh` (they are `uint64_t` and `uint16_t`, `am_denise.h`).
- Add `_Static_assert`s on those three widths in `main.c`'s ring block, or put the widths in the descriptor, with a mutant.
- State the coupling to the host schedule's two-slot `den_rec[2]` ring (`am_machine.c:149`). `am_bus_den_defer` would move the ring silently, and the only symptom would be `ms` reading 100 %. Give it a register row (§16.3).

**C7 — Code and failure table disagree.** A MODE-switch timeout leaves `to = 0`, so the variant prints `void reason=dead`. SPEC §4.1 says `timeout`, and "dead" means an earlier variant killed the worker. Fix one of the two.

**C8 — O6's preconditions.**
- State that the monitor wake-up depends on the cells being IS/OS Inner+Outer WB Normal (B2.12.2: "the only memory types for which it is architecturally guaranteed that a global Exclusives monitor is implemented", already in the committed excerpt). Add O6 to the R-SMP-MAPCOUPLE extension.
- Cite B2.12.5 ("intended to work together as a pair") for the unpaired `LDAXR`, as Gate 0 asked ("the specification must say so"), with K11.3.4's own failed-test path and D1.7.1.5 as justification.

**C9 — Re-review scope.** The re-attempt checks BL-1's new layout or seqlock, its rule and test, and B18. Everything else above can be verified as text.

## Minor notes

- **m1.** `bar_sev_publish` is `noinline` but not `noclone`. This build did not clone it, but `bar_a_variant` was cloned (`.constprop.0/.1`). Use `noinline, noclone` (or `noipa`) so that B6's symbol rule survives `-O3`.
- **m2.** The prototypes of `am_pmu_rpi4_cycles_sync` and `smp_rpi4_usable_mask` live only in `smp_bar.h`, which neither defining unit includes, so the signatures are untied. Consider a gated declaration in `am_pmu_rpi4.h`.
- **m3.** No `CLREX` when the worker leaves `bw_wait_mon`. The first round of `rt-sev` can be woken by the still-armed monitor (the warm-up discards it). Core 0's `SEV` also wakes the other two workers each round, which slightly perturbs `rt-sev` and inflates `wk`. Worth a sentence in D4/D8.3.
- **m4.** The 128 B argument covers buddy-pair prefetch only. A next-line prefetcher could still pull a neighbour: `g_bar_ring` (0x6a6e80) is followed directly by `g_bar_x`, core 0's hot histogram. Alternative 6's "removes a question" is too strong.
- **m5.** S1 is used for `ID_AA64ISAR0_EL1` RES0, `CTR_EL0` and L2 latency, which is beyond ADR-0073 S1's ratified scope (SMPEN and coherency configuration). Harmless: R-BAR-ISAR reads these on silicon and the design does not depend on them. Note the scope.
- **m6.** Under Q5 the go/no-go image is built on this option, so its `ratio` includes the costs of ON fields. R-BAR-HEAVIEST should say that `r` comes from the OFF classes' `cpl`, or from a shadow-off schedule.
- **m7.** `check_substrate_probe.sh` reads the HAL tree and is missing from SPEC §4.2/§5.4's list. It passes (19/0).
- **m8.** The hook sits between the PMU poll and `on_field`/`on_boundary`. One sentence should say that ADR-0068 D5's boundary order is unaffected: the hook is not a machine-facing step.

## Recommendation to Francesco

**FAIL; re-attempt after a Gate 1 revision.** The release's purpose, scope, option, identity discipline and sitting design are sound and close to passable. A-Q2 (a) is reasonable once D12.3 is reworded. The primitive's payload handling (BL-1) and the unchecked `smp_idle` (BL-3) must be fixed in design and rules. The D12.3 classification (BL-2) must be put to you as what it is (a new concurrent-observer class, an amendment of ADR-0072 D9), not as class (I).

Files:
- `/home/francesco/projects/Aminds/releases/R0536_Barrier_Instrument/docs/adr_0075.md`
- `/home/francesco/projects/Aminds/releases/R0536_Barrier_Instrument/specs/barrier_instrument.md`
- `/home/francesco/projects/Aminds/tests/check_smp_release.sh`
- `/home/francesco/projects/Aminds/docs/adr/0072-presentation-detached.md`
- `/home/francesco/projects/Aminds/docs/adr/0040-interlace-timing.md`

Scratch evidence, all in `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/`:
- `g2race/race.c`: the BL-1 harness.
- `g2mut/`: the BL-3 mutant tree.
- `g2at/t.c`: the C1 atomics probe.
- `g2build.out`: the hashes.
- `g2base/`, `g2tree/`, `g2build/`: the trees and builds.
