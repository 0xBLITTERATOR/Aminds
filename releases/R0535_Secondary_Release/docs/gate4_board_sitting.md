# R0535 - Gate 4: the board sitting (sitting 2026-10-09, reading 2026-10-10)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). ADR-0074 assigns Gates 2-4 to Opus (Gate Model Policy rule 13); no fallback was observed. Gate 4 is the board reading. Its authority is `specs/secondary_release.md` revision 2: §3.1 (grammar), §4 (failure table), §6.4 (before anything is committed), §6.5 (pass rule P1-P7), §6.6 (outcomes), §6.7 (arrival time) and §7 (acceptance A1-A8). The sitting was Francesco's alone (`NEXT_BENCH_SITTING.md` §000000000000). His report: *"Test completed, no flickers on screen, logs in the directory"*. The session ran nothing on the board. Commits are local only: nothing pushed, nothing tagged.

## 1. The captures

| boot | image | `kernel8.img` (re-hashed at Gate 4 = Gate 3's) | original capture | committed copy |
|---|---|---|---|---|
| 1 K-OFF | `r0535-k-off` | 891,948 B, `71b3df4e1ae4051e8b4560e6f3012a01f07951defc1407c5d37294acc3f5658d` | `logs/r0535_P1.log`, 109 lines, sha256 `9debc7af0e9de1da9d68468745cb45e443cf4fd075c594fa0cf454a210bdd043`; 2 NULs, 85 CRs | `tests/target/01-k-off.log` |
| 2 K-SMP | `r0535-k-smp` | 915,116 B, `0f61d3ddf675fd34b2f93f9f67d27998441113a5c37c56299407f361900b8cd9` | `logs/r0535_P2.log`, 112 lines, sha256 `4a3b553b1adaf4db17f4c71602df319b2f809c38246a1c86d08a0d615ca86d49`; 1 NUL, 88 CRs | `tests/target/02-k-smp.log` |
| 3 K-SMP-FAULT | `r0535-k-smp-fault` | 915,140 B, `f721b868f09030f3b5fd600f58767b8bb5a14dc3cc8681fa5397761d086f4dca` | `logs/r0535_P3.log`, 113 lines, sha256 `bad2f021f27df9f74bab7bf8d2fdbd978c902ce64f188470358f76e6b261d2ca`; 2 NULs, 88 CRs | `tests/target/03-k-smp-fault.log` |

- **Build provenance.** The three images were built from `8c86cdce` (Gate 3 notes, "The sitting's three kernels"). `git diff --stat 8c86cdce HEAD -- src include tools third_party CMakeLists.txt` is empty: HEAD `40fd7e49` changed only checks and documents. Each banner in the captures is the one the Gate 3 notes record.
- **Card state, as reported.** Firmware unchanged since R0533/R0534: no `armstub*.bin`, `start4.elf` dated 2026-06-18, the repository's `config.txt`. No `r0535-none.adf` on the card. Every boot reports `storage: load refused open fr=4` and runs Kickstart's steady insert-disk screen, as spec §6.1 intends.
- **HDMI, as reported.** No flicker in any boot.
- **Capture method.** Francesco used **picocom v3.1** at 115200 8N1; its header opens each capture. The run sheet's `cat | tee` was not used. The content is the same raw byte stream (the R0534 sitting was taken the same way).
- **Byte faults.** Every NUL byte sits on the line just before the first banner (power-on noise). Boot 1 also has one stray `v` byte there, which is kept. No NUL, no lost byte and no malformed line appears after any banner. Every non-status, non-`[SMP]` line is identical across the three boots once numbers are masked; the only exception is the power-on noise line.

**Grammar (§6.4, P7), run on each original before anything was committed** (`bash tests/host/check_log_grammar.sh logs/r0535_P<n>.log`):

```
[PASS] grammar: r0535-k-off: OFF, no SMP output
[PASS] grammar: r0535-k-smp: ON, 3 [SMP] line(s) (G1,G1,G1), 37 status line(s), 0 latched W1
[PASS] grammar: r0535-k-smp-fault: ON, 3 [SMP] line(s) (G1,G1,G1), 37 status line(s), 2 latched W1
```

All three returned rc 0. The committed copies carry the provenance header §6.4 requires: image name, size, sha256, source commit, date, card state as reported, the saved name, and the NULs/CRs removed. Nothing else was removed. A `diff` of each copy's body against the original with CRs and NULs stripped is empty. The check gives the same three PASS lines on the committed copies.

*One correction, made before committing:* the first draft of the header repeated the banner's configuration string. That string contains ` smp=on`, and the checker rightly flagged it as SMP output before a banner. The header now points to the banner line instead of repeating it. Only the header changed.

## 2. Host checks re-run at Gate 4 (A2-A5)

| check | result | log (git-ignored) |
|---|---|---|
| `tests/check_smp_release.sh` with `SMP_BUILD_DIR=build-r0535-k-smp-rpi4` | **30 rules, 0 failed, no SKIP** (object source: the real K-SMP build) | `logs/r0535_gate4_structural_k-smp.log` |
| same, `SMP_BUILD_DIR=build-r0535-k-smp-fault-rpi4` | **30 rules, 0 failed, no SKIP** (object source: the real K-SMP-FAULT build) | `logs/r0535_gate4_structural_k-smp-fault.log` |
| `tests/host/run_unit_tests.sh` (T1-T18) | UNIT TESTS PASS | - |
| `tools/check_rpi4_boot_image.sh <elf> <img>`, cross tools on `PATH` | **40/0** on each of K-OFF, K-SMP, K-SMP-FAULT | `logs/r0535_gate4_bootcheck_{k-off,k-smp,k-smp-fault}.log` |
| `tests/check_reference_frozen.sh` | `reference/` = `8aa205e5` + R0530, R0531 | - |
| `tests/check_pmu_confinement.sh` | PASS | - |
| `tests/host/untouched_set.sh` | empty intersection (28 files since `3977983b`) | - |

A2's figures are 29 rules and 53 mutants in the specification's text. Francesco's decision "guardia: a" at Gate 3 added R29 and M50, so the figures are now **30 rules and 54/54 mutants** (Gate 3 notes). The object rules R2, R3, R6 and R19 ran on both real ON build directories and were not SKIPped. Host `verify` was not re-run: the tree is the one Gate 3 verified, rc 0, 31,272 PASS / 0 FAIL (`logs/r0535_guard_a_verify.log`), and HEAD changes nothing since.

## 3. The reading, rule by rule (§6.5)

### P1 - release: **HOLDS**

Boot 2 has a `G1` line for each of cores 1, 2 and 3. Every one reads `arrived`, `el=2`, `midr=0x00000000410FD083`, `hyp=ABC`, `fp=ok`, `join=ok`, `stk=ok`, `fault=none`. The `mpidr` values are `0x0000000080000001`, `…02` and `…03`, so the low byte equals n. Boot 3's three `G1` lines are identical in every field except `arr_us`/`seen_us`, because its faults come 2 s later.

The cross-checks against the image symbols agree:
- `ttbr0=0x0000000000162000` is `g_level1` (`nm` on both ON ELFs).
- `sp` = `0x6966C0`, `0x69A6C0`, `0x69E6C0`. These are `g_smp_stack` (`0x6926C0`) + 16 KiB × n, each core's own top.
- `sctlr_el1=0x30D01805` is `0x30D00800 | 0x1005`, the predicted value.

**H-A and H-B are now a validated observation.** H-A: core n waits on `0xD8 + 8n`. H-B: a non-zero word sends it to that address at EL2. The firmware's built-in stub, cited at `raspberrypi/tools` `fc0e73c1`, parks and releases cores 1-3 as the source reads.

### P2 - state: **recorded** (table in section 4)

Every value is identical on the three cores and in boots 2 and 3. Grades:
- **A** for every value core 0 observed at R0534 and for every value the specification predicted.
- **B** for `mdcr_el2`.
- **C** for `cnthctl`, informational only.

`cpuectlr` before = `0x40` with `smpen=found` is the expected case on all three cores. No value differs from core 0's.

### P3 - no stray fault: **HOLDS**

Boot 1 prints no `[SMP]` line, no ` smp=` field and no WARNING (grammar: OFF). Boot 2 prints exactly three `G1` lines, and its 37 status lines carry ` smp=3/3 wk=3/2/1` with no `W1` and no `W2`. Neither boot has a `G2`, `G3`, `G4` or `G5` line, and no line contains `FATAL`, `abort`, `exception` or `panic`.

### P4 - fault policy (boot 3): **HOLDS, with `HCE` = 1 observed**

| core | expected (§6.5, §3.2) | observed (latched `W1`) | verdict |
|---|---|---|---|
| 1 | clean `G1` | clean `G1`, `fault=none`; no `W1` for core 1; `wk` 1 (section 5) | as expected |
| 2 | `esr>>26` = `0x25`; full `esr` = `0x96000005`; `far=0x0000001000000000`; `el=1`; `vec=4`; `elr` in `smp_test_abort` | `esr=0x96000005` (EC `0x25`, IL 1, DFSC `0x05`, translation fault level 1; the predicted value exactly, no `ISV` form); `far=0x0000001000000000`; `el=1`; `vec=4`; `elr=0x00000000001117C0` = the `ldr x0, [x1]` at `smp_test_abort`+4 (`objdump` of the K-SMP-FAULT ELF) | as expected |
| 3 | `esr>>26` = `0x16`, `el=2`, `vec=8` (the stub's prediction, `SCR_EL3.HCE` = 1), **or** `0x00`, `el=1`, `vec=4` (a finding) | `esr=0x5A000000` (EC `0x16`, IL 1, `imm16` 0); `el=2`; `vec=8`; `elr=0x00000000001117CC`, the instruction after `hvc #0` at `0x1117C8` (the spec's `<after hvc>`); `far=0x0000000000000000` (the spec left it open, `<?>`) | **the first form: `HCE` = 1; the EL2 vector table works on silicon** |

- **The WARNINGs** are on **every** status line, 37 of 37. Both `W1`s are on each line, identical from line 1 to line 37, and the status lines continue to `t=185s`. Core 0 kept running through the faults.
- **"From the second one onward"** therefore holds, and is exceeded: the first status line (`t=5s`) already carries both `W1`s (section 6, the 2 s delay).

### P5 - idle: **recorded** (section 5)

K-SMP reads `wk=3/2/1` on all 37 lines. That is the prediction exactly, constant from the first line. K-SMP-FAULT reads `wk=1/0/0` on all 37 lines. The design's listing predicts that value (section 5), so it is not a finding.

### P6 - core 0 unaffected: **HOLDS**; the benchmark is **recorded** (section 7)

Each boot reaches the Kickstart stage and prints 37 status lines (30 or more required). No boot shows `pmu=void` or `health=query-failed`. In every boot and every window: `ratio=100`, `throttled=0x00000000`, `fifo_empty_drains=0`, `tx_stalls=0`, `uart_rx_overruns=0`, `in_refused=0`, `dsk_overflows=0`, `dsk_underruns=0`, `max_step_cck` 157 then 74. There is no candidate effect: the median `ratio` difference is 0 points and the `cyc/inst` difference is −0.12 %.

### P7 - grammar: **HOLDS** (section 1)

## 4. P2: the per-core values, graded

Cores 1, 2 and 3 show the same value in boots 2 and 3, except `mpidr` and `sp`, which are per core as section 3 shows. Core 0's values are R0534's (`releases/R0534_Substrate_Probe/docs/gate4_board_sitting.md` §3). The stub is `armstub8.S` at `fc0e73c1`, hypothesis-grade, cited, never copied. At this Gate it was fetched into an empty scratch directory (sha256 `af6ed222…`, the pin) to list the registers it writes, then deleted. Its `msr` targets are `L2CTLR_EL1`, `CNTFRQ_EL0`, `CNTVOFF_EL2`, `CPTR_EL3`, `SCR_EL3`, `ACTLR_EL3`, `CPUECTLR_EL1`, `SCTLR_EL2`, `SPSR_EL3` and `ELR_EL3`.

| field | cores 1-3 | core 0 (R0534) | stub / specification's prediction | grade |
|---|---|---|---|---|
| `el` | 2 | V1: entry EL 2 | EL2h (`SPSR_EL3_VAL`, ADR-0074 Context 2) | A |
| `midr` | `0x00000000410FD083` | V2: same (r0p3) | §3.2 | A |
| `mpidr` | `0x000000008000000n` | V3: `0x80000000` | Aff0 = n | A |
| `x0` | `0x0000000000000000` | - | `secondary_spin`'s `mov x0, #0` (`verify_stub_fc0e73c_r0535.sh`) | A |
| `daif` | `0x000003C0` | - | D, A, I, F masked by `SPSR_EL3_VAL`; §3.2 | A |
| `sctlr_el2` | `0x0000000030C50830` | V4: same | the stub's constant | A |
| `hcr_el2` | `0x0000000000000000` | V5: same | §3.2 | A |
| `actlr_el2` | `0x0000000000000000` | V7: same | §3.2 | A |
| `cpuactlr` | `0x0000000000000000` | V14: same (bit 7 = 0: `WFE` waits) | §3.2 | A |
| `cpuectlr` before/after | `0x40` / `0x40`, `smpen=found` | V13: `0x40` | the stub's `CPUECTLR_EL1` write; P2's expected case | A |
| `cptr_el2` before/after | `0x000033FF` / `0x000033FF` | V6: `0x33FF` | TFP clear leaves `0x33FF` (§3.2) | A |
| `cpacr_el1` before/after | `0x00000000` / `0x00300000` | V8: `0x0` | FPEN `0b11` after the write (§3.2) | A |
| `cntfrq` | 54,000,000 | V3b: same | `OSC_FREQ` | A |
| `mdcr_el2` | `0x00000006` | not read | §3.2: `<?>`, unpredicted. **Explained:** the A72 TRM's reset value is `0x00000006` (`releases/R0533_SMP_Substrate_Gate0/docs/sources/a72_trm_r0p3_register_reset_values.txt:69-71`), and the stub writes no `MDCR_EL2`. TPM and TPMCR are clear, and HPMN = 6. Step 10 clears TPM/TPMCR, which were already clear | **B** |
| `cnthctl` | `0x00000003` | not read (core 0's `boot.S:81-84` sets the two low bits itself) | §3.2: `<?>`, unpredicted. **No held source predicts the value.** EL1PCEN and EL1PCTEN (E2H0 variant) reset to "an architecturally UNKNOWN value" on a Warm reset (DDI 0487 M.d D24-11224, `docs/sources/ddi0487_md_cnthctl_el2_el1pcen_reset.txt`, new at this Gate), and so does EVNTEN (`docs/sources/ddi0487_md_event_stream_enables.txt`). The stub writes no `CNTHCTL_EL2`. **Harmless:** EL1 counter and timer access are enabled and the event stream is off, which is exactly what step 9 sets (`orr #3`, `bic #4`) | **C** (informational; no design assumption touched) |
| `fpcr` | `0x00000000` | - | §3.2 | A |
| `sctlr_el1` | `0x0000000030D01805` | - | `0x30D00800 \| 0x1005` | A |
| `ttbr0` | `0x162000` = `g_level1` | - | core 0's table | A |
| `sp` | each core's top | - | `g_smp_stack` + 16 KiB × n | A |
| `hyp` | `ABC` | - | A and B required, C recorded | A |

**The stub hypothesis, after this sitting.** Every effect of the pinned source on a secondary that this release can see is present:
- EL2 entry with DAIF masked;
- `x0` = 0;
- `SCTLR_EL2`;
- `CPUECTLR_EL1` = `0x40`;
- `CPTR_EL3` lets FP and `CPACR_EL1` through (`fpcr` read at EL1, `CPACR_EL1` written at EL2);
- `SCR_EL3.HCE` = 1 (core 3's `hvc` taken to EL2);
- the spin-table layout and release.

ADR-0073 A2's reading, the board's stub = `fc0e73c1`'s `-DGIC=1 -DBCM2711=1` build, is not contradicted in any respect observed.

## 5. P5: the wake counts

| boot | `wk` (cores 1/2/3), lines 1-37 | prediction | reading |
|---|---|---|---|
| 2 K-SMP | `3/2/1` on every line | about `3/2/1`, constant from the fourth line (§3.2 m5; ADR-0074 D8.3) | **exactly as predicted**, constant from line 1. Core 1 counts its own `eret` event plus core 0's two later `sev`s; core 2 its `eret` plus core 3's `sev`; core 3 its `eret`. No spurious wake in 185 s: no timer event stream (EVNTEN clear), no interrupt, no unexpected `sev` |
| 3 K-SMP-FAULT | `1/0/0` on every line | not stated by §6.5 (P5 is boot 2's) | **predicted by the design's listing** (spec §2.4 `:532-565` = `smp_entry.S:213-249`; ADR-0074 D8.4). See the bullets after this table |

Why the K-SMP-FAULT counts are `1/0/0`:

- **Cores 2 and 3 count nothing.** After JOINED, the fault image spins 2 s in `smp_test_wait`, a `cntpct` busy loop with no `wfe`. Then core 2 faults and core 3 executes `hvc`. Both handlers end in `smp_halt`, whose `wfe` is not counted. `SMP_L_WAKES` is incremented only in `smp_idle`, which cores 2 and 3 never reach, so 0 and 0.
- **Core 1 counts exactly one.** Core 0's two later `sev`s (for cores 2 and 3) arrive while core 1 is still inside `smp_test_wait`. They only set its one-bit Event Register, which its own `eret` had already set. When core 1 enters `smp_idle` 2 s later, its first `wfe` returns at once, which counts as 1. No event follows, because the secondaries never `sev` (D8.2) and nothing else wakes it.

**Not a finding.**

## 6. §6.7: arrival time, the timeout and the fault delay

| boot | core | `arr_us` | `seen_us` |
|---|---|---|---|
| 2 | 1 / 2 / 3 | 5 / 6 / 6 | 5 / 6 / 5 |
| 3 | 1 / 2 / 3 | 6 / 6 / 6 | 5 / 6 / 6 |

- **Arrival: 5-6 µs on every core in both boots.** The maximum, 6 µs, is about 1/330 of R-SMP-TIMEOUT's 2,000 µs threshold. The 10 ms timeout therefore has a margin of about 1,600× (Gate 0 §3.5 claimed 100×). **R-SMP-TIMEOUT's trigger, any arrival above 2 ms, did not fire.** The timeout stays as chosen.
- **Two lines read `seen_us` < `arr_us`, by 1:** boot 2 core 3 and boot 3 core 1. The secondary stores its arrival stamp before its stack proof and its JOINED flag, so the true order is arrival before seen. The inversion is within the disclosed error of unordered `cntpct` reads (m6: "tens of ticks of a 54 MHz" counter) plus `smp_ticks_us`'s truncation to whole microseconds (`smp_rpi4.c:125-128`).
- **The 2 s fault delay, checked against the first status line's time.** The first status line is at `t=5s` of Amiga time. Its window starts with the Kickstart stage, which follows the release (`main.c`: the release is after marker 4, the stage after marker 8). Because the governor paces at `ratio=100`, about 5 s of wall time separate the release from that line, which is more than 2 s. Both faults were therefore latched before the first status line, and the `W1`s are on line 1 as well. P4 requires them "from the second one onward" and is met. The specification's "cores 2 and 3 fault ≈ 2 s after the boot lines" (§6.1) holds.
- **One comment overstates the intent (finding F3).** `smp_entry.S:214-215` says the wait lets "the boot lines and the first status lines" come out first. The boot lines did (the `[SMP]` lines and markers 5-8 are printed synchronously before the stage). The first status line did not.

## 7. P6: the benchmark comparison (recorded, not judged)

Windows 2-37 (36 windows). Window 1, `t=5s`, contains the stage's start-up: there `cyc/inst` is 0.759-0.761 and `inst` is about 9.84-9.86e9 in all three boots. Medians over windows 1-37 are the same to the digits shown, except K-OFF `brmis` 3.2733e7 and K-SMP-FAULT 3.1342e7.

| quantity, per 5 s window | K-OFF: median [range] | K-SMP: median [range] | K-SMP-FAULT: median [range] |
|---|---|---|---|
| `ratio` | 100 [100, 100] | 100 [100, 100] | 100 [100, 100] |
| `cyc/inst` | 0.62892 [0.62858, 0.62912] | 0.62815 [0.62797, 0.62836] | 0.62814 [0.62787, 0.62836] |
| `inst` | 1.1925e10 [1.1919e10, 1.1934e10] | 1.1940e10 [1.1934e10, 1.1946e10] | 1.1939e10 [1.1933e10, 1.1947e10] |
| `cyc` | 7.49989e9 [7.49793e9, 7.50181e9] | 7.50001e9 [7.49810e9, 7.50156e9] | 7.50001e9 [7.49814e9, 7.50153e9] |
| `brmis` | 3.2734e7 [3.1870e7, 3.2771e7] | 3.1303e7 [3.0768e7, 3.1364e7] | 3.1345e7 [3.0615e7, 3.1431e7] |
| `l1d` | 1.3016e7 [1.3006e7, 1.3025e7] | 1.2817e7 [1.2809e7, 1.2826e7] | 1.2845e7 [1.2830e7, 1.2855e7] |
| `ipc_x100` | 159 [158, 159] | 159 [159, 159] | 159 [159, 159] |

| against K-OFF (medians) | `ratio` | `cyc/inst` | `inst` | `cyc` | `brmis` | `l1d` | `brpred` |
|---|---|---|---|---|---|---|---|
| K-SMP | +0 | −0.123 % | +0.118 % | +0.002 % | −4.37 % | −1.52 % | −0.019 % |
| K-SMP-FAULT | +0 | −0.124 % | +0.117 % | +0.002 % | −4.24 % | −1.31 % | −0.024 % |

**Reading.**

1. **No candidate effect.** The median `ratio` difference is 0 points, under the 1-point threshold. The `cyc/inst` difference is −0.12 %, under the 2 % threshold.
2. **In these paced runs the expected reading appears transposed.** The specification expects equal `inst` and `cyc` differences attributed by `brmis` (R0532 A2's P3 rule). Here every window is paced to real time (`ratio` 100), so `cyc` is the wall clock: 5 s at 1.5 GHz, 7.50e9 in all three boots. The governor waits in a busy poll (`main.c:1359`, `for (;;)` draining audio and polling the deferred flip), so a core that finishes the field's fixed work in fewer cycles spends the remainder executing wait-loop instructions. The difference therefore shows as `inst`: +14 M a window, +0.12 %. It comes with 1.43 M fewer branch mispredictions and about 0.2 M fewer L1D refills a window. At the 10-20 cycles a mispredict that R-LAYOUT-LOTTERY's row uses, that frees roughly 14-29 M cycles a window [inferred; the wait loop's own IPC is not measured].
3. **The direction is the ON images running slightly ahead, not a cost.** The ON images carry 23 KB more code, and fewer mispredictions with no other change is the layout lottery's signature (about 6.3 %, R0460). This **bounds** the effect of three idle secondaries on core 0 inside about ±0.2 % of `cyc/inst` across images. It does not prove it zero. R0536 measures inside one image.
4. **K-SMP and K-SMP-FAULT agree** with each other to 0.001 in `cyc/inst`. Two halted cores and three idle ones look the same to core 0.

*Recorded, not attributed:* the board was warmer at each later boot. `temp_mC` at the first and last line: K-OFF 28,681 → 45,727, K-SMP 35,986 → 48,650, K-SMP-FAULT 39,396 → 49,137. `throttled` was 0 throughout. `lead_min_us` minima were −2,202, −2,614 and −2,656. `fill_min` minima were 1,970, 1,942 and 1,976. `late` peaked at 7 in each boot.

## 8. The outcome (§6.6)

**P1 holds, and P2-P7 hold.**
- The park-and-release protocol is confirmed on silicon.
- The substrate works on all three secondaries: release, EL2 sequence, join, FP, stacks and vectors.
- Fault policy (a) works for both tables. The EL1 table recorded core 2's translation fault; the EL2 table recorded core 3's `hvc`, because `HCE` = 1.
- R-SMP-STUB, ADR-0073's row, R-PROBE-TRAP (writes) and R-PROBE-TCPAC close.
- R0536 may start from idle cores that are an observation: `wk` constant at `3/2/1` for 185 s.

The other §6.6 cases did not occur:
- not "P1 holds, P4 passes with `HCE` = 0", so R-SMP-EL2TABLE closes unopened;
- not "P6 shows an effect";
- no P2 finding contradicts a design assumption (ADR-0074 D3). The one C grade, `cnthctl`, is a value the design already treats as UNKNOWN and writes itself.

## 9. Register consequences (A7)

Applied at the freeze in `SMP_SUBSTRATE_MILESTONE_STATE.md` and, for its own row, in `docs/adr/0073-smp-substrate-sources.md`, annotated in place.

| row | consequence |
|---|---|
| ADR-0073 "Park-and-release protocol confirmed on silicon" | **CLOSED**: hypothesis → validated observation (P1, boot 2; three cores at EL2 from `0xD8 + 8n`) |
| **R-SMP-STUB** | **CLOSED** (P1). The secondaries' half is answered, and every observed effect matches `fc0e73c1` (section 4). The row's "re-pin PROPOSED" note was already decided by ADR-0073 A2 (2026-10-09) and is stale |
| **R-PROBE-TRAP** (writes) | **CLOSED** as ADR-0074's Register defines it: the write steps 7-12 complete on every core. These are the writes of steps 8 (`HCR_EL2`), 9 (`CNTHCTL_EL2`, `CNTVOFF_EL2`, `CNTKCTL_EL1`), 10 (`MDCR_EL2`), 11 (`CPTR_EL2`) and 12 (`CPACR_EL1`). Each core passed step 21 (JOINED), and the step-12 value reads back as written. The reads of `CPUACTLR_EL1` and `CPUECTLR_EL1` at EL2 (steps 3, 4) are also untrapped on cores 1-3. **Residue, stated:** step 7's `CPUECTLR_EL1` write did not execute on any core, because SMPEN was found set (`smpen=found`, by design ADR-0074 D3 / Q6). So **no EL2 write to an IMPLEMENTATION DEFINED register** (`CPUECTLR`, `CPUACTLR`, `L2CTLR`) has been observed on any core. The residue moves to **R-SMP-PREFETCH**, whose Q7 measurement would make the first such write |
| **R-PROBE-TCPAC** (cores 1-3) | **CLOSED**: on every core the EL2 reads of `CPTR_EL2` (step 5) and `CPACR_EL1` (step 6) are untrapped, and so is the EL2 write of `CPACR_EL1` (step 12; read back `0x00300000`). So `CPTR_EL3.TCPAC` = 0 on all four cores |
| **R-SMP-EL2TABLE** | **closed unopened**: `HCE` = 1 observed (core 3: `el=2 vec=8`, EC `0x16`) |
| **R-SMP-TIMEOUT** | **CLOSED as measured**: arrival 5-6 µs, against the 2,000 µs trigger; the timeout stays as chosen. The 2 s fault delay elapses before the first status line (section 6). Trigger retained: any later arrival above 2 ms reopens it, for example after a firmware change (R-PROBE-FWREV) |
| **R-SMP-PREFETCH** | updated: cores 1-3 also hold `CPUECTLR_EL1` = `0x40` as found (SMPEN set, prefetch fields zero), the same as core 0. Gains R-PROBE-TRAP's residue: the first EL2 write to `CPUECTLR_EL1` is Q7's, and its trap behaviour is unobserved |
| **R-SMP-COMMENTS** | gains a third comment: `smp_entry.S:214-215` ("the boot lines and the first status lines are out first"; finding F3) |
| **R-PROBE-FWREV** | unchanged; not fired (the card was reported unchanged) |
| R-PROBE-FRAGMENT, R-0008-D25, R-PLAIN-WERROR | recorded as done (decided by D11; closed at ratification; resolved at Gate 3) |
| R-SMP-ASYNC, R-SMP-STACKSIZE, R-SMP-FP0 (owner R-SMP-FLIP, A-Q3 (a)), R-SMP-FLIP, R-SMP-MAPCOUPLE | open as ADR-0074 states them (already entered at ratification); nothing in the sitting changes them. R-SMP-ASYNC: no asynchronous abort could have shown, as disclosed |
| R-SMP-DDI0487 | unchanged: open for R0536's ordering and R0539's tables |

## 10. Acceptance (§7)

| id | state | evidence |
|---|---|---|
| A1 | met | OFF identity by hash (Gate 3, `offbuild_identity.sh`). **Boot 1 is the sitting that benchmarked a tree equal to the base's source:** its image *is* the base's (`3977983b`, 891,948 B, `71b3df4e…`, `logs/r0535_koff_base_hash.txt`) |
| A2 | met | Gate 3: 30 rules, 54/54 mutants (29 and 53 in the text, plus R29 and M50 by "guardia: a"). Gate 4: the object rules on the real K-SMP and K-SMP-FAULT builds, not SKIPped (section 2) |
| A3 | met | T1-T18 PASS (Gate 3; re-run at Gate 4) |
| A4 | met | boot-image check 40/0 on K-OFF, K-SMP and K-SMP-FAULT (Gate 3; re-run at Gate 4); driver-syntax check and PMU confinement in `verify` |
| A5 | met | `verify` rc 0, 31,272/0 (Gate 3, after "guardia: a"); `untouched_set.sh` empty; `check_reference_frozen.sh` passes |
| A6 | met | this document: P1-P7, the §6.6 outcome, the P2 table, the P6 comparison, the §6.7 measurements; `tests/target/0{1,2,3}-*.log` |
| A7 | met at the freeze | section 9; `SMP_SUBSTRATE_MILESTONE_STATE.md` |
| A8 | met | the grammar check passes on every committed capture. No stub or firmware byte appears: the `[SMP]` lines are the project's records and register values, and the status lines are core 0's |

## 11. Findings

- **F1 (P2, informational).** `CNTHCTL_EL2` as found on cores 1-3 is `0x00000003`: EL1PCEN = EL1PCTEN = 1, EVNTEN = 0. The architecture leaves all three UNKNOWN on a Warm reset, and the stub writes none of them, so no held source predicts the value. It equals what step 9 writes, so nothing depends on it. Graded C. No row is opened: the design already writes the register whole in the bits it cares about.
- **F2 (P2, explained).** `MDCR_EL2` as found is the A72 TRM's reset value `0x6` (HPMN = 6). Graded B. The step-10 clear was already a no-op on this card. It stays, per ADR-0057 D2.5 extended by ADR-0074.
- **F3 (comment).** `smp_entry.S:214-215` says the 2 s wait lets "the boot lines and the first status lines" come out first. The first status line comes about 5 s after the release and already carries both WARNINGs. The code and the pass rule are right ("from the second one onward" is a lower bound); the comment is not. It is entered under R-SMP-COMMENTS, not edited in a frozen release. ADR-0074 D8.4's parenthesis reads "the first Kickstart lines", which is ambiguous between the LED lines and the status lines; it is left as is.
- **F4 (Gate 0/1 quotation script).** `docs/sources/verify_quotes.sh` now has 160 checks, three of them added at this Gate. **Five of its earlier repository-line checks fail at HEAD.** They quote the base text of `tools/check_rpi4_boot_image.sh` (comment), `tests/check_pmu_confinement.sh` (allow-list, header, PASS message) and `main.c` (`static void vs_status(void)`). Gate 3 changed all three files as specified (spec §2.8; A-Q1 and "guardia: a"; R-PLAIN-WERROR's attribute). All five are present at `3977983b` (`git grep -F`). This is recorded in `docs/sources/README.md`; the checks are not rewritten, because they are Gate 0's and Gate 1's record of the base.
- **F5 (run sheet).** The captures were taken with picocom, not the run sheet's `cat | tee`. The capture is equivalent, and the provenance headers say so. Later run sheets may name picocom, which is what is used.
