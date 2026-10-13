# R0542 Gate 4: the reading of the board sittings (b) and (c)

Date 2026-10-13. Model in force: **Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`), as Gate 0's escalation decision and Francesco's "Q6 Opus" put Gates 4 and 5 on Sonnet (Gates 2 and 3 on Opus). No fallback observed. Worktree `/home/francesco/projects/aminds-r0542-gate3`, branch `r0542-gate3` (from `02dfa734`, which equals `r0542-a1`); nothing pushed, tagged or merged. Nothing was run on the board; the board is Francesco's alone. No ROM, ADF or firmware byte is in the tree or in the evidence (the ROM and the diskette were read in place by `board_compare.sh`).

The sittings were Francesco's: (c) on 2026-10-12 (authorised before (b) by "R0542: seduta c prima della b: sì."), the H boots of (b) on 2026-10-12, and the new W pair of (b) on 2026-10-13, all captured with picocom. His message after the W pair, verbatim: **"Completata la seconda seduta con il kernel W. Ho usato picom e sempre lo stersso firmware. I log sono nella solita directory"** (picocom is meant). After (c): **"Il fiemware è sempre lo stesso"** (sic). After the H boots: **"Firmware R0542 b: lo stesso"**. In the run sheets' terms: `start4.elf` of 2026-06-18, no `armstub*.bin`. These are his words as received; this Gate does not check the firmware (V5 stands; R-PROBE-FWREV does not trigger).

## Verdicts

| item | verdict |
|---|---|
| **SITTING (b)** (`cores_sitting_rule.py b`; second reader `cores_sitting_rule_b2.sh`) | **PASS**, both readers; H H W W; 12,610 `[BF]` lines compared, all equal to the host |
| **SITTING (c)** (`cores_sitting_rule.py c`; second reader `cores_sitting_rule_c2.sh`) | **PASS**, both readers; eight *Capricorn One* windows VALID, `T_P` 77,609 to 80,625 cycles, all at or below 96,450 |
| **R-GNG-TRIPWIRE** | **MET, CLOSED**; the milestone does not return to Francesco |
| **R-Q3-RETURN** | **did not fire**: no `FATAL`, no `WARNING`, no `[FAIL]` in any of the nine captures |
| rule re-run on the cleaned copies | same verdicts, same text (one byte-count difference, 3.4 below) |
| rule re-run by a second reader on a fresh clone | same verdicts (section 1.4) |

## 1. Validity of the readings

### 1.1 The captures and their copies

Originals in `/home/francesco/projects/Aminds/logs/` (read only). The tools were run on the ORIGINALS (D1 looks for picocom's header at the first byte of its input); the copies in this tree are the original minus CR and NUL, printable ASCII only (one stray byte, `0xFE`, in the cut tail of the first W boot, shown as `?`), with a three-line `#` provenance header (original name, size, sha256).

