# R0539 - Gate 4: the board sitting and its reading (sitting 2026-10-10, reading 2026-10-10)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Francesco's choice for R0539's Gates 1-5, recorded as the Release Document asks). No escalation and no fallback was observed. Gate 4 is the board reading. Its authority is ADR-0078 D6 (RATIFIED 2026-10-10, "A-Q1: sì; C1 a; C8 ramo") and `specs/smp_flip.md` section 6 (the boots 6.3, the rule 6.4, the outcomes 6.6) and section 7 (A12). The sitting was Francesco's alone (`NEXT_BENCH_SITTING.md`, section 000000000000000). His report, verbatim: *"test eseguito, i log sono in logs/"*. The session ran nothing on the board and did not commit, push, tag or merge.

## Verdict

**TIER 1 on both titles; OUTCOME tier 1.** V1, V2, V3, V4 and V6 hold; V5 is not checkable from a capture (below). Both F boots reached `core0-fp=ok`; there is no `WARNING` and no `FATAL` in any capture. By ADR-0078 D6.5 and spec 6.6, tier 1 means: no candidate effect on the two slowest phases to within the stated thresholds, for H and for every block; R-SMP-FLIP closes at the freeze and the flip ships. R-C0-EL3FP is observed and closes (section 4).

The verdict is computed by `tests/host/flip_sitting_rule.py` (R0539's, `--selftest` 53 cases, 0 failed), not by hand; its output on the four committed captures is `tests/target/sitting_rule.out`.

## 1. The captures

| boot | arm, title | image (`kernel8.img`; `logs/r0539_bench_images.txt`) | original | committed copy (sha256) |
|---|---|---|---|---|
| 1 | S, *State of the Art* | `r0539-bench-s`, 891,996 B, `d42c8c23afe97d665d602616b744902921867ed13d65173af9a40082609bc5f0`, from `2f9bf3c6` | `logs/r0539_1_s_sota.log`, 34,343 B, sha256 `9c2840bda4b36c65f11f0449a51b57ef7cf0311f31787a9cfe96096d1fc6c0db`; 125 lines, 100 CRs, 2 NULs | `tests/target/01-s-sota.log` `d4e97270075509452ab33b2b385e562bfd517839e1090e25bbd54605f2436a27` |
| 2 | F, *State of the Art* | `r0539-bench-f`, 913,188 B, `15f66ad5b203e2438c4a4e163e0ed789dae10637642bcdece2d14001e08c6f3a`, from `2c576e89` | `logs/r0539_2_f_sota.log`, 32,843 B, `2d44eadb6b30d6d048a23ac282e1282233b75a9448f17022ce207f9c8ec707aa`; 123 lines, 98 CRs, 2 NULs | `tests/target/02-f-sota.log` `31eaee41c60a17003c8d6fc445db94b3eca36cbcc5349a0a9d3fe3821496802e` |
| 3 | F, *Capricorn One* | `r0539-bench-f`, 913,180 B, `8d6175bd0ca638b78fcbddb6756f80aa60c9aa334774e7a0d5296291e830064f`, from `2c576e89` | `logs/r0539_3_f_capricorn.log`, 34,857 B, `249e5a2b4b9eaab325094d0692bf839f092e83146cfe3ed82adcd8a39e3e190d`; 119 lines, 94 CRs, 2 NULs | `tests/target/03-f-capricorn.log` `a1ecc760db971fab84566e38df2e07a026092a4e73d83ebda498d4e06f634a54` |
| 4 | S, *Capricorn One* | `r0539-bench-s`, 891,988 B, `abea63aeb0ec0e41e7bfab6230bcea139c929d525249a5a5f1f6e20fcd74f7f7`, from `2f9bf3c6` | `logs/r0539_4_s_capricorn.log`, 41,402 B, `0e2bbcd2710724ccf85856fec5dd7ec4f58fcf687800ce931bf03d1134586b65`; 128 lines, 103 CRs, 2 NULs | `tests/target/04-s-capricorn.log` `be5b180a0dafde99c2bb9338c3802a4f9c40ecbb73cf591219d7bfc0a9ac1be4` |

- **What the copies are.** Each copy is the original with the carriage returns and the two NUL bytes removed (the NULs sit at byte offsets 539 and 541, directly before the banner at 544, in all four) and a `#` provenance header added, in the form of R0535-R0537's copies. Nothing else changed: the picocom header and the power-on noise are kept. A byte check found only printable ASCII, tab and line feed in the copies. **They are console text only: no ROM, ADF or firmware content bytes** (the captures print the ADF's name, size and sha256, as at every earlier sitting). The header of each copy records the image, its size and sha256, the source commit and the original's hash. The kernel hashes above are those the session recorded when it built the images; the session cannot re-hash what Francesco copied to the card (it is the same chain as R0537's, whose Gate 4 re-hashed from the build directory), but the banners show `r0539-bench-s`/`-f` and the right `disk=` in all four.
- **Source of the F images.** The F images were built from the branch commit `2c576e89`; `git diff --stat 2c576e89 HEAD -- src include tools third_party CMakeLists.txt tests reference` is empty at Gate 4 (HEAD `df0152ad`, main merged in). The S images were built from `git archive 2f9bf3c6`; their hashes equal R0539's identity record (S-sota `d42c8c23...`, S-capricorn `abea63ae...`, `releases/R0539_SMP_Flip/R0539_SMP_Flip.md`, Gate 3).
- **Banners.** `r0539-bench-s` and `r0539-bench-f` as expected. The F banners read `... stages=off smp=on disk=...`; the S banners carry no `smp=`.
- **Storage.** `[R0463] storage: 3 entries in /aminds/disks` in all four: the title's ADF, its macOS `._` sidecar and the `parcheggio` folder, as at R0537's sitting. Each capture loaded the title named in the banner.
- **Byte faults.** None after the banner. `uart_rx_overruns=0` and `throttled=0x00000000` on every status line (40, 37, 41, 51). No `WARNING`, no `FATAL`.
- **Length against the sheet.** The sheet said to stop at `t=180s` (boots 1, 2) and `t=205s` (boots 3, 4). The captures end at `t` = 200 s (boot 1), 185 s (boot 2), 205 s (boot 3) and 255 s (boot 4); the rule reads only `30 <= t <= stop` (180, 205), so the extra windows are ignored. All four end after a complete status line.
- **The F boot lines.** Each F capture has, between `[BOOT] 4` and `[BOOT] 5`, exactly one line:
  - boot 2: `[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=6/5/5`
  - boot 3: `[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=6/6/6`

  Every F status line reads `smp=3/3 wk=3/2/1`.

