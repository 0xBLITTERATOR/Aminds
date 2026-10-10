# R0539 - R-SMP-FLIP: specification (Gate 1), revision 2 (Gate 2 conditions applied)

**Revision log (revision 1 to 2; source `docs/gate2_review.md`; the ADR's log is in `docs/adr_0078.md`).** Revision 1 is kept; every changed passage is marked **[rev 2: Cn/Nn]**. C1: 6.4 (blocks), 6.5 (selftest case and mutant), 6.6, A12. C2: 6.3, 6.6 (stop against repeat; `n(H) < 5`; both silent-hang signatures). C3: 2.7 (non-vacuous scan), 4.1 (mutants), F6. C4: 4.1 (numeric-range lines and mutants). C5: 5.4 (the runners). C6: ADR D3.4 and the sources (this spec cites them in 6.3). C8: 6.1 (the branch). N1: 6.3. N2: 5.3. N5: 5.4 row 3. N9: 2.7. N11: 2.1-2.4. The decisions are the ADR's; where this document and the ADR disagree, the ADR wins.

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy rules 10, 11, 13; Gate 0's dependency analysis, "no escalation"). The decisions are ADR-0078's (`docs/adr_0078.md`, PROPOSED, cited **D n**); this document is their implementable form. Evidence: `docs/gate2_review.md` (the blind Gate 2 review that revision 2 answers), `docs/gate0_research.md` (**G0**), the prototype `docs/prototype/` (**PROTO**: a scratch copy of the R0538 base with the whole change applied; built with the Arm toolchain `aarch64-none-elf-gcc 15.2.rel1`; **non-normative**, it is how the claims below were checked, not what Gate 3 commits). Base commit: `2f9bf3c6` (R0538 frozen; the tree's `src/`, `tests/`, `tools/` and `CMakeLists.txt` are the same at `e5950028`).

Where this document and the ADR disagree, the ADR wins; where either disagrees with a ratified text it annotates, the ratified text is in "Amends / Annotates" of the ADR.

## 0. What the prototype changed in Gate 0's plan (read this first)

| # | Gate 0 said | the prototype showed | consequence here |
|---|---|---|---|
| 1 | five older scripts assert the OFF default or an unchanged `boot.S`/`CMakeLists.txt`: R8, R18; B11, B12, B13; LP4, LP5 | **R10** also fails (`msr cpacr_el1`/`msr cptr_el2` "once, in smp_entry.S"); **B11 also fails for `smp_entry.S` and `smp_rpi4.c`** (the comment and the compact print are removed/changed lines), not only for `CMakeLists.txt`; R0535's unit test T15 (`g_nev == 1`) | SPEC 5.4: nine amended assertions, not eight, and a mechanism (5.3) instead of per-rule exception lists |
| 2 | "instructions of every C-compiled function are the same modulo address-dependent operands" | per symbol, with branch targets and immediates masked: 1,325 symbols, **two differ**: `primary_core` (the hunk) and `hang` (one decoded word: the literal pool's alignment pad) | SPEC 5.2 states exactly that set |
| 3 | `AMINDS_ENGINE_PROFILE` "should be built with -DAMINDS_SMP=OFF, nothing enforces it" | at the base the image does not build at all (`main.c:2691` `g_kbd_model`); `AMINDS_LAYOUT=pin` fails its own contract; both identical with the substrate OFF | ADR Context 6; two register rows; no refusal |
| 4 | the `fpcr` proof result reported as `fp ok` in the boot line | a stored flag was needless: a trap halts before the line; a flag also made R0535's goldens print a spurious line | the line's `core0-fp=ok` is the proof by order (D3.3); no state |
| 5 | the hash image "identical by hash" | the hash image embeds a build identity (the commit, a dirty flag) | the identity is shown from `git archive` extracts, where both read `unknown-dirty` (5.1) |

## 1. Rules of the change (one line each; each is tested in section 5)

1. `AMINDS_SMP` defaults ON; the fault test, the barrier and the line profile default OFF (D1).
2. With `-DAMINDS_SMP=OFF`, plain, Kickstart, board-hash and probe images are byte-identical to the base's (D7.1).
3. The hash and probe configures refuse the default and say what to type; with the explicit OFF they configure and build (D2).
4. `boot.S`: seven instructions, `#ifdef AMINDS_SMP`, after `msr mdcr_el2, x0` and before `ldr x0, =0x30D00800`, `x0` only (D3.1-D3.2).
5. `smp_rpi4_core0_vectors()` reads `fpcr` once, after `VBAR_EL1` is written (D3.3).
6. A nominal release prints one line (G6); a deviation prints the three detailed lines; the research images always print the three (D4).
7. Printing waits for the third core; the release function's event order is unchanged (D4.4).
8. The FP/SIMD scan is a rule over operands, in its own file, with mutants (D3.5).
9. Three comments are reworded, one frozen spec annotated (D5).
10. The older assertions are amended by `unflip` and their own terms (D7.2).

## 2. The edits

**[rev 2: N11]** The hunks of 2.1-2.4 carry the placeholder "RATIFIED by Francesco <date>". Gate 3 writes the **real date and his own words** into every one of them (the CMake comment, the `boot.S` comment and the annotation of 2.4), and rule F7 pins them: a distinctive phrase of each, so that a placeholder left in the source fails F7.

### 2.1 `src/hal/rpi4/CMakeLists.txt` (declared hunk; comments, one default, two message texts)

```diff
@@ the comment block above the option (base lines 211-225): text, no behaviour @@
-# FP/SIMD (Francesco's Q1 (A): special kernels only). OFF by default, and with
-# it OFF the shipped images are BYTE-IDENTICAL: no definition, no source, no
-# banner text (releases/R0535_Secondary_Release/tests/host/offbuild_identity.sh;
-# tests/check_smp_release.sh R7, R8, R18). Flipping the default is R-SMP-FLIP's
-# (ADR-0074 D1.5), not this release's.
+# FP/SIMD (Francesco's Q1 (A): special kernels only). R0539 (ADR-0078 D1,
+# RATIFIED by Francesco <date>) flipped the default to ON: every board image
+# carries the substrate unless it is built with -DAMINDS_SMP=OFF, and with it
+# OFF the images are BYTE-IDENTICAL to the pre-flip ones (no definition, no
+# source, no banner text, no boot.S hunk: releases/R0539_SMP_Flip/tests/host/
+# offbuild_identity.sh; tests/check_smp_release.sh R7, R8, R18).
 #
 # AMINDS_SMP_FAULT_TEST is the sitting-only image (Q4) in which core 2 makes a
 # bad load and core 3 executes hvc. Refused without AMINDS_SMP (a stale option
-# must not silently do nothing), and AMINDS_SMP is refused with the substrate
-# probe (m9: the probe clears .bss again at EL2; a combination nobody sits is
-# not offered) and, in the board-hash block below, with AMINDS_BOARD_HASH.
+# must not silently do nothing). AMINDS_SMP is refused with the substrate probe
+# (m9: the probe clears .bss again at EL2; a combination nobody sits is not
+# offered) and, in the board-hash block below, with AMINDS_BOARD_HASH: the hash
+# and probe images are built with an explicit -DAMINDS_SMP=OFF (ADR-0078 D2).
-option(AMINDS_SMP "R0535 (ADR-0074): release cores 1-3 into an idle loop with their own stacks, vectors and FP/SIMD (OFF = byte-identical shipped images)" OFF)
+option(AMINDS_SMP "R0535 (ADR-0074), default ON since R0539 (ADR-0078 D1): release cores 1-3 into an idle loop with their own stacks, vectors and FP/SIMD, and enable core 0's FP/SIMD (OFF = the pre-R0539 images, byte for byte; the hash and probe images need OFF)" ON)
-    message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON is refused - ... (No Magic: a combination nobody sits is not offered)")
+    message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON is refused - ... (No Magic: a combination nobody sits is not offered). R0539: AMINDS_SMP defaults to ON - build the probe image with -DAMINDS_SMP=OFF")
-        message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused - the hash image's capture is parsed by a tool (ADR-0070) and the [SMP] lines would corrupt it")
+        message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused - the hash image is the proof that the board computes what the host computes and no board hash capture with the substrate exists (ADR-0078 D2). R0539: AMINDS_SMP defaults to ON - build the hash image with -DAMINDS_SMP=OFF")
```

(the ellipsis in the probe message stands for the unchanged middle of the line; the complete, applied hunk is `docs/prototype/declared/src__hal__rpi4__CMakeLists.txt.patch`). The prefixes `R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON is refused` and `R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused` are kept: R18, B13, LP4 match them. CMake wraps a long message across lines; the rules normalise whitespace (`re.sub(r"\s+", " ", ...)`) before matching [observed: R18's old `replace("\n", " ")` missed the new probe message and was changed, 5.4].

No other line of any `CMakeLists.txt` changes in `src/hal/rpi4` (the sources, the definition, the banner token and the board-hash block's structure are as before). The root `CMakeLists.txt` gains only the registration of R0539's tests (D8).

### 2.2 `src/hal/rpi4/boot.S`: the hunk (declared)

Inserted between `msr mdcr_el2, x0` and the comment "Enter EL1 with a KNOWN SCTLR_EL1":

```asm
#ifdef AMINDS_SMP
    /* R0539 (ADR-0078 D3; R-SMP-FP0, ADR-0074 A-Q3 (a)): core 0's FP/SIMD
     * enable, the same two controls smp_entry.S steps 11-12 write on
     * cores 1-3. CPTR_EL2.TFP is EL2's and EL2 is unreachable after the
     * drop; CPACR_EL1.FPEN is written here too, at EL2, because an EL1
     * write would trap to EL2 if CPTR_EL2.TCPAC were set (ADR-0074 D5.2).
     * Both reset UNKNOWN. Read-modify-write, so the bits the firmware
     * left stay as they are. The isb makes both effective before the
     * eret; smp_rpi4_core0_vectors() proves it at EL1 with an fpcr read.
     * Only in AMINDS_SMP images: with the option OFF this block does not
     * exist and the image is the pre-flip one. */
    mrs     x0, cptr_el2
    bic     x0, x0, #(1 << 10)      /* TFP */
    msr     cptr_el2, x0
    mrs     x0, cpacr_el1
    orr     x0, x0, #(3 << 20)      /* FPEN = 0b11 */
    msr     cpacr_el1, x0
    isb
#endif
```

**Assembled** [observed, PROTO]: `0x8004c  mrs x0, cptr_el2` ... `0x80064  isb`, 28 bytes, then `ldr x0, =...` at `0x80068`; `-E -P -x assembler-with-cpp` of the OFF form equals the base's and equals `releases/R0534_Substrate_Probe/tests/host/boot_S_baseline.pp`; the ON form is the base's plus exactly these seven lines (with the macros unexpanded: `bic x0, x0, #(1 << 10)`, `orr x0, x0, #(3 << 20)`).

### 2.3 The comments (declared; comment only, invisible to the assembler)

**`boot.S` lines 5-11**, replaced by:

```
 * The Pi 4 firmware, with arm_64bit=1 in config.txt, loads kernel8.img
 * at physical address 0x80000 and starts core 0 there directly. Any
 * core that reaches _start with a non-zero core number (MPIDR_EL1 & 3)
 * is independently re-checked and parked here (Manifest Sec 4.6, "No
 * Magic"), so this code is correct standalone regardless of what the
 * firmware does before it gets control. That is all the loop below
 * does. On this firmware cores 1-3 are parked in its own spin table
 * (ADR-0073 S3, hypothesis-grade) and are not expected to reach _start
 * at all. In AMINDS_SMP images (the default since R0539, ADR-0078 D1)
 * core 0 releases them from that spin table once the MMU is on
 * (smp_rpi4.c; ADR-0074 D2; observed on the board by R0535) and they
 * run smp_entry.S, not this file; with AMINDS_SMP=OFF they stay in the
 * stub.
```

(the first sentence, about the firmware and `kernel8.img`, is unchanged). **`smp_entry.S` lines 214-216**, inside `#ifdef AMINDS_SMP_FAULT_TEST`, replaced by:

```
    /* ADR-0074 D8.4 (Q4): the sitting-only fault image. Each core waits 2 s on the counter so that
     * core 0's [SMP] boot lines (printed synchronously right after the releases) are out before any
     * fault; the first status line comes about 5 s after the release and already carries the latched
     * WARNINGs (R0535 Gate 4 F3, reworded by R0539). Then core 2 loads from an address whose
     * level-1 descriptor is invalid, core 3 executes hvc, core 1 stays healthy. */
```

R-rules that read `smp_entry.S` through `strip_comments` are unaffected [observed: R24-R29 pass].

### 2.4 The annotation of the frozen `releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md:20-24`

Inserted after line 24, as a blockquote (the frozen text is not rewritten):

```
> **[Annotated by ADR-0078 (R0539), RATIFIED by Francesco <date> ("<his words>").]** "A future Release that wants to use cores 1-3 would replace this parking loop with real spin-table wakeup logic, not remove it" - the loop was kept (`boot.S`: the `park_loop` of any core that reaches `_start`), and the wake-up was added beside it: `src/hal/rpi4/smp_rpi4.c` releases cores 1-3 from the firmware's spin table and `src/hal/rpi4/smp_entry.S` is their entry (ADR-0074 D2-D4, R0535; ADR-0008 Amends 1). In `AMINDS_SMP` images (the default since R0539) cores 1-3 run that path and not this one.
```

### 2.5 `src/hal/rpi4/smp_rpi4.c` (declared hunk; ON images only)

The complete applied diff is `docs/prototype/declared/src__hal__rpi4__smp_rpi4.c.patch` (200 lines). The new or changed code, normative:

```c
/* ADR-0078 D4: the research images ... always print the three detailed lines ... */
#if defined(AMINDS_SMP_FAULT_TEST) || defined(AMINDS_SMP_BARRIER) || defined(AMINDS_LINE_PROFILE)
#define SMP_LONG_LINES 1
#endif

/* seam, in the #ifndef SMP_HOST_SEAM block, beside smp_wr_vbar_el1 */
static inline uint64_t smp_rd_fpcr(void) { uint64_t v; __asm__ volatile("mrs %0, fpcr" : "=r"(v) :: "memory"); return v; }

typedef struct { int fp_ok, join_ok, stk_ok, hyp_b, hyp_c; } smp_judge_t;
static smp_judge_t smp_judge(unsigned n, const smp_rel_t *o, uint64_t canary);   /* the three expressions of G1's fp=, join=, stk=
                                       and the hyp B/C letters, moved from smp_print_arrived unchanged: one definition */
static int smp_nominal(unsigned n, const smp_rel_t *o, uint64_t canary)
{   /* result == SMP_R_ARRIVED && fp_ok && join_ok && stk_ok && hyp_b && hyp_c
       && e_f_valid == 0 && l_f_valid == 0 && l_state != SMP_ST_FAULT */ }

#ifndef SMP_LONG_LINES
static void smp_print_compact(const smp_rel_t *o)    /* G6 */
{   uart0_puts("[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=");
    for (n = 1u; n <= SMP_NSEC; n++) { if (n != 1u) uart0_puts("/");
        smp_put_dec(smp_ticks_us(o[n].rec.l_arrival - o[n].t0, o[n].freq)); }
    uart0_puts("\n"); }
#endif

void smp_rpi4_core0_vectors(void)
{   smp_wr_vbar_el1((uint64_t)(uintptr_t)smp_vectors_el1);
    (void)smp_rd_fpcr();   /* the proof of boot.S's enable; a trap here is the FATAL line and a halt */ }

void smp_rpi4_release_all(void)
{   ...                                  /* locals: smp_rel_t o[SMP_NSEC + 1] = {{0}}; uint64_t canary[SMP_NSEC + 1] = {0}; int nominal = 1; */
    /* unchanged: the refusal paths, the canaries, the published registers, freq */
    for (n = 1u; n <= SMP_NSEC; n++) {                   /* NO printing in this loop */
        smp_release_core(n, freq, &o[n]);
        g_smp.result[n] = o[n].result;
        if (o[n].result == SMP_R_SPIN_NONZERO) { continue; }
        smp_latch_from_rec(n, &o[n].rec);
        if (o[n].result == SMP_R_ARRIVED) { g_smp.arrived[n] = 1; canary[n] = smp_fetch(SMP_STACK_BASE(n)); }
    }
    for (n = 1u; n <= SMP_NSEC; n++) { nominal = nominal && smp_nominal(n, &o[n], canary[n]); }
#ifndef SMP_LONG_LINES
    if (nominal) { smp_print_compact(o); return; }
#else
    (void)nominal;
#endif
    for (n = 1u; n <= SMP_NSEC; n++) {                   /* G3 / G1 / G2, as before, in core order */
        if (o[n].result == SMP_R_SPIN_NONZERO) { ...G3... } else if (o[n].result == SMP_R_ARRIVED) { smp_print_arrived(n, &o[n], canary[n]); }
        else { smp_print_timeout(n, &o[n]); }
    }
}
```

Invariants the code keeps [observed]: the sequence of seam calls in `smp_rpi4_release_all` is the same as before (the canary fetch stays where `smp_print_arrived`'s argument evaluation put it), so R0535's `golden_event_order.txt` matches in both forms; `smp_release_core` (noinline) and its `sev` are untouched (R2, R3); the unit's stores are the same kinds (R16). The header comment of the file gains the two sentences shown in the patch.

### 2.6 `src/hal/rpi4/smp_entry.S`: the comment of 2.3 only.

### 2.7 `tools/rpi4_fpsimd_filter.sh` (new) and `tools/check_rpi4_boot_image.sh` (edited)

`docs/prototype/rpi4_fpsimd_filter.sh` is the filter, normative in its logic: reads `objdump -d` on stdin; for every line with at least three TAB-separated fields, prints `mnemonic[TAB operands]` when

1. the mnemonic matches `^(fmov|fadd|fsub|fmul|fdiv|fcvt)([^A-Za-z0-9_]|$)`, or the instruction text matches `(ldr|str)<ws>[qds][0-9]` or `dup<ws>v[0-9]` (R0468's list, kept as a union), **or**
2. the operand field, after removing `<...>`, numeric immediates (`#?-?0x[0-9a-fA-F]+`, `#-?[0-9]+`), matches `(^|[^A-Za-z0-9_.])[vqdshb]([0-9]|[12][0-9]|3[01])([^A-Za-z0-9_]|$)`.

`check_rpi4_boot_image.sh` pipes `objdump -d` through it (`FPSIMD=$(... | bash "$(dirname "${BASH_SOURCE[0]}")/rpi4_fpsimd_filter.sh")`), keeps the `[ -n "${FPSIMD}" ]` test and the first-ten-lines print, and restates its three prose passages (the header at `:41`, the "guarantee is unchanged" comment at `:99-104`, the FAIL text at `:111`; the PASS text becomes "no floating-point/SIMD instruction or register operand in disassembly (instruction columns)"). The tool guard (R0468) is untouched.

**[rev 2: C3] The scan is not allowed to pass vacuously.** Revision 1 said "the guard's three tools are not joined by a fourth"; that is the problem, not the cure: the filter *is* a fourth tool, and a guard that passes because its tool is absent is R0468's defect class. In the pipeline above, a missing, unreadable or renamed filter makes `bash` print an error to stderr, `FPSIMD` is empty, and the clause printed `[PASS] no floating-point/SIMD instruction or register operand in disassembly` (reproduced by the Gate 2 reviewer). Required of `check_rpi4_boot_image.sh` (Gate 3 builds it, F6 tests it):

1. `FILTER="$(dirname "${BASH_SOURCE[0]}")/rpi4_fpsimd_filter.sh"`; the clause **fails** with a message that the scan is broken unless `[ -f "${FILTER}" ] && [ -r "${FILTER}" ]`.
2. **Embedded controls**, run through the same filter before the image is read, in `objdump`'s TAB-separated form: a **mnemonic control** `printf '   80000:\t1e222820 \tfadd\ts0, s1, s2\n'` must print a line containing `fadd`; an **operand-only control** `printf '   80004:\t6e311e10 \teor\tv16.16b, v16.16b, v17.16b\n'` (not on R0468's list; only the register rule catches it) must print a line containing `v16`; a **clean control** `printf '   80008:\td53b4400 \tmrs\tx0, fpcr\n'` must print nothing. Any miss is `[FAIL] the FP/SIMD scan is broken (control <name>)`, not a statement about the image.
3. The filter's exit status is not trusted (it is 0 by design); the output is.

Mutants (each must make F6 fail): the filter file removed; the filter replaced by `exit 0`; replaced by `cat` (the clean control prints); with the operand alternative dropped (the operand control is silent); the controls deleted from the check; the `[ -f ]` test deleted. *Alternative considered:* keep the awk inline in the check and test its extracted text; not taken, because the standalone file is what the mutation test of 4.1 runs. **[rev 2: N9]** By design, `mrs`/`msr` of `fpcr`/`fpsr` pass: a stray hand-written `msr fpcr, x0` is not caught by this scan.

## 3. The console output

### 3.1 Forms (D4)

| image | nominal release | a deviation | status line |
|---|---|---|---|
| default (`AMINDS_SMP` ON, none of the three research options) | **G6**, one line | G1/G2/G3 for cores 1, 2, 3 in order, no G6 | ` smp=a/3 wk=x/y/z` (+ WARNINGs), unchanged |
| `AMINDS_SMP_FAULT_TEST`, `AMINDS_SMP_BARRIER`, `AMINDS_LINE_PROFILE` | G1 x3 (as R0535) | G1/G2/G3 x3 (as R0535) | as ADR-0075/0076 |
| refusals | `[SMP] refused: ...` (G4), unchanged | | |
| core 0 fault | `[SMP] FATAL core 0 ...` (G5), unchanged, now in every default image | | |

### 3.2 G6

`[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=<a>/<b>/<c>`

`^\[SMP\] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=[0-9]+/[0-9]+/[0-9]+$` - after marker 4 and before marker 5, exactly once per default boot, or not at all (then the G1/G2/G3 set). `<a>`, `<b>`, `<c>` are `smp_ticks_us(l_arrival - t0, freq)` of cores 1, 2, 3, the same quantity as G1's `arr_us=`. [observed: 88 bytes for 100/200/300 against 1,662.]

### 3.3 `tests/host/check_flip_grammar.sh` (R0539's own; R0535's is not edited)

Re-implements R0535's rules (G1-G5, ST, W1, W2, per-boot, banner by `=== Aminds IMAGE: <name> [<config>] ===`) and adds, per boot: `default` = the config holds `smp=on` and none of `smp-fault-test=on`, `smp-bar=on`, `line-profile=on`; `research` = `smp=on` and one of them; `off` = no `smp=on`.

- **default:** between marker 4 and marker 5 either exactly one G6 and no G1/G2/G3, or exactly the core lines 1, 2, 3 in order (or one G4); a G6 together with a core line is a failure. The grammar checks shape only; the relation between G6 and the status lines (` smp=3/3` throughout) is the sitting's V2.
- **research:** R0535's rule (three core lines in order or one G4); a G6 is a failure.
- **off:** no `[SMP] ` line, no ` smp=` field, no `WARNING smp:`.
- A capture that ends before marker 5 passes if every line it has is in the grammar and in order, and says so.

Unit mutants for the grammar (in `run_unit_tests.sh`): G6 in a research boot; G6 and a G1 in one default boot; G6 twice; a default boot with two core lines; `arr_us=` with a non-digit; ` hyp=ABD`; a G6 after marker 5; lowercase `core0-fp=OK`.

## 4. The widened scan, the host unit test

### 4.1 The scan's sample and its mutants (`tests/host/fpsimd_filter_test.sh`)

**[rev 2: C4] The sample is revision 2's `docs/prototype/fpsimd_filter_mutants_rev2.S` (48 instructions: revision 1's 34 plus ten FP/SIMD lines with registers numbered 9-31 and four clean lines with `x10`-`x29`, `w21`, `w22`); the filter must print exactly its 31 FP/SIMD lines and none of its 17 clean lines** (`docs/prototype/fpsimd_filter_result_rev2.txt`). The ten added lines are chosen so that the mnemonic list of R0468 does not catch them (only the register rule does): `eor v16.16b, v16.16b, v17.16b`, `stp d14, d15, [sp]`, `ldp q20, q21, [x0]`, `fmsub s29, s28, s27, s26`, `movi v30.16b, #0`, `ld1 {v31.4s}, [x0]`, `mov v10.16b, v11.16b`, `fabs d9, d8`, `st1 {v12.4s}, [x0]`, `fneg d19, d18`; the four clean ones are `add x10, x11, x12`, `mov x29, sp`, `ldp x29, x30, [sp]`, `cmp w21, w22`. Revision 1's sample had no register numbered 10-29, so a mutant that dropped `[12][0-9]` survived it (reproduced: 21 of 21 on revision 1's sample, 24 of 31 on revision 2's).

Revision 1's text, kept: the 34-line assembly file `docs/prototype/fpsimd_filter_mutants.S` is assembled with the cross compiler and disassembled; the filter must print **exactly the 21 FP/SIMD lines** (`movi`, `eor v`, `ld1`, `fcmp`, `scvtf`, `fneg`, `umov`, `ldp q`, `stp d`, `ins`, `fmov x0, d0`, `mov v`, `cnt`, `addv b`, `ldr h`, `str b`, `fcsel`, `fadd`, `dup`, `ldr q31`, `fmadd`) and **none of the 13 clean lines** (`mrs x0, fpcr`, `msr fpsr, x0`, `mrs x1, cpacr_el1`, `msr cptr_el2, x2`, `mrs x3, s3_0_c15_c2_0`, `sub sp, sp, #0xd0`, `b`/`bl`/`ldr x0, <label>`/`cbz`/`tbnz` to a symbol, `add x0, x1, w2, uxtw #2`, `dsb sy`) [observed: 21 and 0]. R0468's pattern alone reports 4 of the 21.

Mutants of the filter (each must make the test fail): drop the operand alternative (back to R0468: 4 of 21); restrict the register class to `v`; drop `h` and `b`; drop the `<...>` removal and add a clean line `b 80000 <b1>` to the sample; drop the immediate removal and add a clean line with `#0xb1`; read the address column (a clean line at address `...fadd0:` as R0463 found); treat `mrs`/`msr` specially wrongly (add `fpcr` to the token class); require the register at the start of the operand field only. **[rev 2: C4] Numeric-range mutants** (each must fail the rev 2 sample; the first three survive revision 1's sample): drop `[12][0-9]` from the register-number alternation (24 of 31); drop `3[01]` (29 of 31); single digit only (22 of 31); register class `[a-z]` instead of `[vqdshb]` (44 of 31, killed by the clean `x10` lines). **[rev 2: C3]** The mutants of 2.7 (filter removed; `exit 0`; `cat`; operand alternative dropped; controls deleted) belong to the same test.

### 4.2 The real images

The boot-image check passes (40 clauses each) on the ON plain, Kickstart, fault and barrier images and on the OFF plain, Kickstart, hash and probe images [observed]; no false positive on a literal pool (R-FLIP-SCAN).

### 4.3 The host unit test of the release (`tests/host/run_unit_tests.sh`, `test_flip.c`)

- R0535's `run_unit_tests.sh` compiles with `-DSMP_HOST_SEAM -DSMP_LONG_LINES` (the amended line, 5.4 item 13), and `test_smp_rpi4.c` gains the fake `static uint64_t smp_rd_fpcr(void) { ev("FPCR"); return 0; }` and T15 expects `g_nev == 2`, `VBAR` then `FPCR`. With these, T1-T18 and the T17 captures pass unchanged (123 checks, goldens unedited) [observed].
- `test_flip.c` (R0539's own) `#define main r0535_main` / `#include "<R0535 tests/host>/test_smp_rpi4.c"` / `#undef main` and compiles **without** `SMP_LONG_LINES`, then drives the harness's fakes: **F-U1** nominal: output equals the G6 line byte for byte and is the whole output; **F-U2** the event log of that run equals R0535's `golden_event_order.txt`; **F-U3** each of nine deviations yields the three detailed lines, in order, and no G6: core 2 never arrives; core 1 spin non-zero (G3); `l_fp_ok = 0`; `l_ttbr0` wrong (join); `l_stk_ok = 0`; canary overwritten; `e_curel` not EL2; `e_f_valid = 1`; `l_state = SMP_ST_FAULT`; **F-U4** a second compile **with** `-DSMP_LONG_LINES` and a nominal release prints G1 x3 (R0535's own output); **F-U5** the output of every case passes `check_flip_grammar.sh` as a default boot (research boot for F-U4); **F-U6** the `[SMP] refused:` lines are unchanged. A prototype of F-U1/F-U3 ran in the harness (`docs/prototype/test_flip_adhoc.c`, `adhoc_output.txt`: 5 checks, 0 failed).
- Mutants (in `mutate_flip.sh`): `smp_nominal` drops a term (nine mutants, one per term); G6's text altered; print moved into the loop (changes the event order or the output); `SMP_LONG_LINES` undefined for the barrier option; `nominal` initialised 0; the compact path taken in long mode.

## 5. Identity, the amended assertions, R0539's own rules

### 5.1 Identity by hash (`tests/host/offbuild_identity.sh record|check`, in the form of R0537's)

Builds in fixed directories from the two trees (`record` at the base commit extracted with `git archive`, `check` at R0539's), image name `r0539-identity`, the Kickstart ROM required (a missing ROM fails, it does not skip), the sha256 and size of `kernel8.img` and of the ELF:

| label | extra cmake arguments (the base builds without `-DAMINDS_SMP`; R0539's with `-DAMINDS_SMP=OFF`) | prototype result |
|---|---|---|
| plain | - | equal: `a7783780...` 609,028 bytes |
| kickstart | `-DAMINDS_KICKSTART_ROM=<rom>` | equal: `5e1db7f3...` 891,956 |
| hash | Kickstart + `-DAMINDS_BOARD_HASH=ON` (both trees extracted outside any repository: both identities read `unknown-dirty`) | equal: `4724c9ff...` 911,968 |
| probe | `-DAMINDS_SUBSTRATE_PROBE=ON` | equal: `490ad1aa...` 615,372 |

ELFs equal as well in all four [observed; `docs/prototype/identity_results.txt`]. Further checks:

- **(a)** the default Kickstart image equals the explicit `-DAMINDS_SMP=ON` one (`72c82232...` 913,140 on the prototype) [observed].
- **(b)** declared difference of the ON image, per symbol: `symcmp.py` (`docs/prototype/symcmp.py`) on the default Kickstart ELF against the same tree with the `#ifdef AMINDS_SMP` hunk of `boot.S` deleted: same 1,325 symbols; the differing set is exactly `{primary_core, hang}`; `primary_core` = the base's 21 instructions + the seven; `hang` = one more decoded word [observed]. The two builds' `flags.make` files are equal and hold `-mgeneral-regs-only`.
- **(c)** `tools/check_rpi4_boot_image.sh` passes on every image above.
- **(d)** no OFF configure's generated build files name `smp_rpi4`, `smp_entry` (as R0535's J1 (c) did).
- **(e)** *the sitting's S image*: the S recipe of 6.1 built from the base commit (`git archive 2f9bf3c6`) equals, by hash of `kernel8.img`, the same recipe built from R0539's tree with `-DAMINDS_SMP=OFF`, for both titles.
- The frozen sitting images (K-SMP, K-BAR, K-LP) are **not** rebuilt and compared: they differ from `HEAD` by the declared hunk (ADR Consequences).

`baseline_hashes.txt` is recorded once, before Gate 3's first source edit (R0537's procedure).

### 5.2 What is untouched, shown (`tests/host/untouched_set.sh`, R0537's form)

`git diff --name-only <base>` plus untracked files, intersected with `src/machine/`, `src/hal/*.c` outside `rpi4/`, `include/aminds/`, `reference/` and `tests/`: only the declared files may appear. Declared: `tests/check_smp_release.sh`, `tests/check_smp_barrier.sh`, `tests/check_line_profile.sh`, `tests/check_smp_flip.sh` (new). `check_reference_frozen.sh` passes. `mmu.c`, `mmu.h`, `link.ld`, `uart0.*`, `config.txt`, `smp_layout.h`, `main.c` equal the base byte for byte.

### 5.3 The mechanism: `unflip(path)`

In each of the three scripts that compare a file with a base commit, one function (identical text, 12 lines; `docs/prototype/flip_prototype.patch` has it):

```python
def unflip(rel):
    p = os.path.join(ROOT, rel)
    pf = os.path.join(ROOT, "releases/R0539_SMP_Flip/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf):
        return p
    fd, out = tempfile.mkstemp(prefix="r0539_unflip."); os.close(fd)
    r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, p, pf], capture_output=True, text=True)
    return out if r.returncode == 0 else None
```

returns the path of the file with R0539's declared hunks reverse-applied (zero fuzz), the file's own path when it has no declared hunk, and `None` when the hunks do not apply (a rule that gets `None` fails with "R0539's declared hunks do not reverse-apply"). The declared set, committed in `releases/R0539_SMP_Flip/tests/host/declared/` (the prototype's, for reference, in `docs/prototype/declared/`): `src__hal__rpi4__CMakeLists.txt.patch`, `src__hal__rpi4__boot.S.patch`, `src__hal__rpi4__smp_entry.S.patch`, `src__hal__rpi4__smp_rpi4.c.patch`, `tests__check_smp_release.sh.patch`; each is `diff -u` from the base blob to the final file, cut once at the end of Gate 3.

**Rule F3 (R0539's own)** pins them: the sha256 of each is written in `tests/check_smp_flip.sh`; each reverse-applies to give exactly `git show <base>:<path>`; no other file has a declared patch. **[rev 2: N2]** A later edit of a declared file outside its hunks fails **the downstream comparison** of the old rules (R8/B12 byte equality with the base; B11/LP5 stripped-text equality), not the reverse application itself: `patch -R -F 0` tolerates edits elsewhere and offsets (confirmed by mutation: a stray comment line, `#0x3C5` to `#0x3C4`, a stray `msr cptr_el2, x0` after `hang` each failed R8). Residual, as before the flip: B11/LP5 accept an added comment or blank line in `CMakeLists.txt` outside the hunks. `unflip` raises (a Python traceback, failing closed) if `patch` is not installed. A re-cut patch fails F3's pin until reviewed; the patches are cut at the end of Gate 3 and cannot be reviewed before, so the pins and the second reader are the control (N12).

### 5.4 The amended assertions (each: the rule, what it asserted, the amendment, the mutant)

| # | script / rule | asserted | amendment (prototype: `docs/prototype/flip_prototype.patch`) | mutant (added to the runner) |
|---|---|---|---|---|
| 1 | `check_smp_release.sh` **R8** | `mmu.c mmu.h boot.S link.ld uart0.c uart0.h` equal the base byte for byte | the file read is `unflip("src/hal/rpi4/" + f)` | boot.S edited outside the hunk (`#3C5` to `#3C4`): R8 and F3 fail; hunk patch altered: F3 fails |
| 2 | `check_smp_release.sh` **R10** | `msr cpacr_el1` and `msr cptr_el2` occur once in `src/hal/rpi4` and that once is in `smp_entry.S` | `sorted(...) == [("boot.S", 1), ("smp_entry.S", 1)]` for each register | a second `msr cpacr_el1` in `boot.S`; the `boot.S` hunk deleted; an `msr cptr_el2` in `main.c` |
| 3 | `check_smp_release.sh` **R18** | `AMINDS_SMP` and `AMINDS_SMP_FAULT_TEST` are options "defaulting OFF"; the refusals; three scratch configures | `AMINDS_SMP` defaults ON (the regex holds the default per option); the "fault test without SMP" configure gains `-DAMINDS_SMP=OFF`; two configures added that must be **refused** with the new texts (the probe with the default, the hash with the default: `build the probe image with -DAMINDS_SMP=OFF`, `build the hash image with -DAMINDS_SMP=OFF`); two that must **succeed** (probe and hash with `-DAMINDS_SMP=OFF`); all message matches normalise whitespace. **[rev 2: N5]** R18's `continue` when the Kickstart ROM is absent (as the original did) is replaced by a printed `[SKIP] R18 <configure>: Kickstart ROM absent` for each of the four hash/probe configures; Gate 4 accepts no SKIP | option default flipped back to OFF; the probe message loses its instruction; the hash refusal deleted; the probe refusal made unconditional (the explicit-OFF configure then fails) |
| 4 | `check_smp_barrier.sh` **B11** | for the eight edited files: no removed line against R0536's base; the seven code files minus their `#ifdef AMINDS_SMP_BARRIER` blocks are the base byte for byte; every added CMake line is a comment, the option, its message or inside a barrier `if` | the loop reads `pu = unflip(p)` for the diff, the CMake ranges and the stripped text | an edit of `smp_rpi4.c` outside the declared hunk; an edit of `smp_entry.S` outside it; a CMake line added outside the barrier blocks and outside the hunk |
| 5 | `check_smp_barrier.sh` **B12** | `boot.S`, `mmu.c`, ... equal the base; `check_smp_release.sh`, `check_pmu_confinement.sh` equal the base | `now` is read from `unflip(p)` (boot.S; check_smp_release.sh) | `check_smp_release.sh` edited outside R8/R10/R18's amendments; `check_pmu_confinement.sh` edited |
| 6 | `check_smp_barrier.sh` **B13** | the barrier option defaults OFF; its four refusals, each by a scratch configure; among them "without AMINDS_SMP" with `-DAMINDS_SMP_BARRIER=ON` and the ROM | that configure gains `-DAMINDS_SMP=OFF` (the SMP default is ON); nothing else | the "needs AMINDS_SMP" refusal deleted |
| 7 | `check_line_profile.sh` **LP4** | six scratch configures refused, among them "without AMINDS_SMP" | that configure gains `-DAMINDS_SMP=OFF` | the same deletion |
| 8 | `check_line_profile.sh` **LP5** | `CMakeLists.txt` has no removed line against R0537's base; every added line is a comment, blank, the option, its message or inside a profile `if` | the diff and the ranges read `unflip("src/hal/rpi4/CMakeLists.txt")` | a CMake line added outside the blocks and the hunk |
| 9 | R0535's unit test | `test_smp_rpi4.c` T15: `g_nev == 1` (VBAR only); `run_unit_tests.sh` compiles without long lines | the fake `smp_rd_fpcr` (event `FPCR`), T15 expects two events; the compile line gains `-DSMP_LONG_LINES` (4.3) | `core0_vectors` without the `fpcr` read (T15 fails); the read before the VBAR write |

**Not amended** [observed to pass unedited on the prototype]: `check_substrate_probe.sh` (R6/R6b/R7), `check_pmu_confinement.sh`, R0535's `check_log_grammar.sh`, R0536's `run_unit_tests.sh`, `check_rpi4_driver_syntax.sh`, all other rules of the three scripts. After the amendments the prototype gives: `check_smp_release.sh` 30 PASS; `check_smp_barrier.sh` 19 PASS + 1 SKIP (B14, needs a K-SMP ELF: Gate 3 runs it with `BAR_KSMP_BUILD_DIR`); `check_line_profile.sh` 12 PASS + 1 SKIP (LP13, needs `LP_BUILD_DIR`); `check_substrate_probe.sh` 19 PASS; `check_pmu_confinement.sh` 1 PASS; and the object-level rules of R0535 pass on real build directories (K-SMP-FAULT and the default Kickstart image, 30 PASS each) [observed]. The mutation runners `mutate_smp.sh` (54), `mutate_smp_bar.sh` (79), `mutate_lprof.sh` (61) keep every one of their mutants and every one must still be killed; the new mutants of the table are added to the runner of the script they amend. **[rev 2: C5] "Run unchanged" (revision 1) was wrong:** each runner's `fresh()` builds its scratch tree from `src`, `include`, `third_party`, `tools`, `firmware`, three named files and its own host directory; it does not copy `releases/R0539_SMP_Flip/tests/host/declared/`, so `unflip()` returns the file itself, R8 compares the hunk-bearing `boot.S` with the base and the unmutated copy fails (`[FAIL] R8: boot.S differs from the base 3977983b`, reproduced by the Gate 2 reviewer on a scratch tree built the same way; the runner's rule "the unmutated copy must pass FIRST" then aborts it); the barrier and line-profile runners likewise. Required, therefore:

1. each of the three runners' `fresh()` is amended to **copy the declared directory** (`releases/R0539_SMP_Flip/tests/host/declared/`) and keeps the pins (F3's sha256 values are not edited);
2. **the runner's baseline run (the unmutated copy) must pass** before any mutant is run, as the runners' own rule says; a baseline that fails aborts the runner and Gate 3 does not close;
3. **each mutant must be killed by the rule it targets**: the runner records which rules failed and the mutant counts as killed only if the *targeted* rule's `[FAIL]` line is among them. A mutant aimed at a `boot.S` constant (R26 and similar, and the F2 mutants) is also seen by R8, which compares `boot.S` with the base through `unflip`; a kill by R8 alone does not count, so for such a mutant the table names the targeted rule and the runner checks that it fires too.

### 5.5 `tests/check_smp_flip.sh` (R0539's structural check; rules F1-F10, mutants in `tests/host/mutate_flip.sh`)

| rule | asserts | mutants |
|---|---|---|
| **F1** options | `AMINDS_SMP` ON; fault test, barrier, line profile OFF; the refusals and their texts (D2.2); scratch configures: default plain OK; probe+default refused; hash+default refused; probe+OFF OK; hash+OFF OK; `-DAMINDS_SMP_BARRIER=ON` (ROM) alone OK; `-DAMINDS_SMP=OFF -DAMINDS_SMP_BARRIER=ON` refused | default OFF; text without the instruction; a refusal deleted; SMP-OFF barrier accepted |
| **F2** `boot.S` | preprocessed without `AMINDS_SMP` equals the base's and `boot_S_baseline.pp`; with it equals the base's plus exactly the seven lines of 2.2, in order, immediately after `msr mdcr_el2, x0` and before `ldr x0, =0x30D00800`; the hunk names only `x0` among the general registers; no other `msr`/`mrs` is added; the hunk lies before `eret` | hunk outside `#ifdef`; `#(1 << 9)`; `(2 << 20)`; `isb` missing; hunk after `msr sctlr_el1`; hunk after `at_el1:`; a second `msr cpacr_el1`; `x19` as scratch; hunk above the `mdcr_el2` clear |
| **F3** declared hunks | 5.3's pins and reverse application; only the five files | altered patch; a stray patch for `mmu.c` |
| **F4** the proof | in `smp_rpi4.c`'s object: in `smp_rpi4_core0_vectors`, `msr vbar_el1` then `isb` then exactly one `mrs xN, fpcr`; no other `mrs ..., fpcr` in the object; `main.c`'s call sites as R7 | the read before the write; two reads; the read in `release_all` |
| **F5** print structure | `smp_rpi4_release_all` has no `uart0_puts`/`smp_print_*` call inside its first loop; the compact path is under `#ifndef SMP_LONG_LINES`; `SMP_LONG_LINES` is defined exactly for the three options; G6's literal equals 3.2's; `smp_nominal` holds the nine terms | print in the loop; macro list short one option; G6 text changed; a term missing |
| **F6** scan | 4.1's sample through the filter; `check_rpi4_boot_image.sh` pipes through the filter; its prose no longer states "never configured" unqualified | 4.1's mutants |
| **F7** comments | the three new texts present (a distinctive phrase of each); the three old phrases absent from `boot.S` and `smp_entry.S`; the annotation present in `boot_sequence.md` | old phrase restored; annotation missing |
| **F8** FP-neutrality | `flags.make` of the ON build with and without the hunk equal and both hold `-mgeneral-regs-only`; 5.1 (b)'s differing set is exactly `{primary_core, hang}` | a C-level change in an unrelated function; a flag change |
| **F9** sitting rule | `flip_sitting_rule.py --selftest` passes all its cases (6.5) and the script rejects a malformed capture | 6.5's mutants |
| **F10** registration | `tests/check_smp_flip.sh`, the unit test and the identity script are registered in the root `CMakeLists.txt` (`add_test`, `verify`) beside R0535's | registration deleted |

`tests/check_smp_flip.sh` follows R0535's form: `python3 -I`, `[PASS]/[FAIL]` per rule, an object part that cannot run prints `[SKIP]` and never passes silently (Gate 4 accepts no SKIP), `SMP_ROOT`/`SMP_GIT`/`SMP_BUILD_DIR`/`SMP_SKIP_RUN` environment for the mutation runner.

### 5.6 The validation list of Gate 3-4 (host)

`verify` (Release); `check_reference_frozen.sh`; `tests/check_smp_flip.sh`, `check_smp_release.sh`, `check_smp_barrier.sh`, `check_line_profile.sh`, `check_substrate_probe.sh`, `check_pmu_confinement.sh` (each also with its `*_BUILD_DIR` on a real default build); the four mutation runners; R0535's unit test and `test_flip.c`; R0536's unit test; `fpsimd_filter_test.sh`; `offbuild_identity.sh check`; `untouched_set.sh`; `tools/check_rpi4_boot_image.sh` on the real images; `tools/check_rpi4_driver_syntax.sh`; the option matrix by scratch configures (F1); `flip_sitting_rule.py --selftest`.

## 6. The benchmark sitting (Francesco alone; the session writes the run sheet at Gate 3 and stops)

### 6.1 The four images

**[rev 2: C8]** Recommended (A-Q1 (xiv)): Gate 3 lives on a pushed branch `r0539-gate3` until the tier is read, so that `main` yields no unvalidated ON default; the S image comes from `git archive 2f9bf3c6` (extracted outside the repository) and the F image from the branch's commit, so the sitting does not need `main`. The recipe below reads `src/hal/rpi4` of the working tree for F: run it in a worktree or checkout of the branch's commit, and record the commit hash with the sha256 values. The project directory stays on `main`.

Names of equal length: `r0539-bench-s` and `r0539-bench-f` (13 characters each); the diskette is a configure-time name (`CMakeLists.txt:350-371`), so there are four images, one per (arm, title). Build directories **fresh** (see 6.7).

```sh
# S: from the R0538 base commit, extracted outside the repository; F: from R0539's commit (the default).
SRC_S=/tmp/r0539-base;  mkdir -p "$SRC_S" && git -C /home/francesco/projects/Aminds archive 2f9bf3c6 | tar -x -C "$SRC_S"
for t in "sota|State of the Art (Spaceballs).adf" "capricorn|Capricorn One (Cydonia).adf"; do
  n="${t%%|*}"; d="${t#*|}"
  cmake -B "build-r0539-s-$n" -S "$SRC_S/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="$SRC_S/tools/rpi4-baremetal.toolchain.cmake" \
        -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
        -DAMINDS_IMAGE_NAME="r0539-bench-s" -DAMINDS_DISK_IMAGE="$d" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF
  cmake --build "build-r0539-s-$n" -j4
  cmake -B "build-r0539-f-$n" -S src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
        -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
        -DAMINDS_IMAGE_NAME="r0539-bench-f" -DAMINDS_DISK_IMAGE="$d" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF
  cmake --build "build-r0539-f-$n" -j4
done
```

The recipe is R0537's with the SMP options removed (no `-DAMINDS_SMP=...` on either arm: S gets OFF from the base's default, F gets ON from R0539's). The F configure must print `R0535 secondary release: ON` and the banner must hold ` smp=on` and no research token; the S banner must hold no `smp=`. The session records size and sha256 of each `kernel8.img` in the run sheet. The CMake-cache hazard: no build directory configured before R0539 may be reused (6.7).

### 6.2 Preconditions (the run sheet repeats them)

The firmware as in the last sittings (no `armstub*.bin`, `start4.elf` of 2026-06-18; if updated, Francesco says so first: V5); HDMI as usual; RX of the adapter on GPIO14 (pin 8), common grounds; the Pico, keyboard, mouse and joystick not used; in `/aminds/disks/` only the title's diskette, exactly named, the others in `parcheggio` (R0532/R0536/R0537's convention); the card is the same for all four boots.

### 6.3 The boots (cold, 5 s with the power off between, the capture open before power-on)

| boot | arm | title | kernel as `kernel8.img` | capture | stop at |
|---|---|---|---|---|---|
| 1 | **S** | *State of the Art* | `build-r0539-s-sota/kernel8.img` | `logs/r0539_1_s_sota.log` | `t=180s` |
| 2 | **F** | *State of the Art* | `build-r0539-f-sota/kernel8.img` | `logs/r0539_2_f_sota.log` | `t=180s` |
| 3 | **F** | *Capricorn One* | `build-r0539-f-capricorn/kernel8.img` | `logs/r0539_3_f_capricorn.log` | **`t=205s`** |
| 4 | **S** | *Capricorn One* | `build-r0539-s-capricorn/kernel8.img` | `logs/r0539_4_s_capricorn.log` | **`t=205s`** |

Order S F F S: each title sees both arms. **[rev 2: N1]** (Revision 1 said "each arm sits first once and last once", which is wrong: S sits first and last, F second and third.) The property is ABBA symmetry: a drift linear in time, such as the board's warm-up (R0535: `temp_mC` 28 to 49 over three boots, `throttled` 0 throughout), cancels between the arms. Within a title the order is not balanced (*State of the Art* S then F, *Capricorn One* F then S); the order is Francesco's (Q5). Stop on the `t=` label of the status line, not on a house clock; `t` runs slower than real time (about 25 minutes in all, an estimate from R0537's stop times). Capture: `stty -F /dev/ttyUSB0 115200 raw -echo; cat /dev/ttyUSB0 | tee logs/<name>.log`; power off and Ctrl-C after the `t=` of the table. If `WARNING` or `FATAL` appears, or the image hangs: stop and tell the session. **[rev 2: C2, C6] Both silent signatures of R-C0-EL3FP, which look different:** (1) **an empty capture** on boot 2 or 3 (not even the banner, while boots 1 and 4 of the S arm work): `CPTR_EL3.TCPAC` made the `boot.S` hunk's `mrs x0, cptr_el2` trap to EL3; (2) **a capture that ends at marker 3 with no marker 4** (the banner, `[BOOT] 1-2` and `[BOOT] 3` are there, `[BOOT] 4` is not): the `fpcr` read in `smp_rpi4_core0_vectors()` was trapped by `CPTR_EL3.TFP` (to EL3; the Cortex-A72 resets it to 1, TRM r0p3 Tables 4-52 and 4-12) or by an uncleared `CPTR_EL2.TFP`. Either is a stop with a finding, not a boot to repeat. Do not power-cycle and try again: the machine is deterministic. A silent hang between marker 3 and marker 4 is the `fpcr` read (an `mmu_enable` fault would be a named `FATAL`, the vectors being installed).

### 6.4 The rule (D6.3-D6.6), computed by `flip_sitting_rule.py`

Inputs: the four captures, with their roles read from the banner (`r0539-bench-s`/`-f`, `disk=`), not from file names. A status line is `[R0449 KS] t=<N>s ... ratio=<R> ... pmu: inst=<I> cyc=<C> brmis=<B> brpred=<P> l1d=<L> ipc_x100=<X> ... smp=... aw: fields=<Fd> ... throttled=0x<T> temp_mC=<M>`; `pmu=void` marks a window without counters.

Per title, windows aligned by `t`. Valid window: `30 <= t <= stop`, `pmu:` present, `fields > 0`, `throttled=0x00000000`, present in both captures of the title. `cpf = C/Fd`, `ipf = I/Fd`, `bpf = B/Fd`, `lpf = L/Fd` (floating point, no rounding before the comparison). `H` = valid windows with `ratio_S < 100`.

**[rev 2: C1] Units: H as a whole, and every block of H.** A **run** is a maximal sequence of windows of H whose `t` increases by 5 each step. A **block** is: for a run of 3 to 5 windows, the run itself; for a run of more than 5 windows, each of its sliding sets of 5 consecutive windows; a run of 1 or 2 windows yields no block (its windows stay in H as a whole). **Minimum phase length = 3 windows (15 s of Amiga time), block length = 5 windows (25 s)**: 5 is the `n(H) >= 5` floor the rule already uses to call a tier determined, and the median of 5 windows is unmoved by 2 stray ones; 3 is the smallest count whose median ignores a stray window. A cost that covers 3 or more consecutive windows moves the median of at least one block; a cost confined to 1 or 2 windows is not seen (disclosed). Revision 1 judged only H as a whole: on R0537's *Capricorn One* capture (H = {30, 35, 40, 105, 110, 115, 120, 180, 185, 190, 195, 200, 205}, 13 windows, heaviest phase `t >= 180` = 6 of them) a +8 % cycle cost confined to `t >= 180` gave `dR = 0`, `dC = 0.00 %`, tier 1. The first draft of revision 2 defined a phase as a maximal run only; *State of the Art*'s 31 windows are all below 100 and form one run, so the blocks are what splits it. Recomputed tiers (`docs/prototype/tier_recompute_result.txt`): identical arms tier 1 (both titles); *Capricorn One* +8 % at `t >= 180`: revision 1 tier 1, revision 2 **tier 3**; *State of the Art* +8 % in its heaviest ten windows (`t` = 100-145): revision 1 tier 1, revision 2 **tier 3**; two real boots of one image: tier 1.

```
dR   = median_H (ratio_F - ratio_S)                          [points]
dC   = median_H (100 * (cpf_F / cpf_S - 1))                  [%]
dI   = median_H (100 * (ipf_F / ipf_S - 1))                  [%]
dL   = median_H (100 * (lpf_F / lpf_S - 1))                  [%]
dcyc = median_H (cpf_F - cpf_S)      dm = median_H (bpf_F - bpf_S)      tau = 0.005 * median_H (cpf_S)
adverse  = (dR < -1.0) or (dC > 2.0)
tier1    = |dR| <= 1.0 and |dC| <= 2.0
covered  = |dI| <= 0.5 and |dL| <= 1.0 and ( dm >= 0 ? 10*dm - tau <= dcyc <= 20*dm + tau : 20*dm - tau <= dcyc <= 10*dm + tau )
unit tier  = 1 if tier1;  else 3 if adverse and not covered;  else 2          (for H as a whole and for each block, each with its own statistics)
title tier = max over the units of the title                                  [rev 2: C1; revision 1: the tier of H alone]
outcome = max over the two titles; undetermined if n(H) < 5 for either title
```

(`median` of an even count is the mean of the two middle values; comparisons with the thresholds are non-strict where written `<=`: a value exactly on a threshold is inside it.) Validity V1-V6 (D6.6) are evaluated first; V1 uses `check_flip_grammar.sh`; V2 requires, for each F capture, banner ` smp=on` with no `smp-fault-test`/`smp-bar`/`line-profile` token, exactly one G6 line, ` smp=3/3` on every status line and no `WARNING`/`FATAL`; V3 for each S capture no `smp=` token and no `[SMP]` line; V4 `throttled=0x00000000` everywhere; V6 the two images of a title have equal `disk=`. The script prints, for each title: n(H), the six statistics, tier, and a table of every window (`t`, both `ratio`, both `cpf`, `bpf`, `ipf`, `lpf`, `temp_mC`), the F-minus-S figures over **all** windows too (recorded, not judged), **[rev 2: C1]** the tier of every block with its windows and the worst block, the full verdict under D6, and "R0539's reading, not the decision" on tier 2.

### 6.5 `flip_sitting_rule.py --selftest` and its mutants

Cases (synthetic captures built in the script): identical arms give tier 1; `dR` exactly -1.0 is tier 1 and -1.01 is tier 3; `dC` exactly +2.0 is tier 1 and +2.01 is tier 3; a +3 % cycle difference with `bpf` raised so that `dcyc` lies in `[10*dm - tau, 20*dm + tau]`, `ipf` and `lpf` unmoved, is tier 2; the same with `ipf` +1 % is tier 3; a -3 % favourable difference is tier 2 whatever `dm` is; `n(H) = 4` is undetermined; a window with `throttled` non-zero is excluded (and V4 fails); an F capture with two G6 lines fails V2; an S capture with `smp=` fails V3; an odd and an even count of windows give the right medians; a capture with a lost byte (grammar failure) fails V1; **[rev 2: C1] a cost of +8 % cycles per field (ratio scaled) confined to the heaviest phase, with the rest of H identical, is NOT tier 1 (tier 3)**, in two cases: a *Capricorn One*-shaped H (3 + 4 + 6 windows, the cost in the 6) and a *State of the Art*-shaped H (one run of 31 windows, the cost in 10 consecutive ones); a +8 % cost in 3 consecutive windows of that long run is not tier 1; a +8 % cost in 2 windows is tier 1 (the stated limit); identical arms stay tier 1 with the blocks on; a run of 2 windows is not a block; a run of 3 and a run of 4 are one block each; a run of 8 windows gives 4 sliding blocks. Mutants (each killed by a case): **[rev 2: C1] the block criterion removed (title tier = tier of H alone: killed by the confined-cost cases); blocks of 7 or 9 windows; blocks cut at run boundaries only (does not split the 31-window run); the minimum run raised to 5; the worst block replaced by the best or by the first;** H defined with `<= 100`; mean instead of median; the tau term dropped; the 10 and 20 swapped; `dI`'s bound 5 %; favourable treated as tier 3; alignment by window index instead of `t`; the 30 s warm-up skipped. The committed output of the real captures is re-run by a second reader (as ADR-0077's was).

### 6.6 What each outcome means (D6.5; pre-declared)

- **Tier 1:** no candidate effect on the two slowest phases to within the stated thresholds; R-SMP-FLIP closes at the freeze; the flip ships.
- **Tier 2:** the numbers, the attribution and the layout-lottery reading go to Francesco; the session never accepts it. If he accepts, R0539 freezes with his words recorded; if he refuses, `AMINDS_SMP` is returned to OFF by a follow-up release (the identity of D7 makes that a one-line change) and R-SMP-FLIP stays open.
- **Tier 3:** stop. Build F' (the F image with a build-time hold that returns before releasing); sit it if Francesco wishes; `gate-deep-investigation` (Fable) for the finding only, the reason recorded; R0539 does not freeze.
- **[rev 2: C2] A hang, a `FATAL`, a `WARNING`, or a missing `core0-fp=ok` on an F boot is a STOP with a finding.** An empty capture or a capture that ends at marker 3 is R-C0-EL3FP's finding (6.3); a named `FATAL`/`WARNING` is the flip's own. Never repeated: the machine is deterministic and a repeat would only hide the evidence. `-DAMINDS_SMP=OFF` is the fallback and the previous image stays on the card; `gate-deep-investigation` (Fable) for the finding only.
- **An invalid boot** (capture damage: a lost byte, an interrupted run, a wrong diskette or image name; or a non-deterministic cause: `throttled` non-zero): repeat the boot(s) concerned; nothing is read as a result. Revision 1 applied "repeat" to every failed V; V1 and V2 are exactly what a hang or `FATAL` violates, so the stop rule above comes first.
- **Undetermined (`n(H) < 5` for a title):** *not* repeated (H is fixed by S alone and the machine is deterministic, so a repeat gives the same H); the numbers go to Francesco (ADR D6.3).

### 6.7 Hazards (named)

1. **The CMake cache.** A directory configured before R0539 holds `AMINDS_SMP:BOOL=OFF`; re-running `cmake` there keeps it. Every directory above is fresh; the run sheet shows the F configure line `R0535 secondary release: ON` and the S configure line `R0535 secondary release: OFF`.
2. **The layout lottery** (R0460: about 6.3 % between images of one source) cannot be removed from a cross-image figure; D6.5 pre-declares how it is handled and the F' control exists for tier 3.
3. **Two titles, not three.** *Workbench 1.3* (`ratio` about 84-88) is not benchmarked; its phase is the lightest on Denise.
4. **No in-image control** for "cores released" against "not released" exists (D6): the benchmark bounds the total effect; it does not prove the idle cores cost nothing.
5. **Windows with `ratio` above 100** (the governor catching up) are outside H by construction.
6. **[rev 2: N4] Tier 2 or 3 is the likely outcome, not tier 1** (the 6.3 % lottery against thresholds of about 1.3 % and 2 %); a tier 3 can be a pure layout false alarm (the coverage band knows only `brmis`); the block criterion makes a layout effect confined to one phase more likely to leave tier 1. `dR` is a whole-point integer, coarser than `dC`; S's status line is 17 characters shorter than F's (about 1.5 ms of a 5 s window, 0.03 %, below every threshold).

## 7. Acceptance criteria (Gate 4 closes them)

| # | criterion | evidence |
|---|---|---|
| A1 | the four OFF configurations are byte-identical to the base by hash; the default equals the explicit ON | `offbuild_identity.sh check` |
| A2 | the declared difference of the ON image is exactly the hunk (per symbol) | F8 |
| A3 | the options, refusals and their texts hold; the explicit OFF configures | F1 |
| A4 | the `boot.S` hunk is as specified, gated, before `eret` | F2 |
| A5 | the declared hunks are pinned and reverse-apply | F3 |
| A6 | the `fpcr` proof is where it must be | F4, T15 |
| A7 | G6 on a nominal release, the three lines on a deviation and in the research images; the event order unchanged | F5, F-U1-F-U6 |
| A8 | the operand scan catches every class of the sample (registers 0-31) and no real image trips it; it cannot pass with its filter absent (2.7) | F6, 4.2 |
| A9 | the comments are reworded and the frozen spec annotated | F7 |
| A10 | the nine amended assertions pass with their mutants killed by the rule they target; the runners' baselines pass; the older rules pass | 5.4, the runners |
| A11 | `verify` and `check_reference_frozen.sh` pass | 5.6 |
| A12 | **the sitting (Francesco)**: V1-V6 hold; the tier (the worst of H and every block, 6.4) is 1, or 2 accepted by him | `flip_sitting_rule.py` on `tests/target/`; `docs/gate4_board_sitting.md` |

## 8. What this specification does not verify (stated)

- **`verify` (Release) and `check_reference_frozen.sh` were not run on the prototype**: the prototype is a scratch tree, the host build does not compile `src/hal/rpi4`, and `reference/`, `src/machine/` and `include/aminds/` are untouched by construction (5.2); Gate 3 runs them.
- **`tools/board_compare.sh` was not run on an ON capture** (none exists); D2.2's statement about what it parses is read from its source.
- **The mutation runners were not run** on the amended scripts (the prototype amended the rules, not the runners); the mutants of 5.4 are specified.
- **B14 and LP13** (object rules needing a K-SMP/K-LP ELF) were not run; they pass today and nothing in the flip touches their subjects (`smp_bar.c`, `smp_lprof.c`).
- **The real behaviour on the board** (that core 0's `msr cptr_el2`/`msr cpacr_el1` do not trap to EL3 and `CPTR_EL3.TFP` is clear) rests on the probe's reads and on cores 1-3's observation; the sitting is the observation (R-C0-EL3FP).
- **The wall time of the sitting** is an estimate.
- **The exact line numbers of the amended scripts** are those of the prototype's patch; Gate 3 re-cuts them.
