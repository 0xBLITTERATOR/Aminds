# ADR-0094 - Integer NEON in named kernels: where SIMD may appear in the machine and in the image, and the two kernels (Denise's sprite phase, Paula's tap)

Status: RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)", with the form "a: assembly, forma B (Recommended)", the scan "a: elenco chiuso (Recommended)", the host "a: sì, NEON di default (Recommended)" and the sitting "a: un avvio, guadagno non misurato (Recommended)" (releases/R0583_NEON_Paths/docs/gate1/risposte_ratifica.md, word for word; the letter and the form name agree, so no ask-back, 0094.Q). Revision 4 of releases/R0583_NEON_Paths/docs/gate1/adr_0094_draft.txt, after three blind Gate 2 rounds on Opus 5.5 (PASS WITH CHANGES each: docs/gate2/review_round1.txt, review_round2.txt, review_round3.txt; dispositions in docs/gate1/gate2_r1_answers.txt, gate2_r2_answers.txt, gate2_r3_answers.txt). Placed 2026-12-08 at Gate 3 of R0583 and FINALISED FROM HIS FORM ANSWER as 0094.Q required (Gate 2 R-4): every paragraph the draft wrote "form A: ... / form B: ..." is cut to form B's text; the form A and form C texts stay only in 0094.C as the considered alternatives; CHANGES point (1) is dropped (his R0533 Q3 is not changed). Nothing else of substance is changed; a Gate 3 placement note follows the Amends table. The draft's status line read: "PROPOSED, REVISION 4 (2026-12-08; ...) It becomes RATIFIED only by Francesco's words (Manifest 6.3); Gate 3 does not start before them." *(2026-12-09: IMPLEMENTED and FROZEN with R0583, his "a: congela e unisci (Recommended)", merge 2d65220e; releases/R0583_NEON_Paths/docs/gate5_freeze.txt.)*
Number: 0094 is the next free (docs/adr ends at 0093; no branch of the repository held a 0094, git ls-tree of every local branch's docs/adr, 2026-12-07; re-checked at placing, 2026-12-08: docs/adr on r0583-gate0 after the merge of origin/main still ends at 0093).
Model: drafted on Sonnet 5.5 (Gate 1); Gate 2 (blind, three rounds) and Gate 3 on Opus 5.5 by Gate 0's rule-13 decision (docs/gate0/findings.txt 7.2). Placed by the gate-new-mechanism-implementation subagent on Opus 5.5. No fallback observed.
Release: R0583 (releases/R0583_NEON_Paths/), branch r0583-gate0. Specification: specs/neon_paths.md revision 4 (cited "SPEC NP-n").
Marks as in the specification: [SOURCED] [MEASURED] [COMPUTED] [ESTIMATE] [INFERRED] [DECIDED] [OPEN].


## 0094.0 His words this ADR applies, and what it changes

APPLIES: R0583 Gate 0 questions, 2026-12-07 (docs/gate0/risposte.md, word for word): "d: apro una release NEON" and, to "su quale strada", "c: tutte e due". The Roadmap's objective: v2.1:314 / v2.4 9B, "Integer NEON where it pays: Denise's planar-to-pixel and palette, Paula's four-channel mix and five-pole filter"; the acceptance: "Integer SIMD reproduces the integer result and passes the Oracle by construction; a floating-point path ships only on an exactness argument the Oracle confirms". The milestone's standing constraints: "FP/SIMD may appear only where R-FLIP-SCAN's scan allows it (ADR-0078)"; "A new SIMD path in a process is a design decision: it gets an ADR, a blind Gate 2 and Francesco's ratification before code".

CHANGES (decisions of his, said plainly):
- (1) DROPPED under form B: his R0533 Q3 "-mgeneral-regs-only stays until SIMD Paths" (restated in ADR-0078 D3.5 and ADR-0079 W8) is NOT changed. Every C unit of the image keeps the flag; the two kernels are assembly.
- (2) ADR-0078 D3.5's rule "no FP/SIMD instruction may be in the image while -mgeneral-regs-only stays" now reads: "none outside the two permitted kernel symbols; inside them only the integer instructions of the committed allow-list, each with its Arm manual page" (D4, SPEC NP-6.1).
- (3) ADR-0067 D1 and ADR-0045 A1's "the arithmetic is MOVED, NOT REWRITTEN": the filter and the mix are also written as a lane form, proved equal, and the scalar text is kept as the contract.
- (4) ISA-SPECIFIC CODE INSIDE src/machine (Gate 2 N-3; HAL-boundary matters are his, Manifest 6.3): the kernels are AArch64 Advanced SIMD, not board-specific. They are the first .S files in src/machine; see 0094.H.
- (5) ADR-0081 D4 rule 4's FIXED list of functions the code on core 1 may call (ratified by him 2026-10-12) gains am_den_spr_step_neon (D4.1, row 29). This is NEW in revision 4 (Gate 2 round 3 R-5). R0582 did the same for fw_clean on core 2.

THE ROADMAP WORDS "Denise's planar-to-pixel and palette" ARE NOT APPLIED by this ADR. His "c: tutte e due" is the sprite phase and Paula. The per-word restructure those two named paths need is architecture-sized (Gate 0 2.3 A, B) and is not in this release (register row R-NEON-S3).


## 0094.D Decisions

D1 THE PRINCIPLE (SPEC NP-2). The scalar text is the contract.
- A NEON kernel is correct iff it equals the scalar on EVERY state on which the scalar C is DEFINED, reachable or not. Gate 2 N-1: for the filter the scalar is undefined behaviour outside A1.D4's domain (int64 overflow, and int32 y + 2048), so it is not a reference there.
- One macro, AM_SIMD_NEON, is undefined by default in the source. The build defines it only where FP/SIMD is enabled on every core that can run a kernel (AMINDS_SMP images), and, on an aarch64 host, in the host libraries (option AMINDS_SIMD_NEON).
- Both texts stay in the tree: the scalar functions are the differentials' left-hand side. [DECIDED]

D2 THE TWO KERNELS (SPEC NP-3, NP-4).
- D2.1 am_den_spr_step_neon (src/machine/am_den_neon.S; Denise's second unit).
  - It does den_sprites' STEP 1 and STEP 2 (the converter match/load/shift and the presence byte) for the eight channels at once, one call per period.
  - Unchanged: STEP 3, STEP 4, the quiet predicate, den_replay_range and every other function.
  - The early exit `present == 0 => return rgb` is exact (SPEC NP-3.4).
  - Eight u16 lanes, no state held between calls, no layout change of am_denise_t. The kernel's view of the structure is the layout contract of SPEC NP-5.8, checked at compile time.
- D2.2 am_pa_tap_neon (src/machine/am_pa_neon.S; Paula's second unit).
  - It does the tap's volume clamp and product, the side-map mix and the five-pole filter, in two lanes (L, R). The sections and the real pole run in the scalar's order.
  - No layout change of am_paula_t (NP-5.8 likewise).
  - The coefficient tables move to a private header, am_pa_coef.h, which both units include. The .S reads the same numbers through the C preprocessor, so there is one text.
- D2.3 The permitted instructions are an ALLOW-LIST, per mnemonic and operand shape.
  - History: revision 1 had a deny-list, which missed SUQADD and USQADD (they set FPSR.QC and match neither sq* nor uq*). Revision 2 made it an allow-list (Gate 2 B-2); revision 3 made it per shape (M-2).
  - Under form B the list is the written .S. Each row has its DDI 0487 M.d C7 excerpt committed, and the line "reads FPCR: no / writes FPSR: no" derived by grep over the excerpt (SPEC NP-6.7).
  - No saturating instruction and no floating-point operation is on it.
  - The filter's final rounding, shift, clamp and narrow are SRSHR, SMAX and SMIN (SPEC P8).
- D2.4 The Frozen Reference is untouched. There is no Frozen Reference correction, and the output of the machine does not change.

D3 THE BUILD (SPEC NP-5, NP-5.8). FORM B, hand AArch64 assembly in two .S files, his "a: assembly, forma B (Recommended)".
- What it keeps:
  - His R0533 Q3 is not changed at all.
  - The host assembles the same .S, so the PC tests run the board's own instructions (no T-IMG).
  - The allow-list is the written text.
  - No OBJECT library, no LTO question, no clone suffixes, no flags-parity rule.
- WHAT FORM B COSTS, said in full (R-2):
  - (i) The layout contract (SPEC NP-5.8). A .S cannot evaluate offsetof, and am_denise_t has two struct texts (AM_CORES and not); one .S serves both. So:
    - the C call site passes the base address of each contiguous block (two for Denise; the state base and the entry for Paula);
    - the in-block offsets are named ONCE, in a private layout header that the .S includes through the C preprocessor;
    - the C call site pins them with _Static_assert(offsetof ...) in every configuration the unit is built in, so a move of any member fails the build.
  - (ii) Every future correction of the sprite steps or of the filter (R0553's and R0580's were such) is made twice, the second time in assembly, and re-proved (T1).
  - (iii) The name-based ownership checks (check_bus_discipline.sh (b), check_component_observation.sh R3) cannot read a .S. The .S names no state member (it receives base pointers), and an object-level rule replaces R3 (NP-5.8).
  - (iv) These are the first .S files in src/machine (0094.H).
  - (v) enable_language(ASM) in the host's machine libraries on aarch64 hosts. The precedent is R0542's real assembly worker test (root CMakeLists.txt, register row R-HOST-ASM); what is new is that the LIBRARIES, not one test, depend on it.
  - (vi) Hand scheduling and register discipline, no compiler type checking, and a harder read and review.
- WHY B (Manifest 7.3, weighed with the costs above):
  - Architectural Correctness (second) favours B: a decision of his stays intact, the PC proves the board's own instructions, and the allow-list is the written text. The layout contract is a compile-time check, smaller than form A's mechanism.
  - Reproducibility (fifth) favours B: host and board assemble one text.
  - Maintainability (fourth) favours A (costs ii and iii).
  - Performance (third) is decided by neither.
  - The margin is narrow; he chose B.
- Where the kernels are:
  - They are in every AMINDS_SMP image and out of every AMINDS_SMP=OFF image (core 0 has no FPEN there).
  - AM_SIMD_NEON without AMINDS_SMP is refused at configure (D4.2).
  - The image says which state it is in by a banner token (simd=neon) and a configure line, not by a main.c line (N-4).

D4 THE SCAN (SPEC NP-6). Q3 a, his "a: elenco chiuso (Recommended)": an allow-list by address. tools/rpi4_fpsimd_filter.sh gains --permit FILE --symbols NMFILE.
- An FP/SIMD-operand instruction is an offence unless BOTH hold:
  - its ADDRESS lies in [st_value, st_value + st_size) of a symbol named in tools/rpi4_fpsimd_permitted.txt. Such a name plus compiler clone suffixes also counts, but not a prefix and not a look-alike, and each name has one definition. Attribution is by the symbol table, not by objdump's last header (N-6).
  - its mnemonic AND operand SHAPE are on that symbol's allow-list.
- Anything not on the list is an offence:
  - integer NEON not yet reviewed;
  - SUQADD/USQADD and SQ*/UQ*;
  - every FP operation;
  - a listed mnemonic in an operand shape that is not listed (Gate 2 M-2).
- The clone-suffix expression is (\.[A-Za-z_]+(\.[0-9]+)?)+ (tested, M-1).
- A bl inside a kernel (the kernels are leaves, N-9) is caught by its own pass over the symbol's address range, because the filter never prints a bl (M-3).
- The image's own `verify` target passes --expect-simd neon|scalar to the boot-image check (N-5; src/hal/rpi4/CMakeLists.txt's verify target, not a POST_BUILD step: M-4).
- With NO argument, the check reads the expectation from the image's own witness: the banner token ' simd=neon' in the AMINDS_IMAGE_CONFIG string of kernel8.img (the way tests/check_cores_default.sh CD3 reads ' smp-cores=on'). So every older caller that runs the check unedited on an image of any tree keeps its behaviour:
  - an image without the token is judged by today's rule;
  - an image with the token is judged with the permit;
  - a token that disagrees with the kernels present, or with an explicit argument, fails (SPEC NP-6.4, R-3).
- Disagreement with the symbols fails.
- Embedded controls: the three of ADR-0078 D3.5 and ten new ones (SPEC NP-6.4).
- Without --permit the filter is byte for byte what ADR-0078 D3.5 made it. The check keeps today's non-permit branch verbatim, so check_smp_flip.sh F6 and R0539's mutate_flip.sh F6a-F6e stay unedited.

D4.1 THE CORE-1 CALL LIST (R-5; SPEC NP-10.6 (h); row 29).
- am_denise_replay (core 1) calls the sprite kernel out of line.
- ADR-0081 D4 rule 4's fixed allow-list (SPEC 3.3 of R0542; its executable form is tests/den_worker_scan.py ALLOW, W9-4 of tests/check_den_worker.sh) does not hold it. Without a change, W9-4 would fail on every cores image of this tree, and R0577 check_hu_elf.sh E3/P3 with it.
- The list gains the kernel's name. This AMENDS a ratified decision of his, in the shape of R0582's fw_clean.
- The kernel is then scanned by the worker's other rules (no mrs/msr, wfe/wfi, br/blr, peripheral literal, exclusive/LSE). That is stronger, not weaker. Mutants MW1, MW2.
- Paula's kernel runs on core 0. Gate 2 round 3 found no analogous fixed list there, and Gate 3 greps again (U-7).

D4.2 GATE 3 OBLIGATION (Gate 2 round 3 observation; SPEC NP-5.6).
- The board-side AM_SIMD_NEON FOLLOWS AMINDS_SMP: it is computed, like AMINDS_SMP_CORES.
- The configure refusal fires only on an explicit request for NEON with AMINDS_SMP=OFF. A default of ON would refuse CD2's four -DAMINDS_SMP=OFF rows (tests/check_cores_default.sh) and every SMP=OFF image recipe.
- Gate 3 builds those rows and runs CD2 unedited.

D5 NO CONTEXT SAVE (SPEC NP-7).
- FP/SIMD state is per core. No core unmasks an interrupt, and the project's handlers halt.
- The kernels use the caller-saved v registers (v0-v7, v16-v31). No v8-v15 operand may appear in a .S at all; that would be a defect (SPEC NP-5.8 (c), T-OBJ).
- The callers hold nothing in the v registers.
- No kernel reads FPCR or writes FPSR.
- R-SMP-ASYNC is annotated, not fired. FPEN on every core is ADR-0078 D3.1 and ADR-0074 D5.2, unchanged.

D6 THE EXPECTED EFFECT IS AN ESTIMATE (SPEC NP-9), and the acceptance does not depend on it.
- The acceptance is exactness (the Oracle at epsilon = 0, the differentials, the mutants), the scan, and rule L as R0581/R0582 define it.
- RULE L IS A NO-REGRESSION CHECK, NOT A GAIN READING (Gate 2 B-1; SPEC NP-9.0). At the last per-core reading, core 0 was the late side with zero waits on core 1. The sprite kernel runs on core 1, so rule L may show nothing of a sprite gain.
- The release is NOT claimed unable to hurt: it adds an out-of-line call per period inside core 1's hottest loop, and puts Paula's kernel on the late core 0.
- He chose one F boot, "a: un avvio, guadagno non misurato (Recommended)", so the gain stays unmeasured.

D7 VERIFICATION (SPEC NP-10, NP-11).
- T-DEN-DIFF and T-PA-DIFF.
- T-REPLAY: the selftest comparator AM_DENISE_SPR_NEON_SELFTEST, in the precedent of AM_DENISE_SPRQ_SELFTEST.
- T-LAYOUT and T-OBJ of SPEC NP-5.8.
- T-SCAN.
- T-ORACLE: epsilon = 0 on four titles, NEON and scalar libraries, two runs identical at every barrier.
- The mutants of SPEC NP-11, each killed (MD16 and MD20 at unit level, N-12).

D8 THE SITTING (SPEC NP-14). His "a: un avvio, guadagno non misurato (Recommended)": one F boot.
- It reads rule L as a no-regression check, the first SIMD data instruction on the silicon, and his statements.
- It does not read the gain.
- No probe boot; no Pico image.

D9 WHAT DOES NOT CHANGE:
- the Reference;
- Manifest 4.4's scanline determinism: each lane computes the scalar's integer expression, with no reordering that changes a result;
- the barrier hash's inputs;
- Denise's record/replay contract (ADR-0066, ADR-0080);
- the cores schedule, and Paula on core 0;
- the quiet predicate;
- the flip core;
- the RP2040 images.


## 0094.H Layer and HAL boundary (Manifest 14.3, 14.4, 13.6; ADR-0008)

The kernels are ISA-specific (AArch64 Advanced SIMD), not board-specific.
- ADR-0008 makes src/hal/rpi4/ the confined home for all Raspberry Pi 4 PLATFORM-specific code. Nothing in the kernels is a board fact, so this ADR does not breach it.
- The board CMake says "src/machine is platform-independent by construction (ADR-0008), so it is compiled here unmodified". This ADR annotates that: src/machine gains ISA-conditional units (am_den_neon.S, am_pa_neon.S), compiled only where the build defines AM_SIMD_NEON.
- The model is identical across the ARM64 family (Manifest 13.6). The kernels compute the scalar text's integers, and the scalar text is built on every other host.
- The board precondition (FPEN on every core that can run a kernel) stays in the HAL and the build. AM_SIMD_NEON is defined by CMake only, never in the C. AMINDS_SMP=OFF images are scalar by construction, and asking for the kernels there is refused.
- Layer Responsibility (14.2) and State Ownership (15.6) are respected: each kernel is inside the component whose state it computes, and Denise's replay remains the single writer of the converter state.

Where the .S files live. The kernels are the first .S files in src/machine. Every .S so far lives in src/hal/rpi4 (boot.S, smp_entry.S, smp_den_worker.S), and those are board facts: the exception level, the secondary-core start, the worker's wait on a PMU/timer counter.
- They stay in src/machine, not in src/hal/rpi4 and not in an ISA subdirectory, because they are the component's own computation on the component's own state (State Ownership 15.6).
- Moving machine arithmetic into the board HAL would be the layer breach (14.2) this section says is not made.
- The flat placement is the smaller change, and it is the one made (Gate 3).
- A Pi 5 image needs its own -mcpu, and the kernels' scheduling with it (0094.F).


## 0094.C Considered alternatives (Manifest 7.5)

- C1 Not opening a NEON release. This was Gate 0's recommendation: no measured shortfall, and rule L on Spooky holds (worst -1,920 us against -5,000). He rejected it with "d: apro una release NEON", knowing that.
- C2 The early exit ALONE, scalar, no NEON. STEP 1+2 stay unchanged, and "if no sprite pixel is present return rgb" needs only the presence byte, which the scalar computes in STEP 2 already.
  - Part of any saving the NEON form shows comes from this scalar control flow, so it is the honest baseline. It needs no build change, no scan change and no ADR on SIMD.
  - It was NOT among his options; it is recorded so that a later reading can separate the two effects, and it stays available to a later release.
- C3 Building the kernel units -fno-lto. Form A only; not applicable under form B.
- C4 `noinline` on the kernels. R0560 keeps `noinline` out of src/machine, and under form B the assembly is a separate symbol by construction.
- C5 THE FORMS NOT CHOSEN (the question Q2; kept here as the considered alternatives, 0094.Q):
  - FORM A, C with <arm_neon.h> intrinsics in two new units, was revision 1's recommendation.
    - Mechanism: the units would be an OBJECT library whose compile options are the image's list with -mgeneral-regs-only removed. The image's own target keeps the flag, and flags parity and one-function-per-unit are structure rules.
    - The GCC facts it rests on are MEASURED: a target attribute does not lift the flag, and the two-unit LTO link keeps the SIMD in its own symbol (SPEC NP-5.2, NP-5.3).
    - Cost to his decision: his R0533 Q3 would end for two units.
    - Proof gap: the PC proves the board's bytes only through T-IMG (host gcc 14.2.0 against board gcc 15.2.1), whose feasibility was open (U-3), or else through a hash sitting.
  - FORM C, the flag lifted for whole units with a blind scan inside them. It implies Q3 c and is not an answer that ratifies; it would have returned the ADR and the specification to Gate 1.
  - The three scan forms of Q3 are on the questions page; Q3 a was chosen.
- C6 Planar-to-pixel and palette (the Roadmap's words): not applied. This is an architecture-sized restructure (Gate 0 2.3 A, B), register row R-NEON-S3.


## 0094.T Technical consequences (Manifest 7.5)

- T1 Two texts of STEP 1/2 of the sprite phase and of the filter, FOREVER. Every future change of either is made twice and re-proved; the differentials are the instrument. The sprite phase is a live correction site: R0553 (the quiet predicate, ADR-0042 A1) and R0580 (STEP 1's match reads c) both edited it.
- T2 A permanent permission in the scan. The guard that said "no FP/SIMD in the image" now says "only these instructions at these addresses". Every later NEON path extends the allow-list and the controls.
- T3 The board image has no scalar fallback for the kernels: the scalar twins are compiled out of the shipped image (NP-2.3). A defect found on the board is a defect of the only implementation there.
- T4 The first SIMD data instructions executed on the board (cores 0 and 1). This is new architectural state in use (the V registers). FPCR and FPSR are neither read nor written, by design.
- T5 (form A only: a compiler change could change the instructions) is cut with form A.
- T6 The B12 pin table and the structure checks gain this release's files (rows 14-16, 25-28).
- T7 The second text of the two kernels is HAND ASSEMBLY. T1's "every future change made twice" means twice in different languages: a correction of the sprite steps or of the filter is also an assembly edit, re-scheduled and re-proved by hand against the scalar text and the differentials. The sprite phase is the live site (R0553, R0580).
- T8 The name-based ownership checks cannot read a .S: check_bus_discipline.sh (b) "aud_flt_* appears in code only in am_paula.c and am_paula.h", and check_component_observation.sh R3. They are replaced, not dropped:
  - the .S names no state member (it gets base pointers);
  - the member names stay in the C call site and the layout header, which (b) is amended to allow;
  - an object-level rule (T-OBJ) stands in for R3: one global function symbol with .type/.size, only .text and .rodata, no .data/.bss/COMMON, no undefined symbol.
- T9 The layout contract:
  - base addresses are passed in;
  - every in-block offset is named once, in a private layout header read by the .S through the C preprocessor;
  - each offset is pinned by _Static_assert(offsetof ...) in each C translation unit that calls the kernel, so the AM_CORES and non-AM_CORES texts of am_denise_t are both covered by the build that uses them;
  - a move of any member fails the build (SPEC NP-5.8).


## 0094.F Future implications (Manifest 7.5)

- F1 A Pi 5 (Cortex-A76) image needs its own -mcpu (Roadmap 12's platform boundary in the build), and the kernels' scheduling with it.
- F2 The FIRST release that unmasks an interrupt must save the V registers on cores 0 and 1 (R-SMP-ASYNC): from here the cores use them. The register row is annotated (row 6).
- F3 Every later NEON path extends the allow-list, its embedded controls and the sourcing of each instruction (DDI excerpt).
- F4 If the gain is later measured (an instrument boot) and is nil or negative, the kernels can be withdrawn; the scalar twins stay in the tree. The permission in the scan would then be removed with them.


## 0094.A Amends / annotates

Each change is listed. "Annotates" means a dated note under the clause, with no change of substance.

| Row | Text amended | Change | Kind |
|---|---|---|---|
| 1 | ADR-0078 D3.5 "Generated code does not change; the guard that goes..." | the scan's rule becomes "none outside the two permitted kernel symbols; inside them only the allow-listed integer instructions"; --permit | AMENDS |
| 2 | ADR-0078 D3 (the FP/SIMD enable) and the Context's "no new CPU state" | FP/SIMD DATA instructions now execute (first time on the board); FPEN and CPTR_EL2.TFP unchanged | ANNOTATES |
| 3 | ADR-0078 Register R-FLIP-SCAN | the trigger fires here, answered by D4; the row stays open for later NEON paths | ANNOTATES |
| 4 | ADR-0078 D7.2 / Register R-FLIP-DECL | fires (src/hal/rpi4/CMakeLists.txt edited): a 25th layer R0583_DECLARED in tests/r0542_frozen_view.py, for src/hal/rpi4/CMakeLists.txt ONLY (main.c is not edited, N-4) | ANNOTATES |
| 5 | ADR-0079 W8 "-mgeneral-regs-only stays (R0533 Q3); the worker is compiled with the same flags" | stays for every unit, the two kernels being assembly; the worker's units are unchanged | ANNOTATES |
| 6 | ADR-0074 D5.2 and Register R-SMP-ASYNC | the trigger "the first release that unmasks an interrupt must save FP/SIMD state" is NOT fired | ANNOTATES |
| 7 | his R0533 Q3, as restated in ADR-0078 D3.5 and ADR-0079 W8 | NOT changed (form B; 0094.0 (1) is dropped) | ANNOTATES |
| 8 | src/hal/rpi4/CMakeLists.txt; root CMakeLists.txt | AM_SIMD_NEON; the option AMINDS_SIMD_NEON; the refusal; the two .S sources in the image target; enable_language(ASM) in the root CMakeLists.txt on aarch64 hosts (R0542's precedent, R-HOST-ASM); the layout headers | BUILD FILES |
| 9 | ADR-0038 D3 (the sprite pipeline per period) | STEP 1 and STEP 2 may be computed by am_den_spr_step_neon; the single call site is unchanged | ANNOTATES |
| 10 | ADR-0042 D3 and Amendment A1 (the sprite skip, the quiet predicate) | the skip stays the first statement; the kernel is called after it; `present == 0 => rgb` is new | ANNOTATES |
| 11 | ADR-0066 D5 (Denise's process as one translation unit, and its structure) | a second Denise unit; the rules that name am_denise.c name it too | AMENDS |
| 12 | ADR-0080 (the replay on core 1) and ADR-0081's worker-unit list | the kernel runs on the replay's core; CS3's "units" gain am_den_neon.S | ANNOTATES |
| 13 | ADR-0045 Amendment A1 (the filter) and ADR-0067 D1 ("moved, not rewritten") | the lane form is the second text of the same arithmetic; the scalar stays as the contract | AMENDS |
| 14 | ADR-0067 D5 and tests/check_bus_discipline.sh (the participant lists; (b) aud_flt_*) | the new files are named as Denise's and Paula's units (am_den_neon.S, am_pa_neon.S, am_pa_coef.h, the layout headers); (b) is amended so that the layout headers (which name aud_flt_* inside offsetof) are allowed and the .S files are shown to name no state member | AMENDS (check) |
| 15 | tests/check_component_observation.sh (7) Denise, (8) Paula, R1-R15 | the new units inside the same rules; R3 (no mutable file-scope state) over both C units; R3 cannot read a .S, so the object-level rule of SPEC NP-5.8 (T-OBJ: one global function symbol with .type/.size, only .text/.rodata, no .data/.bss/COMMON, no undefined symbol) replaces it for the .S | AMENDS (check) |
| 16 | tests/check_denise_process_structure.sh (10), (14), (18); check_cores_structure.sh CS3, CS7; check_smp_barrier.sh B12 (am_denise.c is in R0541_EXC, held by CS7; am_paula.c and the new files: row 25) | the unit; R0583's declared hunks of am_denise.c | AMENDS (check) |
| 17 | tests/check_hash_coverage.sh; check_board_hash.sh | no struct is defined in the new units: expected unchanged, run and recorded | RUN |
| 18 | tests/check_audio_lazy_structure.sh (function table) | no new row expected (the new functions are in a unit not in the table, or static); run and recorded | RUN |
| 19 | tools/check_rpi4_boot_image.sh, tools/rpi4_fpsimd_filter.sh | D4 (allow-list by address and operand shape, --expect-simd, the leaf pass, the no-argument default read from the image's banner token); the new tools/rpi4_fpsimd_permitted.txt; today's non-permit branch kept verbatim, and its string 'the FP/SIMD scan is broken' kept in exactly four places (mutate_default_flip.sh DC8 edits count=4) | AMENDS (tool) |
| 20 | releases/R0539_SMP_Flip/tests/host (the filter's mutants), tests/check_smp_flip.sh F3/F6/F8 and mutate_flip.sh F6a-F6e | unedited and green (no --permit; the image target keeps the flag); the layer is row 4 | RUN |
| 21 | R0553's test_denise_sprq.c and mutate_denise_sprq.sh | unedited: the harness compiles am_denise.c scalar | RUN |
| 22 | the Frozen Reference, reference/, golden/ | UNTOUCHED | - |
| 23 | Manifest, Roadmap | UNTOUCHED (no Frozen Reference correction, no Roadmap edit: his route words) | - |
| 24 | ADR-0008 and src/hal/rpi4/CMakeLists.txt ("src/machine is platform-independent by construction ... compiled here unmodified") | the kernels are ISA-specific, not board-specific (0094.H) | ANNOTATES |
| 25 | tests/check_smp_barrier.sh B12 (R0549_PINS) | am_paula.c, am_den_neon.S, am_pa_neon.S, the layout headers and am_pa_coef.h join the table, "first changed by R0583"; their OFF-visible text held by CS7, or the reason stated (R0570's am_drive.c precedent) | AMENDS (check) |
| 26 | src/hal/rpi4/CMakeLists.txt (the banner token, N-4) | ` simd=neon` appended to _img_cfg above its freeze; the configure line `R0583 simd:`; readers and scripts that quote AMINDS_IMAGE_CONFIG read and run | BUILD FILES |
| 27 | tests/check_smp_barrier.sh, check_component_observation.sh, check_audio_lazy_structure.sh, check_hash_coverage.sh: SHARED hunks with R0561 (branch r0561-rebase) | whoever merges second rebases the pins from the merged tree's bytes (N-14) | NOTE |
| 28 | tests/check_cores_default.sh CD6, and the other callers listed below | unedited under the banner-token default (SPEC NP-6.4, NP-10.6 (e), with the trace of each path); check_hu_elf.sh E3/P3 and the bench scripts' W9 rows run unedited only with row 29's amendment (SPEC NP-10.6 (h)); run and recorded by name (B-3 (d), (e); R-3) | RUN |
| 29 | ADR-0081 D4 rule 4 (RATIFIED 2026-10-12: "every bl / b target is in the allow-list ... the allow-list is a fixed set (SPEC 3.3 of R0542)") and its executable form tests/den_worker_scan.py ALLOW (run by tests/check_den_worker.sh W9-4) | the fixed set GAINS am_den_spr_step_neon (called from am_denise_replay on core 1), amended where the list lives, in the shape of R0582's precedent (tests/flip_worker_scan.py "R0582 (A-4, CC-10 F4): fw_clean added", ADR-0084 A-4); once listed, the kernel is entered and scanned by the worker's rules 1-3, 5, 7; mutant MW1 (the name removed -> W9-4 fails on a NEON cores image); R0577 check_hu_elf.sh E3/P3 and the bench scripts' W9 rows then run unedited (the carried F-1 stays the only failure) | AMENDS (a decision of his; 0094.0 CHANGES (5), page Q6 point 5) |

Row 28's callers, each run unedited and recorded by name:
- tests/check_cores_default.sh CD6. Both CD3 images, b-on and b-off, have AMINDS_SMP ON, so BOTH are NEON images and both pass through the token.
- R0463 check_r0463_clauses_bite.sh.
- R0577 check_hu_elf.sh E2/P2 (E3/P3 only after row 29).
- R0571 bss_hotloop_r0571.sh and mutate_r0571.sh BOOTIMG.
- R0525 mutate_disk_observation.sh. Pre-existing: its scratch copy holds no filter (SPEC NP-10.6 (e)).
- R0532 mutate_window_check.sh.
- R0539 fpsimd_filter_test.sh and offbuild_identity.sh.
- R0540 check_reference_recipe.sh and mutate_refbaseline.sh (text only).
- R0543 mutate_default_flip.sh.
- The build_identity_* scripts of R0567-R0578.
- check_fatfs_vendoring.sh, check_pmu_confinement.sh and check_storage_confinement.sh.
- R0566 check_usbhid_move.sh.

GATE 3 PLACEMENT NOTE (2026-12-08; no change of substance). The rows are applied where the texts live, and each amended place carries its bracketed note. One consequence of D3 and D4.2 was not listed in the table, and Gate 3 applied it in the precedent's form (recorded in releases/R0583_NEON_Paths/docs/gate3/gate3_implementation_notes.txt as a finding):
- AMINDS_SIMD_NEON is a new AMINDS_* configuration input of src/hal/rpi4/CMakeLists.txt.
- tests/check_cores_default.sh CD7's closed-world rule therefore requires it in the exemption list, by name, with its reason. R0573-R0578 each added their own input the same way.
- The cores condition does not read the option, so the condition's terms (CD1) are unchanged.


## 0094.R Register

Each row has an owner and a trigger. The rows go in the milestone's state file at the freeze.
- R-NEON-GAIN (new). The gain is an estimate (SPEC NP-9) and is NOT read by the F boot: rule L is a no-regression check (NP-9.0).
  - Owner: the sitting's reader.
  - Trigger: his taking an instrument boot (D_1 on core 1, O_P on core 0, cycles per line against R0558's map). If it is never taken, the gain stays unmeasured.
- R-NEON-S3 (new). STEP 3/STEP 4 of the sprite phase, planar-to-pixel, palette and collision stay scalar; the per-word restructure of den_replay_range is not in this release.
  - Trigger: a per-core reading in which Denise's D_1 is the late side again, or a title whose sprite phase is dominated by present-sprite periods (R0553: 300 present periods a line at Spooky t = 300-345).
- R-NEON-QC (new, closed at birth). The saturating family is excluded from the kernels (FPSR.QC). The family is not on the allow-list, so the scan reports it inside permitted symbols; there is no family list to be incomplete.
- R-NEON-HASH (new). The board's frames and audio against the host's scalar run, through the hash image. Not run under form B: the host runs the same .S.
  - Trigger: any board result that disagrees with the PC.
- R-NEON-ALLOW (new). The allow-list of tools/rpi4_fpsimd_permitted.txt is the written .S. An edit that adds an instruction or a shape adds its manual page in the same commit.
  - Trigger: a scan failure on an unlisted instruction, or any edit of a kernel's text.
- Annotated: R-FLIP-SCAN, R-FLIP-DECL and R-SMP-ASYNC (rows 3, 4, 6). R-DN6 is unchanged ("the acceptance set holds 100").


## 0094.Q What he ratified

The line was "R0583: ratifico", with his answers to the questions of docs/gate1/domanda_breve.txt (built from domanda_ratifica_draft.txt revision 4, checked by question_check_ratifica.txt):
- Q1 Paula: decided by him ("c: tutte e due"), not asked.
- Q2 Form: "a: assembly, forma B (Recommended)". The letter and the form name agree.
- Q3 Scan: "a: elenco chiuso (Recommended)".
- Q4 Host default: "a: sì, NEON di default (Recommended)".
- Q5 Sitting: "a: un avvio, guadagno non misurato (Recommended)".
- Q6 Ratification: "a: ratifico (Recommended)", covering the four changes of his decisions under form B (0094.0 (2)-(5); point (1) does not change).

The text was finalised from his Q2 answer as this section required in the draft:
- The paragraphs written "form A: ... / form B: ..." (D2.1, D2.2, D3, D5, D7, 0094.0 CHANGES (1), 0094.H, rows 5, 7, 8, 12, 14, 15, 25, and the R-NEON-HASH and R-NEON-ALLOW rows) are cut to form B's text.
- The other forms' text stays only in 0094.C.
- D4's expectation text, D4.1 and row 29 are form-independent, and are kept as written.