## 2. The checks on the committed copies

| check | result |
|---|---|
| `python3 -I -B tests/host/flip_sitting_rule.py` on the four committed copies | exit 0; output **byte-identical** to the session's run on the four originals (`logs/r0539_sitting_rule.out`); sha256 of both `97766dde4e29a8c2c5e9a72bfc6c16d4262ddd43390aaa352210028c2245ede3` |
| `flip_sitting_rule.py --selftest` | 53 case(s), 0 failed |
| `bash tests/host/check_flip_grammar.sh` on each committed copy | PASS x4: `r0539-bench-s: OFF, no SMP output` (boots 1 and 4); `r0539-bench-f: DEFAULT, 1 G6, 37 status line(s), 0 latched W1` (boot 2) and `... 41 status line(s) ...` (boot 3). Also PASS on the four originals |
| second reader (fresh `git clone` of the branch at `df0152ad`, blind: the committed tool and the copied captures, nothing else read) | the same rule output, same sha256 as above; `--selftest` 53/0; grammar PASS x4. **Stated limit:** the session cannot commit, so the clone holds the committed tree and the four copies and the output file were copied into it from the working tree; the copies' sha256 were compared with the originals' recorded values before the run. Francesco's commit makes the repeat possible from a pure clone |

## 3. The rule's reading (spec 6.4)

Validity (D6.6): **V1 holds** (grammar), **V2 holds** (both F: ` smp=on`, no research token, exactly one G6, ` smp=3/3` on every status line, no WARNING/FATAL), **V3 holds** (neither S capture has `smp=` or an `[SMP]` line), **V4 holds** (`throttled=0x00000000` throughout), **V6 holds** (equal `disk=` within each title). **V5** (the firmware: `start4.elf` of 2026-06-18, no `armstub*.bin`) is not checkable from a capture and Francesco's report does not mention it; it is neither confirmed nor contradicted here (section 7).

### 3.1 *State of the Art* (stop t=180s)