| boot | role, image | original (bytes, sha256) | copy in the tree (sha256) |
|---|---|---|---|
| (b) 1 | H, `r0542-bench-h`, id `63fee210f2e0...` | `r0542_1_h.log` (431,453; `b8a7b3e83f6e...a828e4`) | `tests/target/sitting_b1/01-h-sota.log` (made at attempt 1) |
| (b) 2 | H, same | `r0542_2_h.log` (433,209; `d4c1af089b9...f700537`) | `sitting_b1/02-h-sota.log` |
| (b) 3 | W, `r0542-bench-w`, `cores-fw=on cores-depth=32`, id `869a9fe7d276a8045440d16bb6d223edf08cd0dd` | `r0542_w2_1.log` (429,976; `836c181ddd2a28e44ce89276d7ee3d2c1c1d77d018293ce4a81398aad4e073a9`) | `tests/target/sitting_b2/w2_1-w-sota.log` (`659bc187ca88ddc9a05481820a17a421d23866e06cd1d0da6798c43b7d748d36`) |
| (b) 4 | W, same | `r0542_w2_2.log` (430,597; `a448131015719d98e07e7c489b2775fdb6583d9132738202650c1bf7f5620c0a`) | `sitting_b2/w2_2-w-sota.log` (`46596a0a278b73d6d3fdbceaae98d7e113d4564445d5f149dbc3ae3b481d044c`) |
| (c) 1 | K, `r0542-bench-k`, *Capricorn One* | `r0542_c1_k.log` (67,185; `6a7e4517b52f7f1acfd59d518f83ac3bb29156062d43d2d2c1c6c4414353c631`) | `tests/target/sitting_c/c1-k-capricorn.log` (`a093ac6a076df48741fe4d6fd4d815ddd3c73a77f5856e2489df20e715d6d9c9`) |
| (c) 2 | K, *Capricorn One* | `r0542_c2_k.log` (64,316; `74dd23fe75f1fc1f3ad2fe39dfd78d7a4b3dafefe1aa242ab2362f58140c52c4`) | `sitting_c/c2-k-capricorn.log` (`c6e1288f17fb54a96093622f1538d6ecd8fa1d61c5d3fced638d45450f7e7a10`) |
| (c) 3 | K, *State of the Art* | `r0542_c3_k.log` (58,540; `9aa82b70e325325525f7b5ae959e76a1a0795f1819d4406862fb2142e76fbc74`) | `sitting_c/c3-k-sota.log` (`d815b67f30d54c187c2e35a2e44c8818b1e4c2fb8bef00485019da4877a26be4`) |

The new W pair's images were built by the Gate 3 session from a clean clone of `869a9fe7` (`build_bench_images.sh 869a9fe7 ... --w2`; sha256 `20e95de417a44d2cfdc517ac2f11b954ccab9f19a67bb424ec74416c60f80eac`, 942,080 bytes); both captures' banners hold `cores-depth=32` and the identity `869a9fe7...`, so neither is "an old W image" (A1 D21.2). The H boots are from the `63fee210` images (the pair of attempt 1; A1 D22.6: two comparison tool sets, one per identity). The K images are `build-r0542-k-capricorn` and `build-r0542-k-sota` from `6a8142b3`. The H and W boots ran *State of the Art* (Spaceballs); (c) ran *Capricorn One* (Cydonia) twice and *State of the Art* once.

