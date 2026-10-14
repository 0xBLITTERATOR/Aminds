# R0543 - Gate 4: the board sitting and its reading (sitting 2026-10-14/15, reading 2026-10-15)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Francesco's Q12, recorded as the Release Document asks). No escalation and no fallback was observed. Gate 4 is the board reading plus the host validation the specification assigns to it (SPEC 9 A7, A9, 10). Its authority is ADR-0082 (RATIFIED 2026-10-13, "R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco.") D3, D6-D8 and `specs/cores_default_flip.md` section 8. The sitting was Francesco's alone (`NEXT_BENCH_SITTING.md`, section 0000000000000000000); the session ran nothing on the board and did not push, tag or merge.

## Verdict

**TIER 1, final.** The rule script and its independent Perl second reader both read **TIER 1** on the three titles (`OUTCOME = the worst tier of the three titles = tier 1`, exit 0). V1, V2, V3, V4, V6, V7 and V8 hold; V5 (the firmware) is Francesco's statement, below. *State of the Art*, *Capricorn One* and *Workbench 1.3* each read tier 1 for H and for every block; `ratio_F` is 100 in every window of every unit (`eff` 100.0, `min(ratio_F)` 100), so the prediction of D7 (F runs in real time on all three titles) held. The script's last line was "tier 1, pending his statement" (ADR-0082 D3); **the statement has been received** (below), so by D3 the verdict is final: **R-CORES-DEFAULT closes, the flip ships, and `r0543-gate3` may merge to `main` at the freeze.** The write test reads **PASS** (after one wrong-disk invalid boot pair, repeated, section 4). The optional boot is outside the tier (section 5).

## Francesco's statements, verbatim

The statements below are as received, in his words (the session translates nothing into the record).

1. On the sitting as a whole: *"Ho completato tutti i test e trovi i log e gli adf dove indicato. il firmware non è cambiato. I kernerl F erano visivamente più gluidi e l'audio non era mai calante. Persiste il tearing.."*
2. On the tearing, asked about specifically: *"R0543: tearing uguale a prima, nessun peggioramento."*
3. After the redo of boots 7 and 8: *"Ok rieseguiti gli step 7 e 8, il workbench all'avvio 8 è partito a t=65."*

**Reading of them against the rule.**