Valid windows S=31, F=31, common 31; **n(H) = 28** (S's `ratio` below 100); runs (start, end, length) (30, 35, 2), (50, 55, 2), (65, 180, 24). The two runs of 2 windows yield no block; the run of 24 gives 20 sliding blocks of 5.

| unit | dR | dC | dI | dL | dcyc | dm | tau | tier |
|---|---|---|---|---|---|---|---|---|
| **H** (28 windows) | 0.00 | +0.088 % | +0.004 % | -3.774 % | 32,479.13 | 1,364.51 | 183,255.35 | **1** |
| 20 blocks, t = 65..85 through 160..180 | 0.00 in 19, **-1.00** in 1 | +0.034 % to +0.175 % | -0.013 % to +0.011 % | -4.575 % to -3.612 % | 12,268.79 to 64,524.71 | -325.70 to 2,088.15 | - | **1** each |

- **The worst unit** is named by the script as H; every block is tier 1. The largest `|dR|` of any unit is the block t=130..150 at **-1.00**, which is exactly on the threshold and inside it (comparisons are `<=`, spec 6.4); its `dC` is +0.175 %, the largest block `dC`.
- Window by window (the 28 windows of H): `ratio` F minus S is between -1 and 0 points; F's cycles per field relative to S's range -0.671 % to +0.545 %.

### 3.2 *Capricorn One* (stop t=205s)

Valid windows S=36, F=36, common 36; **n(H) = 12**; runs (30, 40, 3), (105, 115, 3), (180, 205, 6).

| unit | dR | dC | dI | dL | dcyc | dm | tier |
|---|---|---|---|---|---|---|---|
| **H** (12 windows) | 0.00 | -0.130 % | -0.002 % | -3.166 % | -42,626.32 | 1,372.88 | **1** |
| block t=30..40 (run of 3) | 0.00 | -0.117 % | +0.005 % | -3.494 % | -38,033.17 | -552.64 | **1** |
| block t=105..115 (run of 3) | 0.00 | +0.303 % | -0.003 % | -4.011 % | 95,355.38 | 120.39 | **1** |
| blocks t=180..200 and t=185..205 (the heaviest phase, `ratio` 76-91) | 0.00 | -0.333 % | -0.002 % | -2.545 % | -131,126.46 | 4,344.88 | **1** (both) |

- The heaviest phase (`t >= 180`) is the one the C1 block criterion was written for (revision 1 would have hidden a cost there behind the median of H); its two blocks show `dC` -0.333 %, i.e. F's cycles per field are 0.33 % lower than S's there, not higher. Window by window in H, F's cycles per field relative to S's range -0.382 % to +0.431 %.

**OUTCOME = the worst tier of the two titles = tier 1.** Verdict as the script prints it: *TIER 1 - no candidate effect on the two slowest phases to within the stated thresholds, for H and for every block. R-SMP-FLIP closes at the freeze; the flip ships.*

## 4. R-C0-EL3FP: observed

The row (ADR-0078 D3.4, D6.6; `SMP_SUBSTRATE_MILESTONE_STATE.md`) stood on a chain whose last link was inferred: the A72 resets `CPTR_EL3.TFP` to 1; the open stub writes `0x33ff` [read, S3]; cores 1-3 reached `fp=ok` [observed at R0535]; "core 0 runs the same `_start`" was [inferred, not observed]. Its two silent signatures were an empty capture (the `boot.S` hunk's `mrs x0, cptr_el2` trapping to EL3 through `TCPAC`) and a capture ending at marker 3 with no marker 4 (the `fpcr` read trapped through `TFP`).

**Observed on both F boots:** the banner is there (not signature 1); `[BOOT] 3`, then `[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping`, then the G6 line, then `[BOOT] 5 ... [BOOT] 8` and the run to the end of the capture (not signature 2); and the G6 line carries `core0-fp=ok`. By construction `smp_rpi4_core0_vectors()` reads `fpcr` at EL1 with core 0's vectors installed, before `mmu_enable`, and a trap there is a named `FATAL` and a halt (`smp_rpi4.c:416-421`; spec 2.5, F4/T15); the G6 line is printed after it, so its presence is the proof by order. Core 0's FP/SIMD register access did not trap to EL3, EL2 or EL1 on the Raspberry Pi 4 Model B Rev 1.5, on both F boots. The chain's last link is thereby observed. **R-C0-EL3FP closes.** What this does not show: that `CPTR_EL3.TFP` itself is 0 as a register value (no read of it was made); it shows that no trap occurred on the `fpcr` read and on the preceding `mrs cptr_el2`/`msr` writes, on this firmware, in two boots.

Two further observations: the S boots show no `[SMP]` line and no `smp=` field, as D1 requires; and the F boots' `arr_us` are 6/5/5 and 6/6/6 against 5-6 at R0535 and R0537.

## 5. Recorded, not judged (spec 6.4)

The F-minus-S figures over **all** common windows, outside H as well:

| title | windows | dR | dC | dI | dL |
|---|---|---|---|---|---|
| *State of the Art* | 31 | 0.00 | +0.088 % | +0.004 % | -3.744 % |
| *Capricorn One* | 36 | 0.00 | 0.000 % | +0.031 % | -3.330 % |

- **The all-window figures are medians**; the extremes are larger: in *Capricorn One*'s 36 windows F's cycles per field relative to S's range from -1.466 % (t=130, `ratio` 106/107, a window outside H, where S is above real time) to +0.516 %, and `ratio` F minus S from -1 to +1 points. These are reported and are not judged by the rule.
- **`dL`: reported, not explained.** The `lpf` column (`l1d` events per field, the L1D counter of the `pmu:` field) is **3-5 % lower on F than on S** in every unit of both titles (-2.5 % to -4.6 %), while `ipf` (instructions per field) agrees to 0.03 % and cycles per field to 0.33 %. The tier-1 test does not use `dL` (only `dR` and `dC`); `dL` enters the rule only inside tier 2's coverage band, which was not entered. This release did not investigate why the L1D event count differs; no mechanism is claimed. It is carried as an observation for whoever reads the `pmu:` fields next (a register row, section 8).
- The window tables (`t`, both `ratio`, `cpf`, `bpf`, `ipf`, `lpf`, `temp_mC`) are in `tests/target/sitting_rule.out`. `temp_mC` ranged over 29.2-47.2 degC (boot 1), 30.6-46.7 (boot 2), 31.1-46.7 (boot 3) and 33.1-50.1 (boot 4, which ran to t=255 s); `throttled` was 0 throughout.

## 6. The layout lottery did not show up here

ADR-0078 D6 (rev 2, N4) pre-declared that **tier 2 or 3 was the likely outcome**, because the layout lottery (R0460: about 6.3 % between images of one source) is larger than the thresholds (1 point of a `ratio` of about 77 is 1.3 %; 2 % of cycles per field is about 1.5 points), and that the block criterion made a layout effect confined to one phase more likely to leave tier 1. **What was observed is the opposite:** every unit of both titles is inside tier 1, the largest `|dC|` of any unit is 0.333 % (H and blocks), the largest block `|dR|` is 1.00 (on the threshold), and the F image's cycle count per field is within 0.09 % of S's over all windows of *State of the Art* and equal over those of *Capricorn One*. The F images differ from the S images by the seven `boot.S` instructions and the G6 line's code and data; the per-symbol difference at Gate 3 was exactly `{hang, primary_core}` (spec 5.1), so the flip left every other symbol's address unmoved on the plain image, which is the mechanism by which the layout of the hot code was not disturbed [inferred from Gate 3's identity record; the Kickstart bench images were not re-diffed against each other at Gate 4]. The lottery is therefore **not shown to have been absent in general**: this is one pair of images per title, and the statement of D6 stands that a cross-image figure cannot remove it. R-LAYOUT-LOTTERY keeps its other readings; the tier-2 attribution of ADR-0078 was not needed.

## 7. What this sitting does not show

- **V5.** The firmware inputs (`start4.elf` of 2026-06-18, no `armstub*.bin`) are not in any capture; Francesco's report does not state them. The reading assumes the card is as at the last sittings, as spec 6.2 required; the claim rests on his saying nothing to the contrary, not on a statement. If he changed the firmware, V5 asks him to say so. **[Annotated at the closure of SMP Substrate, 2026-10-10: Francesco stated "Confermo che il firmware era lo stesso (start4.elf del 18/06/2026, nessun armstub*.bin)". V5 holds; the reading of tier 1 now rests on his statement, and R-PROBE-FWREV does not trigger.]**
- **The idle cores' cost.** There is no in-image control for "cores released" against "not released" (D6, G0 4.1): the benchmark bounds the total effect on two titles; it does not prove that the idle cores cost nothing. Two titles, not three: *Workbench 1.3* (`ratio` about 84-88) was not benchmarked (spec 6.7 point 3).
- **A cost confined to 1 or 2 windows** is not seen by the blocks (D6.4, disclosed).
- **Cycle-exact identity** between S and F was never claimed: the two images are different programs; the figures above bound the difference in their speed on the board, once each, per title.
- **The picture and the audio.** Francesco's report says nothing about either; the run sheet did not ask for it as a criterion.

## 8. Rows touched by this reading

- **R-SMP-FLIP: closed** (tier 1; ADR-0078 Register; freeze, `docs/adr_history.md`).
- **R-C0-EL3FP: closed** (section 4).
- **R-SMP-FP0: closed** (delivered; observed on core 0 by `core0-fp=ok` in two F boots, no FATAL; Roadmap `:302` named, not edited).
- **R-SMP-COMMENTS: closed** (the three comments are in since Gate 3; F7 pins them).
- **R-SMP-DDI0487: closed** at Gate 0 (the A/B tables read), listed in ADR-0078's register as closed.
- **Unchanged, as ADR-0078 says:** R-SMP-ASYNC (re-owned to the first release that unmasks an interrupt), R-PROBE-L2CTL (carried to *Components on Cores*' Gate 0), R-SMP-MAPCOUPLE (open), R-PROBE-FRAGMENT (the closure audit), R-LAYOUT-LOTTERY (no new reading needed), R-FLIP-DECL, R-FLIP-STALEDIR, R-FLIP-SCAN, R-ENGPROF-STALE, R-PIN-STALE.
- **New observation row, not decided by the session:** the `dL` difference of section 5 (L1D events per field about 3-5 % lower on F, instructions unchanged) is recorded in the freeze as **R-FLIP-L1D** (owner: whoever next reads the `pmu:` `l1d` field, in particular *Components on Cores*' Gate 0; trigger: that reading).