Every capture carries picocom's header and closing block (removed by D1, matched by exact text at the very start and end only) and a cut last line after the power-off (set aside by Francesco's ruling **"R0542 riga tagliata: a."**, 2026-10-12). Each of the four (b) boots ends with such a cut tail (36, 13, 49 and 8 bytes in `board_compare.sh`'s count; first characters in the outputs); the K captures end terminated.

### 1.2 The comparison and the grammar (sitting (b))

`tools/board_compare_exit.sh <capture> <ROM> <ADF>` (the `EXIT n` line is written by the tool), with `build-r0542-cmp` for the H boots and `build-r0542-w2-cmp` (identity `869a9fe7...`) for the W boots:

| boot | `PASS over n fields` | `BF:` lines equal / not compared | EXIT | grammar (`check_cores_log_grammar.sh`) |
|---|---|---|---|---|
| 1 (H) | **3,155** (host 3,157 fields) | 3,155 / 0 | 0 | PASS (kind=h, `[BF]` in order) |
| 2 (H) | **3,168** (host 3,170) | 3,168 / 1 | 0 | PASS |
| 3 (W) | **3,141** (host 3,143) | 3,141 / 1 | 0 | PASS (kind=w, 12 status lines, 3,142 `[BF]` lines in order) |
| 4 (W) | **3,146** (host 3,148) | 3,146 / 1 | 0 | PASS |

All four n are at least 3,000 (A-Q3 (c) / ADR-0080 D14). `[BH]` lines are identical over the common prefixes: boots 1-2 over 3,155; boots 3-4 against boots 1-2's (common prefixes 3,141 and 3,146). `[BF]` = 12,610 lines compared across the four boots, every one equal to the exporter's frame hash (`BF` all equal): the board's rows reach the same pixels as the host's.

### 1.3 Sitting (c): the windows

`cores_sitting_rule.py c` (ADR-0080 D14, ADR-0081 D14): all eight *Capricorn One* windows `t = 185, 190, 195, 200` of the two boots are VALID by the rule: `late == fields`, `throttled = 0x00000000` on every status line of the window, n at least 108 per class (P and S), cross-check 0.000000, and `T_P <= 96,450`. The grammar checker passes all three K captures (kind=k, 44 / 43 / 38 status lines, 133 `[CK]`/`[CH]` lines in order for boot 1; `[CH]` present). The K cell's `k1=ok` on every window of every boot.

### 1.4 The re-reading

1. **On the cleaned copies** (the copies with the `#` lines removed, then the tools run again: `board_compare_exit.sh` on the four (b) captures, the grammar checker on all seven, both rules and both second readers): the same verdicts, **SITTING (b): PASS** (both readers) and **SITTING (c): PASS** (both readers); outputs in `tests/target/sitting_b2/rerun_on_copies/` and `tests/target/sitting_c/rerun_on_copies/`. The only textual difference from the originals' outputs is one number, in the first W boot's cut-tail note: the python reader prints **51** bytes on the original and **49** on the copy; the cut tail is `[BH] 3141 3141 979994 312 0 cbf29ce484222325 0 0` plus the one stray byte `0xFE`, which the reader decoding the original counts as three (U+FFFD) and the copy holds as `?`. `board_compare.sh` prints 49 on both. It changes no verdict.
2. **On a fresh clone** of `r0542-gate3` at `1915e827` (the commit that holds the copies), under `/home/francesco/projects/r0542-g4-reader/` (outside every repository; deleted afterwards): the copies' `#` lines stripped, then `cores_sitting_rule.py b` and `_b2.sh` on the H copies of `sitting_b1/` and the W copies of `sitting_b2/` with `sitting_b2`'s comparison outputs, `cores_sitting_rule.py c` and `_c2.sh` on the three K copies, and `board_compare_exit.sh` on both W copies again with that clone's tools: **b: PASS, PASS; c: PASS, PASS**, byte-identical to the first re-run, and both W comparisons identical.

## 2. Sitting (b): the correctness sitting

### 2.1 The counters (the last status line's `cores:` block, cumulative)

| boot | kind | `fqw` | `ww` | `wws` | `mw` | `fqt` | `wwt` | `mwt` | `pend` | `stkhw` |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | H | 0 | 3,004 | 2,748 | 1,242 | 0 | 3,311,186 | 722,306 | 0 | 208 |
| 2 | H | 0 | 3,004 | 2,748 | 1,309 | 0 | 3,312,528 | 807,450 | 0 | 208 |
| 3 | W | **69,114** | 3,004 | **3,002** | 584,171 | 280,414,212 | 10,783,615 | 1,226,998,221 | 0 | 240 |
| 4 | W | **69,061** | 3,004 | **3,004** | 583,941 | 280,936,106 | 10,838,445 | 1,226,273,767 | 0 | 240 |

The W pair is **valid under A-Q3 (c)** (`fqw > 0` and `wws > 0` on both; the old W pair of attempt 1 was INVALID at `fqw` = 0). `fqt / fqw` (ticks of 1/54 us) = 4,057 (boot 3) and 4,068 (boot 4), about 75 us per full-queue wait; recorded, not judged. The hold's upper bound is 354 us (A1 D19). `pend` is 0 and the stack high-water marks are 208 / 240 bytes: no overflow.

### 2.2 What the pair shows (A1 D22)

- **The first full-queue waits ever run on the board:** about 69,000 per boot, **138,175 in the two W boots** (69,114 + 69,061), and **in every one the output is exactly the host's**: `PASS over n fields` and every `[BF]` equal (epsilon = 0 against the host), the `[BH]` stream identical to the H boots' (which never waited: `fqw` = 0).
- **No FATAL, no WARNING, no `[FAIL]` line** in any of the four captures. The prediction of A1 D22.2 (`fqw > 0` on the W pair with the hold and depth 32) was met.
- A1 Context 4 stands as written: the pair proves the wait's mechanism, its stop and its position on the board **at depth 32**, not at the shipped depth 256, which these titles never reach (R-FQ-BOARD, section 5).

### 2.3 Findings recorded, not judged (sitting (b))

- `fqw` = 0 on both H boots (R-QUEUE-WAIT-READING: the expected value, A1 Context 2); `ww` = 3,004 in all four boots against `wws` 2,748 (H) and 3,002 / 3,004 (W): `ww` counts every wrap-wait entry, `wws` those that really waited (R-FIELD-WRAP-WAIT).
- The H boots end with a `[BF]` line (boot 1) or a `[BH]` line (boot 2) cut at the power-off; the W boots with a `[BH]` line (boot 3 with one `0xFE` byte at its end; boot 4 eight bytes). All four are the case **"R0542 riga tagliata: a."** and are set aside, not compared.
- `tests/target/sitting_b1/cmp_02_h.out` (attempt 1) holds a stray fragment of a shell error message inside its cut-tail note (`head: errore leggendo ... first_reading_before_D1's`), an accident of the hand-made copy at attempt 1; the true output is `logs/r0542_cmpx_2_h.out` and is copied unchanged as `tests/target/sitting_b2/cmp_2_h.out`. The attempt-1 file is left as it was (evidence); nothing reads it.

## 3. Sitting (c): the tripwire

### 3.1 The eight *Capricorn One* windows

`T_P` is the parallel (cores) schedule's cycles per line, `T_S` the serial one (Denise on core 0, same image), both from the K image's in-image control; window mean over about 250 fields. Delta / 100 = 54,000 ticks = 1 ms.

| boot | `t` | `T_P` | n P / S | `late` / fields | throttled | `tmed` / `tp95` / `tmax` (P) | `T_S` | `T_P - T_S` | core 1 per replay (busy cycles) | window worst (ticks) |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 185 | **80,591.6** | 109 / 109 | 250 / 250 | 0 | 79,872 / 79,872 / 87,311 | 127,311.5 | -46,719.9 | 47,176 | 2,100 |
| 1 | 190 | **80,547.7** | 108 / 110 | 250 / 250 | 0 | 79,872 / 79,872 / 83,934 | 127,371.5 | -46,823.8 | 47,113 | 2,100 |
| 1 | 195 | **80,525.5** | 111 / 108 | 251 / 251 | 0 | 79,872 / 79,872 / 83,004 | 127,516.5 | -46,991.0 | 47,146 | 2,150 |
| 1 | 200 | **77,609.3** | 108 / 110 | 250 / 250 | 0 | 79,872 / 79,872 / 88,825 | 123,635.8 | -46,026.4 | 46,724 | 2,500 |
| 2 | 185 | **80,550.8** | 109 / 109 | 250 / 250 | 0 | 79,872 / 79,872 / 87,880 | 127,476.9 | -46,926.1 | 47,194 | 2,100 |
| 2 | 190 | **80,582.9** | 108 / 110 | 250 / 250 | 0 | 79,872 / 79,872 / 88,740 | 127,516.7 | -46,933.8 | 47,136 | 2,150 |
| 2 | 195 | **80,624.6** | 111 / 108 | 251 / 251 | 0 | 79,872 / 79,872 / 88,660 | 127,376.8 | -46,752.3 | 47,168 | 2,100 |
| 2 | 200 | **77,619.1** | 108 / 110 | 250 / 250 | 0 | 79,872 / 79,872 / 88,739 | 123,772.3 | -46,153.3 | 46,745 | 2,500 |

**The bar: `T <= 96,450` cycles with `throttled` = 0 on every status line of the window: MET in all eight windows**, with at least 15,800 cycles of margin (the highest window is 80,624.6). The prediction written beforehand (`docs/gate0_research.md`, ADR-0081: 76-81 k plus 1-3 k; "above about 90 k is the first sign of a cost the model did not hold") was met: no window is near 90,000 (R-CORES-INSTR and R-CORES-NOLTO do not trigger). The pooled `[CH]` histogram's p95 of the 200 P class (n = 436, rank 415) falls in the bin [79,872, 80,896) on both boots: below the bar, no finding.

The in-image control reads `T_S` = 123,636 to 127,517 (R0537's S: 125,938; the differences are +1,300 to +1,580 on six windows and -2,166 / -2,302 on the two `t=200` windows): **moving Denise's replay to core 1 saves core 0 about 37 % of its line** (80.6 k against 127.3 k). `T_P'` (the control's prediction from the serial histogram) is 78,977 to 79,722; `T_P` agrees within 1,000 to 1,600 cycles on the first six windows and is 1,400 below it at `t=200`.

### 3.2 The core-1 instrument (R-K-WORST-REPLAY, R-LPROF-BESIDE, R-BAR-WRITESIDE, R-PMU-CORE1)

| boot | worst replay since boot | = ms | margin Delta / worst |
|---|---|---|---|
| 1, *Capricorn One* | 2,867 ticks | **0.053 ms** | 1,883.5 |
| 2, *Capricorn One* | 2,819 ticks | **0.052 ms** | 1,915.6 |
| 3, *State of the Art* | 4,137 ticks | **0.077 ms** | 1,305.3 |

A replay of 1 ms would be 54,000 ticks: the worst replay on the board is **at least 1,300 times below Delta / 100**. Core 1's per-replay figures on *Capricorn One*: 46,724 to 47,194 busy cycles (1,682 to 1,699 ticks, about 31 us), six events per replay recorded (`events 31.9-32.4 / 18.8-19.0 / 149.4-153.6 / 27.2-29.8 / 18.5-20.0 / 314.5-330.9`), `l1d` per line 153.8 to 158.3 on P against 199.7 to 206.4 on S; `lag` 0/0, `fq` 0/0 (no full-queue wait, `fqw` = 0), the wrap wait `ww` 108-111 counted per window with 2,224 to 4,035 ticks, the merge wait `mw` 0 per window (182 / 174 in the `t=200` windows, 19,047 / 19,295 ticks) and the wake counter `wk` 66,873 to 69,264 per window. **Core 1's PMU works**: the probe reads `k1=ok` and `pm=0x7FFF0F3F` on every window of the three boots (no `void` probe, no fault at the first record).

### 3.3 The *State of the Art* boot (boot 3)

Recorded, not judged (ADR-0081 D14): 37 windows from `t=5` to `t=185`, `throttled` 0 on every one. Eight of the 37 windows (`t=55, 80, 85, 90, 100, 105, 110, 115`) would pass the rule's validity clause (`late == fields`); `T_P` ranges 67,250 to 95,272 with the bulk near 70,000, `T_S` 96,799 to 124,686. The opening windows (`t` 5 to 50, loading) are the highest: `T_P` 95,272 at `t=5`, a window the rule marks invalid, and the bar is not applied to this title. The last window (`t=185`) reads `T_P` 70,401.8 against `T_S` 121,650.0. Worst replay 4,137 ticks (0.077 ms) at `t=85-90`. The run sheet put *Workbench 1.3* outside this sitting and the bar on *Capricorn One* alone; none of this changes a verdict.

### 3.4 Observation: two boots ran past `t=205`

The run sheet said "never beyond `t=205`". Boot 1 ran to `t=220` and boot 2 to `t=210` (the last status lines); the rule prints "runs past `t=205` (R-UART-RX-DAMAGE: no stop time above 205 s)". **Both captures are intact** (the grammar passes; every window valid; no NUL, no lost line) at 220 s and 210 s. Recorded as an observation against R-UART-RX-DAMAGE (OPEN since 2026-10-08, damage seen at about 3.5-4 minutes of capture on `r0532-hash`): an intact capture to 220 s of a K image is one more data point, not a closure.

## 4. What was not judged, by design

- The State of the Art K windows (3.3) and every `ww`, `wws`, `mw`, `fqt`, `wwt`, `mwt` figure are recorded, not judged.
- Nothing in this Gate asserts the firmware: it is Francesco's statement (three times, verbatim above).
- The speed of the cores schedule against the Frozen Reference (the milestone's closing sitting) is not this release's; `T_P` and `T_S` here are the K image's own control.

## 5. The register: what this Gate reads, closes and leaves

Rows are in `COMPONENTS_ON_CORES_MILESTONE_STATE.md`; the Release Document's Gate 5 section lists the same. "Closed" means the closing condition its row states is met by the evidence above.

| row | disposition | evidence |
|---|---|---|
| **R-GNG-TRIPWIRE** | **CLOSED, MET** | eight windows valid, `T_P` 77,609-80,625 at or below 96,450, `throttled` 0, the in-image control present (sections 3.1); distribution over fields: median 79,872, p95 the bin [79,872, 80,896), worst field 83,004-88,825 (`tmax`); the write side (R-BAR-WRITESIDE) and the beside core's cost (R-LPROF-BESIDE) recorded (3.2) |
| **R-K-WORST-REPLAY** (ADR-0080 D10.3; Amends row 16, A-Q1 (xli)) | **CLOSED** | ADR-0079 D2.6 (f) item (7) for the board: the worst replay is 0.052 / 0.053 ms on *Capricorn One* and 0.077 ms on *State of the Art*, far below 1 ms; Delta needs no change (margin 1,305 to 1,916) |
| **R-BOARD-PIXELS** | **CLOSED** | `[BF]` equal to the exporter's on 12,610 lines of the four (b) boots (ADR-0081 D8.5) |
| **R-PMU-CORE1** | **CLOSED** | `k1=ok`, `pm=0x7FFF0F3F`, `snap=ok` on every window of all three K boots |
| **R-FW-VALIDITY** | **CLOSED** | the new W pair read VALID under A-Q3 (c): `fqw` 69,114 / 69,061 and `wws` 3,002 / 3,004; the trigger fired on 2026-10-12 and the pair that answers it is now read |
| **R-LPROF-BESIDE** | **CLOSED** | D11's substitution read at sitting (c): core 1's six events per replay and busy ticks and cycles, core 0's `l1d`, `lag`, the wait counters and the wake counter (3.2) |
| **R-BAR-WRITESIDE** | **CLOSED** | read by core 1's six events per replay and core 0's `l1d` (P 153.8-158.3 against S 199.7-206.4 per line); the write pressure is in `T_P` |
| **R-LPROF-COLD** | **CLOSED (answered)** | the tripwire is its guard: core 1's per-replay cost on the A72 is 46.7-47.2 k cycles busy (3.2) and `T_P` still meets the bar |
| **R-FQ-BOARD** (A1.D18.4) | **STANDS, OPEN** | **proved at depth 32** (138,175 full-queue waits, epsilon = 0); the shipped depth 256 is not reached by these titles. Its trigger remains: the default flip (R-CORES-DEFAULT), a title or harness with a step of 256 lines or more, or any change of the shipped depth. Closure route: an input with a step of at least 255 lines on the board |
| **R-FW-HOLD** (A1.D19.5) | **STANDS** (trigger not fired) | no `FATAL` in the W boots; the hold's wait/hold attribution question never arose |
| **R-W-STEPS** (A1 Context 3) | **STANDS; the census is recorded** | the W pair sat against *State of the Art*'s first 3,100 fields (3,141 and 3,146 fields compared); no other title |
| **R-QUEUE-WAIT-READING** | **STANDS** | `fqw` = 0 on the two H boots and the three K boots (depth 256); W's induced waits at depth 32 do not fire it (A1.D22.4) |
| **R-FIELD-WRAP-WAIT** | **STANDS** | `ww` and `wws` read at both sittings (2.1; K: `ww` 5,507 / 5,257 / 4,633 with `wws` 3,892 / 3,691 / 4,326 at the last status line) |
| **R-WORKER-DEADLINE**, **R-Q3-RETURN** | **UNTOUCHED** | no `FATAL` on a legal program in any of nine captures, no `[R0542 KS] [FAIL]`: the stop did not fire |
| **R-CORES-INSTR**, **R-CORES-NOLTO** | **STAND** (trigger `T_P` near 90,000 not reached) | the highest window `T_P` is 80,625 |
| **R-BF-WINDOW**, **R-CORES-DESC**, **R-CORES-RMW**, **R-HOST-WAKE-MASKED**, **R-CORES-ONVIEW** | **STAND** | triggers not reached; the board ran the wake (about 138,000 waits and the K boots' `wk` counts) without a hang |
| **R-HOST-ASM** | **STANDS** | this Gate's host is `aarch64` (Linux 6.12, arm64): the real assembly worker ran in `verify` here |
| **R-CORES-DEFAULT** | **STANDS; Francesco's** | both sittings pass; the flip is a separate act of his, never the session's |
| **R-UART-RX-DAMAGE** | **OPEN; one observation added** | 3.4 |

## 6. Host checks (this Gate)

Run in `/home/francesco/projects/r0542-g4-scratch/` (a clean clone of `r0542-gate3` at `1915e827`, Release, 4 vCPUs; the clone is deleted afterwards) and in the worktree. Evidence-only commits since `02dfa734`: this Gate adds no `src/`, `include/`, `tests/` (script) or `tools/` change.

- **Host `verify`, the option OFF, on a clean build** (clean clone of `1915e827`, Release, 4 vCPUs): **32,112 lines carrying `[PASS]`, exit 0** (build exit 0). The 20 lines carrying `[FAIL]` and the 2 `[SKIP]` are the same as A1's Gate 3 recorded (kill reports of the mutation runners and the base's `[info]` line; none is a failed check): the counts equal A1's Gate 3 on `869a9fe7` and `24c5c365` exactly. The failure at `R0526 Denise unit` seen once at attempt 1 (recorded there as an environmental finding) did **not** recur. `1915e827` differs from the freeze commit only in documents.
- `docs/sources/verify_quotes.sh` ALL QUOTATIONS PRESENT (139 checks), `verify_quotes_gate1.sh` (306), `verify_quotes_a1.sh` (167); `tests/check_reference_frozen.sh` passes (`reference/` equals `8aa205e5` plus 2 corrections); `tests/verify_repository.sh` ALL CHECKS PASSED (re-run on the final tree: see the freeze commit message).
- Not re-run by this Gate (Gate 3's, unchanged since: no source change): the `cmp` of the eight default images against R0541's baseline, W9 / structure checks on the images, `mutate_*` runners.

## 7. Unresolved, for Francesco

1. **The merge of `r0542-gate3` to `main`** (ADR-0081 D15: the hash lift merges only after (b) reads equal, which it now does; the timing of the merge and the K code's merge are his). **Decided 2026-10-13, verbatim: "R0542: unisci a main al congelamento e accendi i core di default".** R0542 merges to `main` at its freeze on Francesco's decision of 2026-10-13 (the merge is performed by the orchestrating session after the freeze commit, not by this Gate).
2. **R-CORES-DEFAULT**: the second half of his words, "accendi i core di default", is **received and recorded, not executed in R0542**. Turning `AMINDS_SMP_CORES` on by default changes the shipped image, which under precedent (R0539 was the SMP default flip, with its own Gate 0, ADR and board benchmark) is its own release: **R0543, the cores default flip**, which he confirmed the same day, verbatim "R0543: sì, accensione come release separata." (modelled on R0539: Gate 0, a short sitting with the shipped cores image C on the three titles including *Workbench 1.3*, a before/after measure; it must address R-FQ-BOARD's and R-CORES-ONVIEW's triggers). R0542 ships with the option OFF by default (the eight default images byte-identical). Open points the flip meets (to be put to him): the shipped cores image (C) has never been booted on the board (the sittings booted H, W and K); *Workbench 1.3* has not run with cores on the board; and the flip fires R-FQ-BOARD's and R-CORES-ONVIEW's triggers.
3. The observation of 3.4 (two K boots past `t=205`) is recorded, not judged.
4. The attempt-1 file `sitting_b1/cmp_02_h.out` carries an accidental fragment (2.3); left as evidence.