- **V5 (the firmware): holds.** "il firmware non è cambiato" is his statement that the card's firmware is the one of the last sittings (`start4.elf` of 2026-06-18, no `armstub*.bin`). R-PROBE-FWREV does not trigger.
- **Picture and sound (ADR-0082 D3, the merge condition; the question the run sheet asked "in so many words").** His answer is not an adverse report. The F kernels were "visually smoother" and the audio "never dropping" (`calante`, flat/sagging): an improvement, which fits the measured `ratio` (S 76-94 in the windows of H, F 100). The one defect he names is the **tearing, which persists**, and he says expressly that it is **the same as before, no worsening** ("tearing uguale a prima, nessun peggioramento"). That is **not a regression of this release** and **not a STOP with a finding** (SPEC 8.7 and ADR-0082 D3 make a *differing or worse* picture or sound a STOP; the tearing is the pre-existing, known defect of R0510 (R0510-B, the asynchronous present-at-vblank flip, NEGATIVE and withdrawn as default on 2026-10-02, parked for *Components on Cores* where it waits for the timer; `COMPONENTS_ON_CORES_MILESTONE_STATE.md`, carried-from-the-Reference rows, and C-PRES-MIX) and is not changed by the flip. It is recorded here as pre-existing, so that no later reader takes it for a cost of the cores. A fix is not R0543's (R0510-B has its own owner and trigger; this release's Excluded list names the timer and presentation).
- **Workbench boot 8 reached the desktop**, "partito a t=65" (the redone boot; the capture's last status line is at `t=65`). His words, recorded; no capture shows a desktop.

## 1. The benchmark: boots 1-6

### 1.1 The captures

All six were taken with picocom (115200 8N1), cold starts, hands off. Copies are in `tests/target/`: the original with CR and NUL removed, a `#` provenance header (the original's name, size and sha256), non-printable bytes (none beyond the CR/NUL) shown as `?`. **They are console text only: no ROM, ADF or firmware content bytes** (the captures print the ADF's name, size and sha256 as at every earlier sitting). Images are `tests/target/bench_images_r0543.txt` (the build table, copied from `build-r0543-f-sota/`); the F images were built from the branch commit `f4a805f8` and the S images from `main` `6c5b1c34` (the pre-flip base), V6's cmp-identity (the flip commit with `-DAMINDS_SMP_CORES=OFF` equals the S image, kernel8.img and ELF) read `yes`.

| boot | arm, title | image (`kernel8.img` bytes, sha256) | original (`logs/`), sha256 | committed copy (`tests/target/`), sha256 |
|---|---|---|---|---|
| 1 | S, *State of the Art* | `r0543-bench-s`, 913,188, `48e98688918bdd89...` | `r0543_1_s_sota.log` 32,083 B, `4ada45c7e5522d27...` | `r0543_1_s_sota.log` `d2fc9b7c5618e52d...` |
| 2 | F, *State of the Art* | `r0543-bench-f`, 919,832, `3ecff8cb21db8a4d...` | `r0543_2_f_sota.log` 32,056 B, `9c60945a12285d36...` | `r0543_2_f_sota.log` `a0fe3da8d451cb6c...` |
| 3 | F, *Capricorn One* | `r0543-bench-f`, 919,816, `826c65de3f6d0d30...` | `r0543_3_f_capricorn.log` 34,955 B, `0d10d513999689737...` | `r0543_3_f_capricorn.log` `21b0fe4bad490f72...` |
| 4 | S, *Capricorn One* | `r0543-bench-s`, 913,180, `ba337db368fec872...` | `r0543_4_s_capricorn.log` 37,097 B, `5c32b21ebe830090...` | `r0543_4_s_capricorn.log` `7766f280c693a0d0...` |
| 5 | S, *Workbench 1.3* | `r0543-bench-s`, 913,140, `58483cb120db974c...` | `r0543_5_s_wb13.log` 34,017 B, `241c0e9011d36625...` | `r0543_5_s_wb13.log` `0e975c41c80b4521...` |
| 6 | F, *Workbench 1.3* | `r0543-bench-f`, 919,784, `70141f6db23edcb2...` | `r0543_6_f_wb13.log` 34,044 B, `ad730d76bb9446e0...` | `r0543_6_f_wb13.log` `6133246c90aac93c...` |

Full sha256 of the originals: `4ada45c7e5522d2732d2f3d0fa062078c870985b602d9e2e3887d81bdf2df44a`, `9c60945a12285d365749c08560cfd061235433d501d0467bc4c798987d5470f7`, `0d10d513999689737b60230764fa541189e4474e64db4eb750b85c61f4a1492c`, `5c32b21ebe830090ea35efcbc3c0d83a52df6bc0ce9ae464c12851fd0c57c214`, `241c0e9011d36625f081dc8165d87c4653c27c72f84381fca7f0506a769a05b8`, `ad730d76bb9446e0f4f5f629e088e40dac21c59c6848c96328f44f3d80bf24e5`. Full sha256 of the copies: `d2fc9b7c5618e52da13bef7ea9e09d6b81aee0c0e0751a2ba5c3cf95b6565ce2`, `a0fe3da8d451cb6c2957cd113a9097554ed67b953b426d0b791cd8ea07e79b76`, `21b0fe4bad490f72e7a07299dd4111ff8ece5d386c0e76e3138bd3fe8720a49b`, `7766f280c693a0d0755ed6a16327c5ed852394aa2ea07f85b281d07f024bfda4`, `0e975c41c80b4521898a3a1451e9b44b024b2381724950b59dea26fb2d37ff09`, `6133246c90aac93c7deb1270f2181d7df34b9b81de24998131512d37b6b54cc5`.

- **Source of the F images.** Built from `f4a805f8`; `git diff --stat f4a805f8 HEAD -- src include tools tests third_party reference` is empty at Gate 4, and `CMakeLists.txt` differs by two lines (Gate 3's later fixes to `verify`'s echo lines, `f38726fe` and `cd3c86e5`; no build input).
- **Banners.** `r0543-bench-s` / `r0543-bench-f` as expected; the F banners hold ` smp=on smp-cores=on`, the S banners no `smp-cores` (R-CORES-STALEDIR's two witnesses, read). Each capture loaded the title named in the banner.
- **F boots.** Each has exactly one `[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=6/6/6`; `wk` rises on every F line (boot 2: 153,278 to 4,606,882; boot 3: 156,182 to 6,381,147; boot 6: 156,178 to 5,873,820; the other two cores at 2/1) and is constant `3/2/1` on every S line (V2, V3).
- **Faults.** No `FATAL`, no `WARNING`; `throttled=0x00000000` on every status line of all six (36, 36, 41, 44, 40, 40 lines) (V4).
- **V7 (the machine state, eight fields at every common `t`, S against F per title): holds**, equal at every `t` of the three titles. V7 is exact between images with the same step structure (S and F share it, ADR-0082 D8); this is the free C-specific check, and it read equal.

### 1.2 The rule's reading

`python3 -I -B tests/host/default_flip_rule.py benchmark ...` on the six copies and the build table; the output is `tests/target/r0543_rule_benchmark_copies.out` (the session's run on the originals, `r0543_rule_benchmark.out`, differs from it only in the paths printed). Exit 0.

| title (stop) | windows S / F / common | n(H) | H: dR | H: eff | H: min `ratio_F` | blocks | blocks' dR | blocks' `eff` | title tier |
|---|---|---|---|---|---|---|---|---|---|
| *State of the Art* (180) | 31 / 31 / 31 | 28 | +18.00 | 100.0 | 100 | 20 | +17.00 to +20.00 | 100.0 | **1** |
| *Capricorn One* (205) | 36 / 36 / 36 | 12 | +8.50 | 100.0 | 100 | 2 (t=180..200, 185..205) | +24.00 | 100.0 | **1** |
| *Workbench 1.3* (200) | 35 / 35 / 35 | 35 | +7.00 | 100.0 | 100 | 31 | +7.00 to +11.00 | 100.0 | **1** |

- **dR** is F minus S in `ratio` points over the unit; positive is F faster. No unit is adverse (adverse is `dR < -1.0` or `dC > +2.0 %`); the cycle statistics are taken only on windows where F is unpaced, and every F window is paced at 100, so `dC` etc. read `n/a` (D6 (iv): the cycles-per-field statistics are not defined where F is held to real time; the effect is the `ratio`).
- **The prediction (D7), written before any capture: F at `ratio` 100 in every window of the three titles.** It held in every window (`min(ratio_F)` 100 in every unit). The title's tier is its worst unit's; the outcome is the worst title's.
- **S below real time:** *State of the Art* `ratio_S` 80-94 in H (80-103 overall), with three windows outside H (t=40: 100/100, t=45: 103/100, t=60: 101/100, F not judged there; the floor "F >= 99 where S >= 99" held); *Capricorn One* `ratio_S` 100 or more (up to 128) in the 24 windows outside H, and below 100 in the 12 of H (76-91 in the heaviest phase `t >= 180`); *Workbench 1.3* `ratio_S` 89-94 in all 35 windows (all in H). The favourable difference is never a reason for tier 2 (D6).
- **`max_step_cck`** (recorded, R-FQ-BOARD's reading, C5): *State of the Art* **45,210 cck = 199.2 lines** on S and on F; *Capricorn One* 178 cck (0.8 line) on S and F; *Workbench 1.3* 182 cck (0.8 line). **R-FQ-BOARD's first trigger (`max_step_cck >= 57,885` = 255 lines) did not fire**; the longest step observed is 199 lines at the shipped depth 256.
- **`l1d` per field (R-FLIP-L1D: read and recorded, not judged):** *State of the Art* H median S 42,701.253, F 44,444.408; *Capricorn One* H median S 53,121.202, F 49,155.976; *Workbench 1.3* H median S 37,866.212, F 41,862.412 (all-window medians in the script's output). F is higher on two titles and lower on one; the earlier R0539 observation (F 3-5 % lower on both of its titles) does not repeat in this form; the image is different (cores on) and the instrument is not in the rule. Recorded, no mechanism claimed.
- **Second reader.** `default_flip_rule_2.sh` (Perl, `Math::BigRat`, sharing no code with the first reader but the two grammar checkers) agrees: `OUTCOME ... tier 1`, `VERDICT: TIER 1`, exit 0 (`tests/target/r0543_rule_benchmark2.out`, `..._copies.out`, sha256 `cb19d0f01f934144...`, both identical).

## 2. The independent re-reads

| check | result |
|---|---|
| first reader on the six **copies** (in the work tree) | exit 0, `TIER 1`; output `tests/target/r0543_rule_benchmark_copies.out` (sha256 `92d760905d8ab493...`) |
| second reader (Perl) on the copies | exit 0, `OUTCOME ... tier 1` / `VERDICT: TIER 1`, identical to its run on the originals (sha256 `cb19d0f01f934144...`) |
| fresh `git clone` of `r0543-gate3` at `a9721d01` under `/home/francesco/projects/r0543-g4-reader/` (outside the repository), the copies overlaid, both readers re-run: benchmark, the redone write test, the optional boot | **identical output files** (`cmp`) to the work tree's for all four (benchmark first reader, benchmark second reader, `w`, `o`); `--selftest` of the first reader 98 case(s), 0 failed, of the second reader's wrapper 98, 0 failed. The clone was deleted. Stated limit: as at R0539, the clone holds the committed tree and the copies were overlaid from the working tree, because the session's commit comes after the re-run |

## 3. The host Oracle with cores on (SPEC 9 A7)

`bash releases/R0541_Denise_Core1/tests/host/oracle_cores.sh <build-dir> <work-dir>` on a clean `git clone` of `r0543-gate3` at `a9721d01` (the flip commit `f4a805f8` plus Gate 3's documents; no `src/machine`, `include/aminds` or `reference/` file differs from `main`), Release build in `/home/francesco/projects/r0543-g4-scratch/build` (deleted afterwards), ROM and diskettes read in place (`ee05862d8102a084...` is the ROM's sha256 as the script prints it). The cores schedule is the machine the shipped image runs (`aminds_machine_cores`, the replay wraps of `rx_cores.c`; image C's code). Output: `tests/target/oracle_cores_r0543.out` (scratch path abbreviated to `SCRATCH`), sha256 `e8fb4a23fe0fa240dd451bd2c16272a54ddb4f8fed720bfaf4046e7d2146b18f`. Exit **5** (every check holds, plus an `rcm` finding, below), the same as R0541's Gate 4 run.

| title (fields) | manifest, rows, audio, bar: serial vs cores | (2) F lines = golden | (3) barriers serial vs cores | (4) frames and audio vs the Frozen Reference, epsilon = 0 | (5) delay seeds 1 and 2 | (6) `fqw` / `ww` |
|---|---|---|---|---|---|---|
| *State of the Art* (12,800) | SAME x4 | PASS (3,916 lines with `frame_lines` not 312 or 313, counted) | PASS identical at 3,993,600 | **12,800 exact, 0 failed, VERDICT PASS** (frames); audio 14,164,800 samples, 0 differing, PASS | PASS identical | `fqw` 0 / `ww` 12,800 = F lines, both runs |
| *Capricorn One* (12,000) | SAME x4 | PASS | PASS identical at 3,744,735 | **12,000 exact, 0 failed, PASS**; audio 13,282,107 samples, 0 differing | PASS identical | 0 / 12,000, both |
| *Workbench 1.3* (6,000) | SAME x4 | PASS | PASS identical at 1,872,000 | **6,000 exact, 0 failed, PASS**; audio 6,639,750 samples, 0 differing | PASS identical | 0 / 6,000, both |
| (c) *Workbench 1.3*, 120 fields, R0522's `t7b_script.txt` (all eleven event kinds, a key reset at field 30) | SAME x4 | - | - | - | - | `fqw` 0, `ww` 120; drains reset 1 |

**Result: the Oracle on the cores schedule reads epsilon = 0 on the three titles, every check holds, with the `rcm` finding (D10.6) reported, not a pass of that item.** *The finding:* the worker's largest per-replay CPU time (`rcm`) is 5,247,208 / 2,898,000 ns (*State of the Art*), 5,652,000 / 3,257,750 ns (*Capricorn One*) and 2,004,667 / 2,330,167 ns (*Workbench 1.3*), above the 100 us reading rule, for runs c1 / c2. This is the finding R0541 recorded at Gates 3 and 4 and **Francesco accepted at R0541 Gate 4** ("R0541 Gate 4: 1 accetto, 2 accetto, 3 registra": item 2, `rcm` exit 5 on a VM, recorded against R-K-WORST-REPLAY): the host is a QEMU virtual machine (`systemd-detect-virt`: `qemu`), the figures are host-scheduling noise (R0541's runs read 4.4-12.6 ms for the same quantity), and the board's own reading is the K image's worst replay of 0.052-0.077 ms (R0542 sitting (c)). It is not a FATAL and not R-Q3-RETURN. The runs were not invalid (`exit 4` did not occur): no repeat was needed. No new row.

## 4. The write test: boots 7 and 8

### 4.1 The first attempt: a wrong-disk invalid boot, to be repeated (the run sheet's rule)

Captures `r0543_7_t_wbtest1.log` and `r0543_8_t_wbtest2.log` (copies in `tests/target/`, same names; originals `eb0eab0caafc136d...` and `c4d591b061c83103...`), card files `card_r0543_1.adf` and `card_r0543_2.adf`. Both captures print `[R0463] storage: loaded wbtest.adf ... sha256=921ccb7e662e0c281c3533a0a8e194eaa162abc8a4f35b79abb57249ad6dc4c5`, which is the sha256 of `Wb13_1.adf` (the plain *Workbench 1.3* diskette; read: `sha256sum ~/Amiga_Floppy/Wb13_1.adf`), **not** of `r0531_test.adf` (`a450c5719831c5ec...`), the file `wbtest.adf` was to be a copy of. So the card's `wbtest.adf` held a copy of the wrong diskette, and **no write test took place**: boot 7 ends with `gen=0`, `wt_commits=0`, `wt_sectors=0` at `t=255`, and the walker reads `dirs=23 errors=0 unref=0 bmx=0` on both card files (the 23 of the plain disk), not the `dirs=33` of the written test disk.

The reader printed `WRITE TEST: FAIL - a STOP with a finding` (`tests/target/r0543_rule_w.out`, `..._copies.out`) because it cannot see which disk was loaded from the numbers alone. The session read the disk's sha256 from the capture and **classified the pair as a wrong-disk invalid boot, which the run sheet says is repeated** (the run sheet's "what is repeated": "il disco o il kernel sbagliati"; spec 8.7). It is **not** a failure of the flip: the two captures incidentally show *Workbench 1.3* (the plain disk) booting with the cores on, with no `FATAL` and no `WARNING` and `throttled` 0 (a bonus reading, not part of the rule; nothing was written, so no write counter moved). Two further notes: the reader's `FAIL` is correct about what it can see (the counters are wrong for a write test), and it is therefore kept in the record unedited; a reader that checks the disk's sha256 against `a450c571...` would have said INVALID instead of FAIL (carried as an observation, below).

### 4.2 The redone pair

Captures `r0543_7_t_wbtest1_bis.log` and `r0543_8_t_wbtest2bis.log` (copies in `tests/target/`, `dc4e3e96239f49e5...` and `80b4b1c0c3b7ff3c...`; originals `6c87cf4fcd21066e...` and `6a03f3ff097e8dcb...`), card files `~/Amiga_Floppy/card_r0543_1bis.adf` and `card_r0543_2bis.adf` (**the names differ from the run sheet's `..._1b`/`..._2b`: harmless**; the card files' bytes are not in the repository, only their sha256).

| reading | boot 7 | boot 8 |
|---|---|---|
| disk loaded (`storage: loaded`, sha256) | `a450c5719831c5ecd2904c34dd664109a3ccfb054ac0eef7e5ec28ca19f7f556` = `r0531_test.adf` (the right disk) | `e59b19eb1723f7853421ffb463f003e62ad7b5a536cb7d4183c72ef76d9b74b4` = the file boot 7 left |
| last status line | `t=255`: `gen=26`, `wt_commits=26`, `wt_sectors=26`, `wt_failures=0`, `wt_long_stops=0` | `t=65`: `gen=0`, `wt_commits=0` on every line |
| card file after the boot | `card_r0543_1bis.adf`, sha256 `e59b19eb1723f7853421ffb463f003e62ad7b5a536cb7d4183c72ef76d9b74b4` | `card_r0543_2bis.adf`, sha256 `e59b19eb1723f7853421ffb463f003e62ad7b5a536cb7d4183c72ef76d9b74b4` (unchanged) |
| walker (`adf_tools.py walk`, `r0543_walk1bis.out`, `r0543_walk2bis.out`) | `dirs=33 errors=0 unref=0 bmx=0` | the same |
| `FATAL` / `WARNING` | none | none |

- **Rule: `WRITE TEST: PASS`** (`tests/target/r0543_rule_wbis.out`, and the same on the copies, `..._copies.out`; the fresh clone read it identically). The script also prints, recorded and not judged, that card file 1's sha256 **equals R0531's first-boot file** (`e59b19eb1723f7853421ffb463f003e62ad7b5a536cb7d4183c72ef76d9b74b4`): the emulated write is deterministic, and this is the strong evidence the spec called it (equality, not merely a clean walk), now with the cores on (Denise on core 1 during the writes).
- Boot 8 loaded the written disk and Workbench reached the desktop (his report, "partito a t=65"); no further write happened (`gen=0`).
- **Observation, not a finding of this release:** boot 8's last status line is `t=65`, the sheet's stop was `t=60` (stopping a few seconds late is harmless; the rule needs `t >= 60`).

## 5. The optional boot

Only *Monkey Island* (`MonkIsla_orig.adf`, sha256 `6069fb51d462cc1adba4736596a4421797bbd1a4484062e58756dbf3611c8414` as the capture prints it) was run; *Bubble Bobble* (boot 9) was not. The capture `r0543_10_o_monkisla.log` (copy in `tests/target/`, `dbd9e724a66e7338...`; original `d52f72dddc3436da...`) holds **two cold boots** of the same image and disk, one after the other, each ending at about `t=155`-`160` s, so the file has two banners, two G6 lines and repeating `t` values. The substance: **no `FATAL` and no `WARNING`** anywhere in the file; `wk` rises (last `wk` (10,508,776, 2, 1)); `max_step_cck` 1,131 cck (5.0 lines). The optional reader printed `OPTIONAL BOOTS: NOT OK` on **structure only** (2 banners in one file, 2 G6 lines, 32 duplicate `t`), as it must for a file that is not one boot (`tests/target/r0543_rule_o.out`, `..._copies.out`). **Optional boots are never part of the tier** (D5, SPEC 8.4); no judgement follows.

## 6. The host validation (SPEC 10)

All on a fresh `git clone` of `r0543-gate3` at `f8e333df` (the commit before this one; it differs from this one by this section only) under `/home/francesco/projects/r0543-g4-scratch/` (deleted afterwards); Release build, `AMINDS_MACHINE_CORES` at its default OFF. The root build has no `AMINDS_SMP_CORES` option (it is the board image's, `src/hal/rpi4/CMakeLists.txt`), so the "option OFF" and "default" images are compared by `default_identity.sh` (below), not by two `verify` runs.

| check | result |
|---|---|
| host `verify` (Release, clean build, `cmake --build . -j4 --target verify`) | **green, exit 0**; 32,239 `[PASS]` lines; the only `[FAIL]` text in the log is on the 20 lines of mutants reporting the failure that kills them (e.g. `[KILLED] ... [FAIL] (4a) ...`); the runners inside it: `mutate_cores.sh` 28/28, `mutate_fw_hold.sh` 10/10, `mutate_observation_7c.sh` 8/8, `mutate_observation_7d.sh` 20/20, `mutate_bf.sh` 8/8 (5 declared equivalents), `mutate_k_instrument` 6/6, **R0543's `mutate_default_flip.sh` 76 mutants, 76 killed, 0 survived** |
| `tests/check_reference_frozen.sh` | `reference/ equals commit 8aa205e5 plus 2 correction(s) (R0530_level_latch.patch, R0531_last_sector.patch) (30 listed files)`; exit 0 |
| `tests/verify_repository.sh` | `=== RESULT: ALL CHECKS PASSED ===` |
| `default_identity.sh check-commit HEAD` (the commit above; `src/`, `include/`, `tools/`, `tests/`, `third_party/`, `reference/` identical to `f4a805f8`'s, the commit the F images were built from) | **19 PASS, 0 FAIL, `IDENTITY OK`**: the seven (`plain` 631,348, `hash` 911,968, `probe` 615,372, `off-plain` 609,028, `off-ks` 891,956, `k-bar` 939,148, `k-fault` 913,084 bytes) equal R0541's recorded baseline and are cmp-identical to the same configuration built from `main` `6c5b1c34`; `ks-default` (919,784 bytes, sha256 `88f46c8facfd891e...`) differs from the baseline `ks` and is cmp-identical to `-DAMINDS_SMP_CORES=ON` (here and from `main`'s `6c5b1c34`); `-DAMINDS_SMP_CORES=OFF` (913,140 bytes, sha256 `dee8ee0c86f85c87...`) equals the baseline `ks` and the base's own default `ks` |
| `docs/sources/verify_quotes.sh` and `verify_quotes_gate1.sh` (R0543's two) | both **ALL QUOTATIONS PRESENT (97 checks)** each; R0539's (two), R0540's (two), R0541's (two: 117 and 367), R0542's (three: 139, 306, 167) all present; R0534's, R0535's and R0536's fail with 1, 7 and 2 FAIL lines, **as they do at `main` `6c5b1c34`** (Gate 3 compared the lines; pre-existing, not touched) |
| `default_flip_rule.py --selftest` and its second reader's wrapper | 98 case(s), 0 failed, each |
| the Oracle with cores | section 3 |

The Oracle runs and the host `verify` were run one after the other (the Oracle first, on an otherwise idle host; no `exit 4`).

## 7. Rows closed or changed by this reading (ADR-0082 Register)

- **R-CORES-DEFAULT: CLOSED** (tier 1 plus his statement, both met; the flip ships; the merge to `main` is authorised by ADR-0082 D3).
- **R-CORES-ONVIEW: CLOSED** by row (7d) of `tests/check_component_observation.sh` (D10); its standing job passes to rows (7c) and (7d).
- **R-FQ-BOARD: stays re-homed, trigger-only, not closed, not fired.** `max_step_cck` 45,210 (199.2 lines) on *State of the Art* is below the first trigger (57,885 cck = 255 lines); no `FATAL ... wait=fq`; the shipped depth is unchanged.
- **R-MUT-RUNNERS-STALE: CLOSED** (S2 (b) restricted): the R0535, R0536 and R0539 runners revived (baselines pass; 64/64, 84/85 with the accepted M37 survivor, 94/94; one stale anchor each updated, annotated); R0537's retired by annotation (Gate 3, Release Document).
- **R-C-OUTPUT: stands, per ADR-0082 D8.** No board check compares image C's pixels or sound; what Francesco saw and heard is **his statement above** (smoother, audio never dropping, the tearing as before). A window-aware pixel hash or a board output check would be its trigger.
- **R-CORES-STALEDIR: stands.** The sitting's closing condition is met on the evidence (all nine images were built from fresh named directories by the committed build script and the two witnesses `R0542 cores: ON` / ` smp-cores=on` were read for every image, and the banners of the captures show them), but the hazard is permanent and runs both ways (rev 1.1 N3); the standing sentence ("cartella nuova con un nome nuovo; leggere i due segni") is in the run sheet and the build notes. Whether to close the row on the sitting's evidence is left to Francesco (carried, below).
- **R-FLIP-L1D: read and recorded** (section 1.2); the observation stands for whoever next reads the `pmu:` fields.
- **R-FLIP-DECL: answered and kept** (the third layer, Gate 3); **R-QUEUE-WAIT-READING, R-WORKER-DEADLINE, R-Q3-RETURN, R-CORES-RMW, R-SMP-MAPCOUPLE, R-CORES-INSTR, R-UART-RX-DAMAGE: unchanged** (no `FATAL`, no WARNING on any capture; the captures are all under 4.3 minutes, the monkisla boots 160 s each).
- **R-PROBE-FWREV: does not trigger** (V5, his statement).
- **R0510-B (the tearing):** pre-existing; recorded in his words; no row opened.
- **New observation (no row decided by the session):** the write-test reader answers FAIL where the disk loaded is the wrong one (it cannot tell); it does not read the `storage: loaded` sha256. Candidate hardening, if wanted: read the sha256 and print INVALID instead. Left to Francesco; no code changed at Gates 4-5.

## 8. What this sitting does not show

- The sitting measures the shipped image with the cores on against today's image, once per title; it does not compare pixels or sound (R-C-OUTPUT); the Oracle with cores (section 3) is the host's exactness check, not the board's. The board Oracle with cores on *Capricorn One* and *Workbench 1.3* is owed to the milestone's acceptance (R0544).
- The tearing (R0510-B) persists, as before; the flip neither causes nor cures it.
- Idle cores 2 and 3 are still idle (`wk` x/2/1); no GIC (G-GIC).
- The first optional boot (*Bubble Bobble*) was not run; the second is two boots of one file.
