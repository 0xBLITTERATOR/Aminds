# R0536 - Gate 4: the board sitting (sitting and reading 2026-10-10)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). ADR-0075 assigns Gates 2-4 to Opus (Gate Model Policy rule 13). No fallback was observed. Gate 4 is the board reading. Its authority is `specs/barrier_instrument.md` revision 3: §3.1 (grammar), §4.1 (failure table), §6.4 (before anything is committed), §6.5 (pass rule P1-P6 and what is recorded), §6.6 (predictions and outcomes) and §7.2 (acceptance A1-A8). The sitting was Francesco's alone (`NEXT_BENCH_SITTING.md` §0000000000000). His report: *"I file r0536_B1.log e r0536_B2.log sono stati salvati correttamente nella cartella logs/. Tutto liscio, nessun warning, immagine come al solito fino a 175s"*. The session ran nothing on the board. Commits are local only: nothing pushed, nothing tagged.

**Verdict: P1-P6 hold on both boots.** The instrument measured soundly. Every number below is recorded, not judged. **No go/no-go is made here**: that is R0538's.

## 1. The captures

| boot | image | `kernel8.img` (re-hashed at Gate 4, equal to Gate 3's) | original capture | committed copy |
|---|---|---|---|---|
| 1 | `r0536-k-bar` | 941,220 B, `509263cdb185540a07b113dbace1533ffe63e094786ab2562e306e47bca20a00` | `logs/r0536_B1.log`, 143 lines, sha256 `3e04b64fa059703e5446058cda5507168d167de40b768c0a85d386858620c28f`; 3 NULs, 119 CRs | `tests/target/01-k-bar-b1.log` |
| 2 | `r0536-k-bar` | the same image | `logs/r0536_B2.log`, 143 lines, sha256 `adfead0bf754698acbad9a0434fde4684d6598ac00db6ff5bfae217f5c62a851`; 1 NUL, 119 CRs | `tests/target/02-k-bar-b2.log` |

- **Build provenance.** K-BAR was built from the clean commit `4e046f84` (Gate 3 notes, "K-BAR, the sitting's image"). `git diff --stat 4e046f84 HEAD -- src include tools third_party CMakeLists.txt tests reference` is empty: HEAD `11dd3999` changed only documents. The banner in both captures is the one the Gate 3 notes record: `r0536-k-bar`, with `kickstart=yes`, both SMP tokens and `disk=State of the Art (Spaceballs).adf`.
- **Card state, as reported.** Francesco reported no change to the card or the firmware. The capture's own storage lines list `/aminds/disks/` as three entries: the ADF (901,120 B), its macOS `._` sidecar (4,096 B) and the `parcheggio` folder. That is the arrangement of R0532's sittings, whose captures list the same three entries. The loaded disk's sha256 is `6eb968f6b97f22ed49322d99f7b142242fea458f82fcb91eff40ba52e6b4d703`, the same as R0532's captures (`logs/r0532*.log`).
- **HDMI and audio, as reported.** "immagine come al solito": nothing unusual.
- **Capture method.** Francesco used **picocom v3.1** at 115200 8N1; its header opens each capture. The run sheet's `cat | tee` was not used. The content is the same raw byte stream, as in R0534's and R0535's sittings.
- **Byte faults.** Every NUL sits on the line just before the banner (power-on noise). No NUL, no lost byte and no malformed line appears after the banner. With every number masked, the two captures are **identical line for line** (`diff` empty).
- **Length.** Each capture ends after the `t=180s` status line (36 status lines, `frame=9014`). See §8, deviation 1.

**Grammar (§6.4, P6), run on each original before anything was committed** (`bash tests/host/check_log_grammar.sh logs/r0536_B<n>.log`):

```
[PASS] grammar: r0536-k-bar: K-BAR, 3 [SMP] line(s) (G1,G1,G1), 20 [BAR] line(s), 36 status line(s), 0 latched W1
[PASS] grammar: r0536-k-bar: K-BAR, 3 [SMP] line(s) (G1,G1,G1), 20 [BAR] line(s), 36 status line(s), 0 latched W1
```

Both returned rc 0. Only then were the copies made. Each copy carries the provenance header of R0535's captures: image name, size, sha256, source commit, date, card state as reported, the saved name, and the NULs and CRs removed. The header does not repeat the banner's configuration (R0535's lesson). A `diff` of each copy's body against the original with CRs and NULs stripped is empty. The grammar check gives the same PASS line on each committed copy, and `bar_sitting_rule.py` prints byte-identical output on the copies and on the originals.

**The two tools on real captures.** `check_log_grammar.sh` and `bar_sitting_rule.py` had been run only on synthetic captures (Gate 3 notes). On the real ones both ran without error. I read both against the spec and against the real lines. One example: the grammar's status-line rule takes the text between ` wk=…` and ` fifo_empty_drains=` and full-matches it against `BARF`, so it really checks the real field and does not pass vacuously. **No bug was found and neither file was edited.**

The image name in the committed copies' file names (`01-k-bar-b1.log`, `02-k-bar-b2.log`) is the orchestrator's choice; the spec names no file.

## 2. Host checks re-run at Gate 4 (A2-A6)

| check | result | log (git-ignored) |
|---|---|---|
| `tests/check_smp_barrier.sh`, `SMP_BUILD_DIR=build-r0536-k-bar-rpi4 BAR_KSMP_BUILD_DIR=build-r0536-id-k-smp` | **19 rules, 0 failed, no SKIP** | `logs/r0536_gate4_structural_k-bar.log` |
| `tests/check_smp_release.sh`, `SMP_BUILD_DIR=build-r0536-k-bar-rpi4` | **30 rules, 0 failed** (R0535's, unedited; B18 covers the `smp_idle` they do not read) | `logs/r0536_gate4_r0535rules_k-bar.log` |
| `tests/host/run_unit_tests.sh` (T1-T12, T10 and T11 live on this aarch64 host) | **UNIT TESTS PASS** | `logs/r0536_gate4_unit.log` |
| `tools/check_rpi4_boot_image.sh` on the K-BAR ELF and image, Arm tools via `RPI4_*` | **40 PASS, 0 FAIL** | `logs/r0536_gate4_bootcheck_k-bar.log` |
| `tests/check_reference_frozen.sh` | `reference/` = `8aa205e5` + R0530, R0531 | - |
| `tests/check_pmu_confinement.sh` | PASS | - |
| `tests/host/untouched_set.sh` | empty intersection | - |

Host `verify` was not re-run: the tree is the one Gate 3 verified, rc 0, 31,307 PASS / 0 FAIL (`logs/r0536_verify.log`), and HEAD changes no file it compiles. The mutation run (79 of 79 killed, the spec's 78 plus M60) is Gate 3's and was not repeated.

## 3. The reading, rule by rule (§6.5)

`python3 -I -B tests/host/bar_sitting_rule.py logs/r0536_B1.log logs/r0536_B2.log`, rc 0 (`logs/r0536_gate4_sitting_rule.log`):

```
P1 HOLDS
P2 HOLDS
P3 HOLDS
P4 HOLDS
P5 HOLDS
P6 HOLDS
```

Each verdict was checked against the lines themselves.

### P1 - release: **HOLDS**

Both boots have the three `G1` lines, each reading `arrived`, `el=2`, `midr=0x00000000410FD083`, `hyp=ABC`, `fp=ok`, `join=ok`, `stk=ok`, `fault=none`. Arrival is `arr_us` 5-6 µs, as at R0535. **Every one of the 36 status lines** in each boot (not only the 12 windows) reads `smp=3/3`. There is no `WARNING smp:`, no `[SMP] FATAL` and no `no arrival` line.

### P2 - Part A complete: **HOLDS**

Each boot has one `B1` line, then the **eighteen** `B2` lines in §3.3's order, then `B5` with `workers=0x7`, `tmo_us=100` and `cal=80`. There is no `B3` and no `B4`. Every line has `n=65536`, `min ≤ p50 ≤ p99 ≤ max`, `xd50 ≤ xd99 ≤ xdmax` and `to=0`; per ADR-0075 D6.3, that `to` also counts the `MODE` switches.

### P3 - coherence: **HOLDS**

`chk=0` in all **sixteen** `B2` lines that carry a number, in both boots. The two `ping` lines print `chk=-`, as designed. That is **1,048,576 checked rounds per boot, 2,097,152 in all, with no stale or torn data cell read after the acquire.** This is the first observation on this A72 of ADR-0075 O2's [inferred] chain: `STLR` publish, then `LDAXR`/`LDAR` acquire, then the data loads.

### P4 - the shadow is sound: **HOLDS**

In all 12 windows of both boots (and in fact on all 36 status lines):
- `to=0` for both ON classes;
- `dead=0x0`;
- **`ms=0`** for both ON classes, against `rd` of 9,723 to 14,638 (class 1) and 29,052 to 42,766 (class 3) a window;
- `nf` between 52 and 56 for every class;
- `rl` rounds > 0.

`ms=0` everywhere means the worker always found the expected serial `watch.serial − 1` in one of the two slots. **ADR-0075 Context 6's inference (the last closed record is `watch.serial − 1`) holds on the board.** Pooled over the 12 windows, `rd/nbv` = 1.000 (class 1) and 3.000 (class 3): every ON boundary in a counted field had its round accounted for, by one worker or three.

### P5 - windows: **HOLDS**

**12 of 12** windows are valid in each boot (8 needed): `late` = `fields` and `throttled=0x00000000`. The governor never waited in t = 65-120 s, and the board never throttled. Temperature rose from 28.2 to 44.3 °C over boot 1 and from 36.0 to 48.2 °C over boot 2 (`temp_mC` at t = 5 and 180 s); boot 2 started warmer.

### P6 - grammar: **HOLDS** (§1)

## 4. Part A, recorded (cycles after the calibrated bracket; `x_d` in counter ticks of 18.5 ns)

`cntfrq=54000000` on core 0, as on every secondary. The bracket calibration is `cal_min/p50/max` = 76/80/85 cycles in both boots; `cal_p50` = 80 is subtracted from every sample. Nanoseconds below use ADR-0075's 1.507 GHz (G0 §2.4; `force_turbo=1`) [inferred conversion].

| variant | k | w | boot 1: min/p50/p99/max | xd50/xd99/xdmax | boot 2: min/p50/p99/max | xd50/xd99/xdmax |
|---|---|---|---|---|---|---|
| rt-mon | 1 | 1 | 469/469/469/472 | 8/8/8 | 469/469/469/497 | 8/8/8 |
| rt-spin | 1 | 1 | 466/488/488/488 | 8/8/8 | 466/488/488/488 | 8/8/8 |
| rt-dmb | 1 | 1 | 490/490/490/503 | 8/9/9 | 490/490/490/503 | 8/9/9 |
| rt-sev | 1 | 1 | 517/517/517/518 | 9/10/10 | 517/517/517/518 | 9/10/10 |
| rt-mon | 1 | 2 | 474/480/480/486 | 8/9/9 | 486/486/486/486 | 8/9/9 |
| rt-spin | 1 | 2 | 472/480/480/488 | 8/8/8 | 472/480/480/488 | 8/8/8 |
| rt-dmb | 1 | 2 | 486/496/496/498 | 8/9/9 | 486/496/496/498 | 8/9/9 |
| rt-sev | 1 | 2 | 513/513/513/516 | 9/10/10 | 513/513/513/514 | 9/10/10 |
| rt-mon | 1 | 3 | 470/470/470/489 | 8/8/8 | 470/470/470/488 | 8/8/8 |
| rt-spin | 1 | 3 | 463/464/472/479 | 8/8/8 | 464/464/472/479 | 8/8/8 |
| rt-dmb | 1 | 3 | 482/482/482/482 | 8/9/9 | 482/482/482/482 | 8/9/9 |
| rt-sev | 1 | 3 | 498/498/498/498 | 9/10/10 | 498/498/498/498 | 9/10/10 |
| ping-mon | 1 | 1 | 453/456/456/462 | 8/8/8 | 453/456/456/462 | 8/8/8 |
| ping-spin | 1 | 1 | 437/448/448/449 | 8/8/8 | 437/448/448/460 | 8/8/8 |
| star-mon | 2 | 12 | 553/553/553/559 | 8/12/12 | 553/553/553/558 | 8/12/12 |
| star-spin | 2 | 12 | 536/568/568/582 | 8/11/12 | 536/568/568/583 | 8/11/12 |
| star-mon | 3 | 123 | 633/633/640/674 | 11/15/15 | 648/672/696/700 | 11/15/15 |
| star-spin | 3 | 123 | 622/664/688/716 | 11/15/15 | 622/664/688/714 | 11/15/15 |

What the table says:
- **A core-to-core round trip costs 464-517 cycles (≈ 308-343 ns)** at p50 with the data cell. The bare `ping` costs 448-456 cycles (≈ 297-303 ns).
- **One-way latency `x_d` is 8-9 ticks (≈ 148-167 ns, ≈ 223-251 cycles).** The round trip is about two one-way transfers plus a few tens of cycles.
- **The disciplines differ by under 11 % on each core.** `mon` and `spin` are within 4 % of each other: `rt-mon` is the faster on core 1 (469 against 488), `rt-spin` on core 3 (464 against 470), and they are equal or within 6 cycles on core 2. Sleeping in `WFE` on the monitor costs no measurable latency against spinning. `dmb` is 3-5 % slower than the faster of the two, and `sev` 7-10 % slower.
- **Each extra worker adds about 80-120 cycles**: `star` k = 2 at 553-568, k = 3 at 633-672.
- **The tails are almost empty.** p99 equals p50 (one 8-cycle bucket) in 15 of 18 lines in each boot (not in `rt-spin w=3` and the two k = 3 stars). The largest sample in either boot is 716 cycles (≈ 0.48 µs). Interrupts are masked and nothing else runs.

**The ID registers (R-BAR-ISAR), the same in both boots.**
- **`isar0=0x0000000000010000`.** The Atomic field [23:20] is **0**: no Atomic instructions, so **no LSE on this silicon**. S1 gives bits [63:20] as "Reserved, RES0." (`docs/sources/a72_trm_r0p3_id_aa64isar0.txt:24-26`). DDI 0487's field table reads `0b0000` as "No Atomic instructions implemented." (`docs/sources/ddi0487_md_id_aa64isar0_atomic.txt:11,15`). Bits [19:16] read 1 and [15:4] read 0. The rule script labels those CRC32, SHA2, SHA1 and AES, but no committed excerpt covers them, and no claim here rests on them.
- **`ctr=0x000000008444C004`.** Bit 31 is 1 (RES1) and [30:28] are 0 (RES0). **CWG = 4, ERG = 4, DminLine = 4**: 16 words, 64 bytes each. That is exactly S1 Table 4-40 (`docs/sources/a72_trm_r0p3_ctr_el0_erg_cwg.txt:9-28`: "Cache writeback granule size is 16 words.", "Exclusive reservation granule size is 16 words.", "Smallest data cache line size is 16 words."). IminLine [3:0] = 4 and the bits [15:14] are read but not excerpted, and no claim is made on them.
- Both reads ran without a trap, as ADR-0075 D6.4 argued from `HCR_EL2` = 0.

## 5. Part B, recorded (the shadow barrier at every line boundary, t = 65-120 s, 12 valid windows a boot)

**Units.** `cpl`, `X` and `C` are core-0 cycles; `x_d` and `w_t` are 54 MHz ticks. "Pooled" means counted fields over the 12 windows, with `cpl` weighted by lines. The printed `cpl` is an integer quotient, so pooled figures carry sub-cycle rounding.

### 5.1 Per class

| | boot 1 | boot 2 |
|---|---|---|
| `nf` pooled A / B / 1 / 3 (per window) | 655 / 656 / 656 / 654 (52-56) | 655 / 656 / 656 / 654 (52-56) |
| lines A / B / 1 / 3 | 204,159 / 204,751 / 204,605 / 204,287 | identical |
| **`cpl` pooled A / B / 1 / 3** | **116,076.7 / 115,947.4 / 116,743.4 / 116,868.2** | **116,035.6 / 115,928.6 / 116,715.1 / 116,894.8** |
| `cpl` per-window range, all classes | 98,155 - 121,661 (t = 95 s is the light window: 98-100 k) | 98,009 - 121,674 |
| `nbv / lines`, class 1 / 3 | 0.6927 / 0.6840 | the same |
| **`X` per boundary, mean (`xsv/nbv`)**, class 1 / 3 | **337.4 / 564.5** | **340.5 / 565.5** |
| **`X` per line (`xsv/lines`)**, class 1 / 3 | **233.7 / 386.1** | **235.9 / 386.8** |
| `X` p50 per window, class 1 / class 3 | 192-256 (median 224) / 440-480 (456) | 192-256 (232) / 432-480 (456) |
| `X` p99 per window, class 1 / class 3 | 1,384-1,648 / 1,448-1,752 | 1,408-1,584 / 1,440-1,776 |
| `X` max per window, class 1 / class 3 | 2,702-4,297 / 2,715-3,739 | 2,540-3,315 / 2,923-3,966 |
| `lag` (max per window), class 1 / 3 | **0 / 0 in every window** | **0 / 0** |
| `to`, `ms` pooled | 0, 0 (`rd` 141,720 / 419,130) | 0, 0 (`rd` 141,717 / 419,101) |
| `dead` | `0x0` on all 36 lines | `0x0` on all 36 lines |

**`lag` = 0 everywhere.** At every boundary the worker had already acknowledged the previous publish before core 0 looked. The pipelined wait never waited. `X` is therefore the cost of the hand-off itself, which is publishing the payload and sequence and reading the remote acknowledgement line. It contains no waiting for the worker. That is why its p50 (≈ 230 cycles) is close to one one-way transfer, not to Part A's round trip (≈ 470).

### 5.2 The worker side (all windows; class 1 and class 3 rounds pooled by the field)

| | boot 1 | boot 2 |
|---|---|---|
| `x_d` p50 / p99 / max per window, ticks | 12-15 / 50-59 / 101-156 | 12-15 / 50-60 / 106-139 |
| the same, ns | 222-278 / 926-1,093 / 1,870-2,889 | 222-278 / 926-1,111 / 1,963-2,574 |
| `w_t` p50 / p99 / max per window, ticks | 11-21 / 17-26 / 31-228 | 11-19 / 18-25 / 38-206 |
| **`rl/rounds` (64-B lines read per round)** | **13.75** pooled (10.51-17.41 per window) | **13.75** (10.51-17.41) |

In the shadow, `x_d` (≈ 14 ticks ≈ 0.26 µs at p50) is larger than in Part A (8 ticks). The shadow worker sleeps in `WFE` for most of a line between boundaries, whereas Part A's rounds run back to back. The difference is the wake-up and the colder state [inferred; no counter separates them]. The record read per round is **≈ 13.75 × 64 = 880 bytes**, including Paula's list at its capacity, against Gate 0's worst case of 6,680 B (R-BAR-RECSIZE).

### 5.3 `C`, its noise floor and its biases (ADR-0075 D7.4, D7.5)

`C_k = cpl_k − (cpl_A + cpl_B)/2 − xsv_k / lines_k` (D7.4), computed as `bar_sitting_rule.py` does. The per-window statistics and the A-only and B-only variants were computed by a scratch script from the same fields.

| | boot 1 | boot 2 |
|---|---|---|
| **OFF mean `cpl` (A+B)/2** | **116,012.0** | **115,982.1** |
| **`C_1` pooled** | **497.7** | **497.1** |
| **`C_3` pooled** | **470.1** | **525.9** |
| `cpl_1 − OFF` = `X/line + C_1` (the shadow's whole cost to core 0 at k = 1) | 731.4 | 733.0 |
| `cpl_3 − OFF` = `X/line + C_3` (k = 3) | 856.2 | 912.7 |
| **declared `δ_C` = `cpl_A − cpl_B`, pooled** | **+129.4** | **+107.0** |
| `δ_C` per window: range, standard deviation | −3,983 … +3,432; 1,812 | −3,635 … +3,214; 1,671 |
| `C_1` per window: range; mean ± standard error | −1,288 … +1,974; 468 ± 219 | −939 … +2,161; 467 ± 212 |
| `C_3` per window: range; mean ± standard error | −1,831 … +1,434; 355 ± 258 | −1,567 … +1,667; 410 ± 249 |
| `C_1` against A only / B only | 433.0 / 562.3 | 443.6 / 550.6 |
| ON-only bias, lower bound `cal × nbv_k / lines_k` (D7.5 (b)), class 1 / 3 | ≥ 55.4 / ≥ 54.7 | ≥ 55.4 / ≥ 54.7 |

**How to read it.**
- **`C` ≈ 500 cycles a line, at k = 1 and at k = 3 alike.** The pooled `C_1` agrees between the boots to 0.6 cycles; `C_3` differs by 56. Having three readers instead of one does not raise core 0's own inflation measurably. Each record line leaves core 0's cache once, whoever reads it [inferred: the A72 cluster's shared L2].
- **The noise floor.** The pooled A/A difference is about +110 to +130 cycles a line, a quarter of `C`. The per-window A/A difference is far larger, up to about ±4,000 cycles a line, so a single window cannot resolve `C`. The standard error of the 12-window mean of `C_1` is about 215 cycles [inferred: from the per-window spread, treating the windows as independent]. `C_1` is therefore about two standard errors above zero, and `C_3` 1.4 to 1.7.
- **The per-window spread is not run-to-run noise.** It repeats window by window in the two boots:

  | quantity, per window | correlation boot 1 vs boot 2 | mean absolute difference |
  |---|---|---|
  | `δ_C` | **0.996** | 161 |
  | `C_1` | **0.975** | 127 |
  | `C_3` | **0.990** | 102 |
  | `cpl_A` | **1.000** | 131 |

  For example, `δ_C` at t = 75 s is +3,432 and +3,214, and at t = 85 s it is −3,983 and −3,635. The machine is deterministic and the schedule is keyed to its field count, so the same fields fall in the same classes in both boots. The spread is therefore the workload's own structure sampled unevenly by the classes within a window. ADR-0075 D7.5 (c) and R-BAR-SCHED foresaw exactly that (a workload of period 16 or 32 fields, or a phase change inside a window). The instrument cannot tell those two causes apart. **A second boot of the same image does not average it down. Only more windows do.**
- **The biases.** (a) Carry-over across two or more fields is not balanced, and the A/A difference does not bound it. (b) The instrument's own ON-only cost biases `C` high by at least 55 cycles a line, so **the true `C` at k = 1 is at most ≈ 442 cycles** if the other biases are zero [inferred]. (c) Aliasing is the spread above. The write side is absent (R-BAR-WRITESIDE): the shadow writes no rows and no collision delta, so a real Denise core's `C` could be higher.

### 5.4 Two observations beside the rule

- **Lines per field.** Pooled over all classes, 817,802 lines in 2,621 counted fields is **312.02 lines a field**, with no sign of a 312/313 alternation, which would average 312.5. *State of the Art* thus ran non-interlaced fields in t = 65-120 s [inferred]. ADR-0075 Context 11 had left "whether *State of the Art* sets LACE" open. The 115,700-cycle figure, computed at 312 lines a field, is the right basis.
- **The wake counter is deterministic.** `wk` is identical in the two boots, line for line (t = 120 s: `1189855/758470/692675`). In K-BAR it counts the worker loop's `WFE` returns (ADR-0074 D8.3 as annotated), and those follow the deterministic schedule.

## 6. Reproducibility, boot 1 against boot 2 (the declared `δ`)

- **Part A.** 16 of the 18 p50 values are equal to the cycle. Two differ: `rt-mon w=2` by 6 cycles (480/486) and `star-mon k=3` by 39 (p50 633/672, p99 640/696). `isar0`, `ctr` and `cal` are identical. `x_d` is identical in every line.
- **Part B.** `nf` and lines per class are identical. `rl/rounds` agrees to two decimals in every window. The window `ratio` column is identical in all 36 lines (steady-state mean 82.83 in both). The pooled OFF `cpl` differs by 0.03 % (116,012.0 / 115,982.1). `C_1` differs by 0.6 cycles and `C_3` by 56. `X` per boundary differs by under 1 %.
- **What differs is thermal and positional:** boot 2 started 8 °C warmer, and the star-mon k = 3 bucket and the window `X` maxima moved. Nothing in the reading depends on which boot is used.

## 7. The predictions (§6.6), recorded, not judged

| # | prediction | reading (boot 1; boot 2) | outcome |
|---|---|---|---|
| Y1 | `ping-spin` and `rt-spin` (k = 1) p50 of 60-300 cycles (40-200 ns) | ping-spin 448; rt-spin 488, 480, 464 (both boots): **297-324 ns** | **falsified**: 1.5-1.6 times the top of the range. R0499's "40-200 ns per ROUND TRIP" [E] (`releases/R0499_Architecture_Decision/docs/architecture_decision.md:840-842`) was low on this A72 |
| Y2 | every p50 under 1,507 cycles (1 µs) | max p50 664; 672 (`star-spin`/`star-mon` k = 3, ≈ 0.44 µs) | **confirmed**, as Roadmap `:306` expected ("well under a microsecond", there [I, unmeasured]) |
| Y3 | `rt-sev`'s `p99 − p50` exceeds `rt-mon`'s, and `rt-sev` p50 is not below `rt-mon`'s | p50: sev 517/513/498 against mon 469/480/470 (boot 2: 469/486/470), so the second clause holds; `p99 − p50` = **0 for both** on every core in both boots; `max − p50`: sev 0-3, mon 0-28 cycles | **falsified** (first clause). On this core, masked and otherwise idle, the `SEV` wake-up is 27-48 cycles slower than the monitor's, but **not more variable**. S5's sentence says it "might be". Part of the slowness is the `DSB ISH` before the `SEV` (ADR D4.4) [inferred] |
| Y4 | `star-mon k=3` p50 above `rt-mon k=1` p50 | 633; 672 against 469-486 | **confirmed** |
| Y5 | `isar0` [23:20] = 0; `ctr` ERG = CWG = 4 | 0; 4; 4 (both boots) | **confirmed** |
| Y6 | `X` per boundary at k = 1, p50 under 1,157 cycles | 192-256 in every window of both boots | **confirmed** |

Y1 and Y3 are findings for Francesco (§6.6), not failures. Neither touches a P-rule.

## 8. Deviations, stated plainly

1. **Capture length.** §6.2 says "each capture stopped at ≤ 180 s from power-on (R-UART-RX-DAMAGE)". The run sheet (Gate 3's) told Francesco to stop when the status line shows `t=175s`. `t=` is machine time, and at `ratio` ≈ 81-84 machine time runs slower than the wall. Summing 5 s × 100/`ratio` over the 36 windows puts the `t=180s` line at about **212 s of machine running**, roughly 3.5 minutes from power-on with the boot [estimated, not measured]. The literal 180 s from power-on was exceeded, by the sheet's wording, not by Francesco. R-UART-RX-DAMAGE's onset was itself recorded on the `t=` clock ("S3 after `t=215s`, S3b after `t=235s`"), and on that clock these captures end at t = 180, below it. Neither capture shows a NUL or lost byte after the banner, and `uart_rx_overruns=0` and `tx_stalls=0` hold on every line. P1-P6 do not depend on length, since the windows end at t = 120 s. The next run sheet should key the stop to the clock the onset was measured on and say which it is.
2. **Committed file names** (§1) are the orchestrator's; the spec names none.
3. **The `isar0` fields below bit 20** are printed by the rule script under names no committed excerpt covers. They are recorded as values only.

## 9. What it means for R0537, R0538 and the Amdahl ceiling (inferred analysis, not a go/no-go)

The budget, from G0 §2.4 (`docs/gate0_research.md:106-115`): a real-time PAL line is 64.0 µs, **≈ 96,450 cycles** at 1.507 GHz. *State of the Art*'s heavy phase costs **≈ 115,700 cycles** a line at 312 lines a field (ADR-0075 Context 11, from R0532's A2 sitting: `ratio` 83.17, `releases/R0532_Window_Copy/docs/gate4_board_sitting_a2.md:22`).

**What synchronisation costs, measured.**

| quantity | cycles | ns | share of the 96,450-cycle real-time line | share of the 115,700-cycle heavy line |
|---|---|---|---|---|
| one round trip, idle (Part A, p50) | 464-517 | 308-343 | 0.48-0.54 % | 0.40-0.45 % |
| one-way hand-off, idle (Part A `x_d`) | ≈ 223-251 | 148-167 | 0.23-0.26 % | 0.19-0.22 % |
| `X` per line in the running machine, k = 1 / k = 3 | 234-236 / 386-387 | 155 / 256 | 0.24 / 0.40 % | 0.20 / 0.33 % |
| `C` per line, k = 1 / k = 3 (pooled; biased high by ≥ 55) | ≈ 497 / 470-526 | 330 / 312-349 | 0.52 / 0.49-0.55 % | 0.43 / 0.41-0.45 % |
| **the shadow's whole cost to core 0, `X/line + C`, k = 1 / k = 3** | **731-733 / 856-913** | **485 / 568-606** | **0.76 / 0.89-0.95 %** | **0.63 / 0.74-0.79 %** |
| `x_d` in the running machine, p50 / p99 / max | ≈ 390 / ≈ 1,400-1,670 / ≤ 4,350 | 260 / 930-1,110 / ≤ 2,890 | (enters only lines where Denise is critical) | |

**Against the go/no-go model.** R0533 §2.7 writes `G = S / (max(B, D, P + R + H) + X + C)` (G0 §2.5, `docs/gate0_research.md:130-131`). The Roadmap's estimate, "and not a measurement", is about 1.4× to 1.5× (`Aminds_Strategic_Roadmap_v2.1.md:306`). G0 puts it at 1.36-1.48 from Denise's host shares (`docs/gate0_research.md:158-160`). Francesco's Q4 rule makes the bar `G ≥ 100/r`, about **1.20** today (R-BAR-HEAVIEST).
- **The barrier as measured moves the ceiling by about 1 %.** Suppose the longest chain becomes `S/1.36` = 85,070 cycles. Adding `X + C` ≈ 913 cycles (the worse of k = 1 and k = 3) gives `G` ≈ 115,700 / 85,990 ≈ **1.35**. At `S/1.48` = 78,180 cycles, `G` ≈ **1.46**. Without the barrier those would be 1.36 and 1.48.
- **The bar sets a line budget, not a barrier budget.** `G ≥ 1.20` means `max(B, D, P + R + H) + X + C ≤ 115,700 / 1.20 ≈ 96,420` cycles, which is the real-time line itself, as Q4's rule implies. With `X + C` ≈ 0.9 k cycles, the bus process's line must come down to about **95,500 cycles**. That means about 20,200 cycles a line (≈ 17.5 % of the heavy line) must leave core 0 and overlap with it.
- **The margin.** Denise's host share, 26.37-32.50 %, is about 30,500-37,600 cycles of the heavy line. If that share held on the board, the margin over the bar would be about 10,000-17,000 cycles a line, **11 to 19 times the barrier's measured cost**.
- **So synchronisation, as this instrument sees it, does not decide the go/no-go.** What decides it is R0537's measurement of what Denise actually costs on the board per line, against the bus process, line by line. The host shares are not board shares (Roadmap `:306`: "host figures, not board").

**What this reading does not cover, and R0537/R0538 must.**
1. **Per-line pairs.** The critical path is `T_N = B_N + X_N + max(0, D_{N−1} + x_d − B_N)` (G0 §2.5). On lines where Denise's work exceeds the next bus line, `x_d` (p99 ≈ 1 µs) and Denise's excess both land on core 0. Means do not show this. R0537 must record `(B_N, D_{N−1})` pairs (R-BAR-JOINT).
2. **The write side.** A real Denise core writes a row (3,680 B) and the collision delta (130 B) back every line. That pressure on the shared L2 and DRAM is not in this `C` (R-BAR-WRITESIDE).
3. **A busy worker.** The shadow worker sleeps between boundaries; a Denise core would be busy, which changes `x_d` and its cache state (ADR-0075 Consequences (d)).
4. **The read side's size.** The record actually read is ≈ 880 B a line (13.75 lines), measured. That is the right figure for the read side, with Paula's list at capacity (R-BAR-RECSIZE, R-BAR-PAULA).
5. **`r` for R0538.** K-BAR's OFF classes read 116,012.0 and 115,982.1 cycles a line. That is a `ratio`-equivalent of 100 × 96,450 / `cpl_OFF` = **83.14 and 83.16**, so `G ≥ 1.203`. The window `ratio`, 82.83, is lower because it includes the ON fields, as R-BAR-HEAVIEST (m6) warned. R0538 re-reads `r` in its own image (R0537's profile on this option). The closeness to R0532's 83.17 is a cross-image coincidence the rule does not use (R-LAYOUT-LOTTERY).
6. **The A/A floor.** `C` (≈ 500) is resolved from zero by about two standard errors over 12 windows, not per window. R0537's sitting, in the same image, can lengthen the steady state or pool more windows if R0538 needs `C` tighter (R-BAR-SCHED).

## 10. Register consequences

| row | before | after this reading |
|---|---|---|
| **R-BAR-ISAR** | OPEN; closes at the sitting if P2 holds and the values are read | **CLOSED 2026-10-10**: `isar0` Atomic [23:20] = 0 (**no LSE on silicon**), `ctr` CWG = ERG = DminLine = 4 (64 B, S1 Table 4-40), identical in both boots; no trap |
| **R-BAR-LOSTWAKE** | OPEN; Fable if non-zero | **CLOSED 2026-10-10, as observed**: `to=0`, `dead=0x0`, `ms=0` on all 36 status lines of both boots (every shadow boundary of t = 5-180 s), and `to=0` in all 18 Part A variants (≈ 1.18 M measured rounds per boot plus their `MODE` switches). No lost or late (> 100 µs) monitor wake-up was seen. The inference from B2.12.2, B2.12.6 and D1.7.1.1 stands, observed rather than proved. No `gate-deep-investigation` was needed. R-SMP-MAPCOUPLE keeps the memory-type precondition |
| **R-BAR-HEAVIEST** | OPEN, R0538 | **updated**: K-BAR's OFF-class reading is `cpl_OFF` 116,012.0 / 115,982.1, a `ratio`-equivalent of 83.14 / 83.16 (`G ≥ 1.203`); the window `ratio` is 82.83 (ON included). The rule (OFF classes, never the window `ratio`) is confirmed workable; R0538 re-reads `r` in its own image. Owner unchanged |
| **R-BAR-SPACING** | OPEN (decided on correctness) | unchanged: no number in this sitting isolates neighbour traffic, and no 64-B variant was run |
| **R-BAR-SERIAL** | OPEN, R0538 | **updated with numbers**: `cal_p50` = 80 cycles (76-85); the lower bound on `C`'s ON-only bias is 54.7-55.4 cycles a line; `X` p50 192-256 (k = 1) is an upper bound. Owner unchanged |
| **R-BAR-SCHED** | OPEN, R0537's Gate 0 | **updated**: the per-window A/A difference reaches ±4,000 cycles a line and repeats window by window across boots (correlation 0.996), the positional effect D7.5 (c) foresaw. The pooled difference is +107 / +129. A second boot does not reduce it; more windows do |
| **R-BAR-JOINT** | OPEN, R0537's Gate 0 | **updated**: `x_d` in the running machine is p50 ≈ 0.26 µs, p99 ≈ 1 µs, max ≤ 2.9 µs, so the term R0537's per-line pairs must carry now has a measured size |
| **R-BAR-RECSIZE** | OPEN, R0537 | **updated**: first board measurement, **13.75 lines (≈ 880 B) read per round** pooled, 10.5-17.4 per window, with Paula's list at capacity |
| **R-BAR-TICK** | OPEN, R0538 | **updated**: the largest `x_d` was 156 ticks and the largest `w_t` 228, far from the 4,095-tick saturation |
| **R-BAR-RING2** | OPEN, *Components on Cores* | **updated**: `ms=0` everywhere, so Context 6's `watch.serial − 1` holds on the board; the row's trigger (`am_bus_den_defer`) is unchanged |
| **R-BAR-WRITESIDE** | OPEN | unchanged (§9 item 2) |
| **R-BAR-X8COPY** | CLOSED at Gate 3 (M60) | unchanged |
| **R-BAR-GUESTSYNTAX** | OPEN | unchanged (the sitting does not touch it) |
| **R-BAR-PAULA** | DECIDED (A-Q2 (a)) | unchanged |
| **R-IC-OBS-X (i)(v)** | OPEN, first instance created by R0536 | **updated**: the barrier lines' ordering is observed on the board (`chk=0`, 2,097,152 rounds); still open for the first consumer that acts on a record from another core |
| **R-SMP-DDI0487** (ordering part) | CLOSED at the ratification | the board observation (`chk=0`) is consistent with O1-O8; the A/B tables part is unchanged |
| **R-SMP-TIMEOUT** | CLOSED by R0535 as measured | unchanged; K-BAR's arrivals are 5-6 µs too |
| **R-SMP-FLIP** | OPEN | the in-image on/off measurement now exists (`cpl_k − cpl_OFF`, `C`); the flip still needs a go |
| **R-UART-RX-DAMAGE** | OPEN, Francesco's | unchanged; observation added: two captures to `t=180s` (≈ 212 s of machine running), no damage (§8, deviation 1) |
| **R-LAYOUT-LOTTERY** | unchanged | no cross-image comparison was used |

## 11. Acceptance (§7.2)

- **A1** met: ADR-0075 ratified 2026-10-10.
- **A2** met: 19 rules, 0 failed, no SKIP, on the real K-BAR build (re-run here). Mutants were 79 of 79 at Gate 3: the spec's 78 plus M60.
- **A3** met at Gate 3 and re-run here (T1-T12).
- **A4** met at Gate 3 (four OFF configurations identical by hash).
- **A5** met: R0535's 30 rules on K-BAR (re-run here) and on K-SMP (Gate 3); the existing checks (Gate 3); the boot-image check on K-BAR (re-run here, 40/0).
- **A6** met: `verify` rc 0 at Gate 3; `check_reference_frozen.sh` and the untouched set re-run here.
- **A7** met: the run sheet and the grammar tooling existed before the sitting; size and SHA-256 recorded.
- **A8** met: P1-P6 hold on both boots; the two originals are committed with provenance; the tables are written; Y1-Y6 are marked.

**Gate 4 is DONE. The release may freeze (Gate 5).**
