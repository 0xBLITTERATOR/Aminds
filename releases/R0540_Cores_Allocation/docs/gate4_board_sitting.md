# R0540 - Gate 4: the Reference baseline sitting and its reading (sitting 2026-10-11, reading 2026-10-11)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`). Gates 4 and 5 stay on Sonnet under Gate 0's escalation decision (Gates 2 and 3 on Opus, nothing else) and Francesco's Q11 "Opus", which named Gates 2-3 only. No escalation and no fallback was observed. Gate 4 is the reading of the board sitting; its authority is ADR-0079 D7 (RATIFIED 2026-10-11, "A-Q2: (i); A-Q3: (a); A-Q1: sì a tutti i gruppi, 256; Manifest: (a).") and `specs/reference_baseline.md` (sections 1, 4 and 5). The sitting was Francesco's alone (`NEXT_BENCH_SITTING.md`, section 0000000000000000). His report, verbatim: *"i log sono in logs/ , test eseguito come previsto."* The session ran nothing on the board and did not commit, push, tag or merge.

## Verdict

**VALID: the six captures are read, and the tables below are the Reference baseline's numbers.** V1, V2, V3, V4 and V6 hold; V5 (the firmware) is printed as Francesco's words and is not confirmed (section 5). *(Confirmed afterwards, 2026-10-11: "Firmware R0540: lo stesso"; section 5.)* There is no `WARNING` and no `FATAL` in any capture. **Nothing is judged** (ADR-0079 D7.4, Q6, Q7 (a)): there is no pass bar; these are the milestone's denominators. The numbers are computed by `tests/host/reference_sitting_rule.py` (`--selftest` 62 cases, 0 failed), not by hand; its output on the six committed copies is `tests/target/sitting_rule.out`.

## 1. The captures

| boot | arm, title | image (`kernel8.img`; `tests/target/bench_images.txt`) | original | committed copy (sha256) |
|---|---|---|---|---|
| 1 | R, *State of the Art* | `r0540-bench-r`, 874,380 B, `a77e9aac219fdc2c26f7cb58830fb326850e5a38909f2880d630e5064cee15e5` | `logs/r0540_1_r_sota.log`, 26,159 B, sha256 `ba9ba4cec4087c74f2538afb4292c2bb2a47c0c85c6a66cc7c49fc58cc040b79`; 97 CRs, 1 NUL | `tests/target/01-r-sota.log` `170712790d4a72178c67ccc57804c18e0dba79ad32a535b3dbe35964355dcc35` |
| 2 | F, *State of the Art* | `r0540-bench-f`, 913,188 B, `72519426127d9f6c19366bb0cc490c6ac29be3bbd0a6ff3e873f8fcf3da96c36` | `logs/r0540_2_r_sota.log` (**naming slip**, below), 32,841 B, `83ade992dff21156602378685f369425859e9d35294dfdcc6b5f3405fd56eb5a`; 98 CRs, 1 NUL | `tests/target/02-f-sota.log` `de2a6c2fbc2c34fb7feb4216e8cbe08e7902d781b5aa9f07ba7e05b7f464bc4d` |
| 3 | F, *Capricorn One* | `r0540-bench-f`, 913,180 B, `8642d3808d77d8259fbdcd0dc31b9e658f543fc279c4f67da5c06b4890958232` | `logs/r0540_3_f_capricorn.log`, 35,601 B, `bcbe25c6de6f3bfe17f1c262d0677d61da5bc8c714ef65765857dcd204a92cfa`; 95 CRs, 1 NUL | `tests/target/03-f-capricorn.log` `1cace885253ce05eabf3ceec3eb94743cbbbee231c865f077ef34f3f28ef78da` |
| 4 | R, *Capricorn One* | `r0540-bench-r`, 874,372 B, `5ea17ddf8719d4afd3ec3440827b83a686e0a10b03e1ae9853cdcf0cb72cd9e8` | `logs/r0540_4_r_capricorn.log`, 34,013 B, `1e34d5177b87b28da77e13d234f78e147766833f7cd531f0e57b7c963010bdfe`; 104 CRs, 2 NULs | `tests/target/04-r-capricorn.log` `35e47351d6ec1a40a359439d39e038c0e147f72e3a0e6aef56eaf4fc88b088b1` |
| 5 | R, *Workbench 1.3* (`Wb13_1.adf`) | `r0540-bench-r`, 874,340 B, `6c8f836ac79f53287dd560d58a274328d6509bb4698adc905f6c435553171a65` | `logs/r0540_5_r_wb13.log`, 27,520 B, `7e8510a7f7dae3f1cf8c0819890f124bf2a2be68ba1920275c01bde5c4edcd66`; 92 CRs, 1 NUL | `tests/target/05-r-wb13.log` `942ffc69ed2ac6ecdb6c65c3d58ae4a93de6d0b6bd9ceca35ee56e916a4aade8` |
| 6 | F, *Workbench 1.3* (`Wb13_1.adf`) | `r0540-bench-f`, 913,140 B, `f98c3837c6b72dde59eeba483d3de93e76bffe064a926085379bdd72ad681a10` | `logs/r0540_6_f_wb13.log`, 48,958 B, `bf1d36720fef43c7e73fbc1c9cbdda4491017c28cd6835d10790e298954767c5`; 112 CRs, 2 NULs | `tests/target/06-f-wb13.log` `abbb13e1b25b176cb3c330dd4dd947ae713530fb7650c46a628afbbac8fd5ff5` |

- **What the copies are.** Each copy is the original with the carriage returns and the NUL bytes removed and a `#` provenance header added, in the form of R0539's copies (original name and sha256, line, CR and NUL counts, NUL byte offsets, image, source, the sitting, Francesco's words). Nothing else changed: the picocom header and the power-on noise are kept. A byte check found only printable ASCII, tab and line feed in the six copies. **They are console text only: no ROM, ADF or firmware content bytes** (the captures print the ADF's name, size and sha256, as at every earlier sitting). The images are the third of the three byte-identical recipe runs (`logs/r0540_bench_images_run3.txt`, built 2026-10-11T01:41:10Z); R = `40be259d` plus `R0530_level_latch.patch` and `R0531_last_sector.patch` (identity proof `IDENTITY: PASS`, `tests/target/reference_identity.out`), F = `90ec97ed` (`main`). As at R0539, the session cannot re-hash what Francesco copied to the card; the banner of each capture names the image and its configuration.
- **The naming slip.** Capture 2 was saved as `logs/r0540_2_r_sota.log`; the run sheet named it `r0540_2_f_sota.log`. **Its banner reads `r0540-bench-f ... smp=on`**, and it carries the F boot's `[SMP] ... core0-fp=ok` line, so it is boot 2, arm F, *State of the Art*, as the run sheet required. The reading is decided by the banner (the rule script takes its roles from the banner, not from the file name); the slip changes nothing. The original is neither renamed nor modified; its file name is kept in the copy's provenance header and here.
- **Banners.** `r0540-bench-r` (boots 1, 4, 5) and `r0540-bench-f` (boots 2, 3, 6), each with `layout=default kickstart=yes music=on stages=off` and the title named in the run sheet; the F banners add `smp=on`. Boot 1: `disk=State of the Art (Spaceballs).adf`; boot 4 `Capricorn One (Cydonia).adf`; boot 5 and 6 `Wb13_1.adf`.
- **The F and R boot lines.** The F boots print, between `[BOOT] 4` and `[BOOT] 5`, exactly one `[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=...` line (`5/5/5`, `5/6/5`, `5/5/5`). **The R boots print no `[SMP]` line, no `pmu:` field and no `smp=`**, as the Reference has none of them (V3).
- **Storage.** `[R0463] storage: 3 entries in /aminds/disks` in all six (the ADF, its macOS `._` sidecar, the `parcheggio` folder); each capture loaded the title its banner names, with the same ADF sha256 in both arms of a title (V6: *State of the Art* `6eb968f6...`, *Capricorn One* `47d891f1...`, `Wb13_1.adf` `921ccb7e...`).
- **Byte faults and health.** `uart_rx_overruns=0` and `throttled=0x00000000` on every status line of every capture. No `WARNING`, no `FATAL`.
- **Length against the sheet.** The captures end after the stop times (the status lines run to t=185, 185, 210, 260, 205 and 300 s); the rule reads only `30 <= t <= stop` (180, 180, 205, 205, 200, 200), so the extra windows are ignored. Every capture ends after a complete status line. The windows read: 31, 31, 36, 36, 35, 35.
- **Temperature.** `temp_mC` ranged over 27.7-45.2 degC (boot 1), 30.6-46.7 (boot 2), 34.0-48.7 (boot 3), 34.0-49.1 (boot 4), 31.6-47.7 (boot 5) and 36.5-51.6 (boot 6), whole captures; `throttled` was 0 throughout.

## 2. The checks on the copies

| check | result |
|---|---|
| `python3 -I -B tests/host/reference_sitting_rule.py --identity-proof tests/target/reference_identity.out --firmware-note "test eseguito come previsto." <the six copies in boot order>` | exit 0; output **byte-identical** to the session's run on the six originals (`logs/r0540_sitting_rule.out`, which is `tests/target/sitting_rule.out`); `diff` empty. The `# ` provenance header is skipped by the rule (reading (f) of the Gate 3 list) |
| `reference_sitting_rule.py --selftest` | 62 case(s), 0 failed |
| `bash tests/host/check_reference_grammar.sh` on each copy (and on each original) | all rejected = 0: `checked=31 arm=R stop=180` (boot 1), `31 arm=F stop=180` (boot 2), `36 arm=F stop=205` (boot 3), `36 arm=R stop=205` (boot 4), `35 arm=R stop=200` (boot 5), `35 arm=F stop=200` (boot 6); identical on the originals |
| second reader (fresh `git clone` of the local repository at `2e7c81d2`, under `/home/francesco/projects/r0540-g4-reader/`, outside the work tree; the six copies overlaid because nothing is committed yet; the rule, the grammar checker and `reference_identity.out` are the clone's committed files) | the same rule output (`diff` against `logs/r0540_sitting_rule.out` empty), `--selftest` 62/0, grammar checker `rejected=0` on all six. The clone was deleted afterwards. **Stated limit:** the six copies came from the working tree, not from a commit; their sha256 are in section 1, and Francesco's commit makes the repeat possible from a pure clone |

## 3. The rule's reading (spec section 4)

Validity (D7, spec 4.3): **V1 holds** (grammar), **V2 holds** (the arms' banners and fields as the recipe says), **V3 holds** (no R capture has an `[SMP]` line, `pmu:` or `smp=`), **V4 holds** (`throttled=0x00000000` throughout), **V6 holds** (equal `disk=` within each title; the identity proof `IDENTITY: PASS named=8aa205e5 hal=40be259d patches=f2baed22,aa855b40 machine_files=11 include_files=17 manifest=ok`). **V5**: see section 5. A window is **exact** for an arm if `late == fields` (the machine was behind real time throughout; `ratio` is its capacity) and **paced** otherwise (`ratio` is a lower bound). The speedup `ratio_F / ratio_R` is printed only where both arms are exact; where R is paced the rule prints "R paced: no speedup", and the Roadmap's "speedup against the Frozen Reference" is read that way (A-Q3 (a)).

### 3.1 *State of the Art* (boots 1 and 2; stop t=180 s)

Valid windows R=31, F=31, common 31. **Exact: R 3 (t=90, 100, 105), F 31; both exact 3; floor (R exact, F paced) 0.**

| | R (the Reference) | F (today's image) |
|---|---|---|
| `ratio` median (min-max), 31 windows | **100** (99-101) | **82** (80-103) |
| exact windows | 3 | 31 |
| `T` in the exact windows (`100 x 96,450 / ratio`) | 95,495 / 97,424 / 96,450 (t=90 / 100 / 105) | 120,563 at all three |
| speedup `ratio_F / ratio_R` where both are exact | **0.792, 0.808, 0.800 (t=90, 100, 105); median 0.800** | |

R is paced in the other 28 windows (`late` below `fields`, 0 to 251 of ~250), so those windows give "R paced: no speedup". The five lowest `ratio_R` windows are t=85 (99), t=100 (99), t=30, t=35, t=40 (100 each). F's `ratio` reads 80-89 in most windows from t=50 on and 99-103 in t=40-45, 60 and 95 (the window table is in `sitting_rule.out`).

### 3.2 *Capricorn One* (boots 3 and 4; stop t=205 s)

Valid windows R=36, F=36, common 36. **Exact: R 5 (t=185, 190, 195, 200, 205), F 14; both exact 5; floor 0.**

| | R | F |
|---|---|---|
| `ratio` median (min-max), 36 windows | **100** (95-114) | **100** (76-128) |
| the heavy phase t=185, 190, 195, 200, 205 | 95, 95, 95, 98, 114 | 76, 76, 76, 78, 90 |
| **mean `ratio` over t=185-200** (the tripwire's phase; 4 windows) | **95.75** | **76.50** |
| `T` in those windows | 101,526 (t=185-195), 98,418 (t=200), 84,605 (t=205) | 126,908 (t=185-195), 123,654 (t=200), 107,167 (t=205) |
| speedup where both are exact | **0.800, 0.800, 0.800, 0.796, 0.789 (t=185-205); median 0.800** | |

Outside the heavy phase both arms are mostly paced at 100 (t=55-100 and 130-175), and in t=30-50 and 110-125 R is paced while F is exact, so those windows give no speedup. The five lowest `ratio_R` windows are t=185, 190, 195 (95), t=200 (98), t=180 (99).

### 3.3 *Workbench 1.3* (boots 5 and 6; stop t=200 s)

Valid windows R=35, F=35, common 35. **Exact: R 0, F 35; both exact 0.**

| | R | F |
|---|---|---|
| `ratio` median (min-max), 35 windows | **100** (100-100) | **93** (89-94) |
| `T` in the exact windows (F) | - (R paced throughout) | 102,606-108,371 |
| speedup | **no figure: R is paced in every common window** | |

R holds `ratio` 100 in every window with `late` almost always 0 (the machine is ahead of real time), so its `ratio` understates its capacity and the rule prints "R paced: no speedup" for all 35; F is behind real time in all 35 (`late == fields`), with `ratio` 89-94. Both arms reach the same Workbench state in the status-line registers (`pc=$00FC0F94`, `bplcon0=$A302`, `color00=$005A` from t=15 s); that Workbench's desktop appeared on the screen is Francesco's report, "test eseguito come previsto", not a thing a capture shows.

### 3.4 The F figures recorded beside (not judged)

F's `cpf / ipf / bpf / lpf` (cycles, instructions, branch mispredictions, L1D refills per field) are printed per window in `sitting_rule.out`. **R-FLIP-L1D (D10): the `l1d` (event 0x03) of F read here, recorded, no mechanism claimed.** `lpf` over the windows: *State of the Art* 37,702-46,061 (median 42,699); *Capricorn One* 17,485-59,519 (median 49,946); *Workbench 1.3* 37,688-43,676 (median 38,009). The R image has no `pmu:` field (V3), so this sitting has no R-against-F `l1d` comparison to make; the row stays with its trigger for R0541's sittings.

## 4. The two rows this reading closes, and the finding

### 4.1 R-GNG-REFSTALE: closed

The row held that the Frozen Reference's board line was the stale `ratio` 95 (R0499-OQ1), context only (it came from `r0472-ref`, which is not the Reference after R0517). **The Reference's heavy phase on *Capricorn One* now reads, measured on the Reference itself (`40be259d` plus the two corrections, identity-proved equal to `reference/`): `ratio` 95, 95, 95, 98 in t=185-200, mean 95.75, minimum 95 at t=185-195.** It happens to match the stale 95; the difference is that it is now a measurement of the named Reference's machine on the board, by the recipe and the rule of ADR-0079 D7, with the exact-or-paced reading, and not the context figure of another image. The other two titles' Reference figures are in section 3. Closed at this Gate 4 as ADR-0079 D10 says.

### 4.2 R-REF-LINE: closed

The row held that the Reference image's status-line fields were read from `40be259d`'s source and the image's bytes, not observed on a capture. **They are observed.** The three R captures hold 102 status lines in `30 <= t <= stop` (31, 36, 35), and `check_reference_grammar.sh`, which matches the line whole, field by field, in order, with each field's value pattern, **accepts all 102 and rejects none** (`checked=31/36/35 rejected=0 arm=R`). The R line, as captured (t=185 s of boot 1): `... ratio=100 max_step_cck=... dsk=... chng=0 gen=0 fifo_empty_drains=0 max_drain_gap_us=... vs: off aw: fields=250 fill_min=... rs_step=...  lead_min_us=... late=27 kbd_present=false ... tx_max_fill=... throttled=0x00000000 temp_mC=...`: the keys the recipe expected (`ratio`, the `vs:` token in its `off` form, the `aw:` block with `fields=` and `late=`, the writer-thread and keyboard counters, `throttled`, `temp_mC`), with none of the F-only keys (` pmu:`, ` pmu=void`, ` ipc_x100=`, `/3 wk=`, ` in_refused=`, ` pres_inline=`, ` pres_peak=`; V3). Two things the captures did not exercise, stated: the optional `vs:` sub-keys (`period_us=`, `flips=`, ...), because ALIGN is off and the line prints ` vs: off`; and the `health=query-failed` alternative. The exact-or-paced predicate `late == fields` therefore reads the `late=` of the `aw:` block, which is what the recipe took it to be.

### 4.3 The finding Francesco must see

**Today's shipped machine runs at about 0.80 of the Reference's speed, on the board, where both are exact.** On *State of the Art* the median speedup `ratio_F / ratio_R` is **0.800** over the 3 windows where both arms are exact (0.792-0.808); on *Capricorn One* it is **0.800** over the 5 windows where both are exact (0.789-0.800), and in the heavy phase t=185-200 the mean `ratio` is **R 95.75 against F 76.50**. On *Workbench 1.3* the rule gives no speedup figure (R is paced), and the table shows F at 89-94 against R's 100, the same direction without a figure. The ADR-0079 D7 baseline judges nothing, so this is not a failure of this release; it is the denominator the milestone was asked to measure, and it is that the shipped machine, one core running the line-granular processes serially, is behind the Reference on the board (not ahead of it) before any component is placed on a core.

What the numbers relate to, without a new claim (every figure below is either printed above or a division of printed figures):

- **The tripwire's bar is absolute and is the real-time bar.** ADR-0077 D4 and ADR-0079 D5.4 test class P's `T <= 96,450` on *Capricorn One* in t=185-200, and `T = 100 x 96,450 / ratio`, so 96,450 is `ratio` 100. The Reference itself reads `ratio` 95.75 there (`T` about 101,526 in t=185-195), so **the bar is stricter than the Reference's own heavy-phase speed**: a machine that meets it runs the heavy phase faster than the Reference did on this card, by 100 / 95.75 = 1.044 (computed). D7 sets no speedup bar, and this is not one.
- **Today's `T` there is 126,908** (F, t=185-195, from `ratio` 76; an integer `ratio` carries about 0.65 % of rounding). That is within 0.8 % of the 125.7-125.9 k that ADR-0079 D5.5 gives for R0537's `S` (a different image; the check D5.5 requires of R0541's K image is the 6.3 % layout band, 7,934 cycles, and 126,908 is inside it). To meet the bar, `T` must fall by at least 126,908 - 96,450 = 30,458 cycles a line (24 %).
- **What ADR-0077/0079 predict for R0541** (Denise's replay on core 1, ADR-0080): D5.8 declares `T_P` = 81,308 (76,059 if presentation and Paula's output cost nothing on core 0) plus 1-3 k of row return, margin 15,142 cycles (18.6 %), a reading above about 90 k as the first sign of a cost the model did not hold, and above 96,450 as the stop. That prediction removes about 44.6 k of the 125.9 k (35 %; R0537 measured Denise at 36-44 % of the board's line); the bar needs 30.5 k. If the prediction holds, the shipped machine would pass the bar and the Reference's heavy-phase speed together.
- **What this reading does not show:** that the prediction holds (it is R0541's tripwire sitting, Francesco's alone, D11 (c)); why F is 20 % behind (no mechanism is claimed; the line-granular processes on one core against the Reference's colour-clock loop is a description, not a measurement); and that the gap is outside the layout lottery's reach in any statistical sense: **R and F are two images, one build per arm per title, so each `ratio` and each speedup carries R0460's 6.3 % layout variation, and it is not cancelled here** (D7.5; the rule's last line says so). The gap is about three times that band; the rule does not judge it.

## 5. What this sitting does not show

- **V5, the firmware (open question for Francesco).** The firmware inputs (`start4.elf` of 2026-06-18, no `armstub*.bin`) are in no capture. Francesco's words, as received, were *"i log sono in logs/ , test eseguito come previsto."* and did not state the firmware. The rule printed them as the firmware note ("start4.elf and no armstub*.bin, stated by Francesco: "test eseguito come previsto." (printed, not checkable here)"); **this document does not read them as a confirmation.** Handled as R0539's V5 was: the reading assumes the card is as at the last sittings (the run sheet said so), the assumption rests on his saying nothing to the contrary, and the question is asked of him in `NEXT_BENCH_SITTING.md` (one line). If he changed the firmware, V5 asks him to say so; R-PROBE-FWREV does not trigger on his silence. **[Annotated 2026-10-11: Francesco confirmed the firmware, verbatim "Firmware R0540: lo stesso" (`start4.elf` of 2026-06-18, no `armstub*.bin`). V5 holds; R-PROBE-FWREV does not trigger.]**
- **The Reference's image and audio.** The run sheet did not ask for a judgement of the picture or the sound as a criterion, and Francesco's report says nothing about them.
- **A cost confined to one window** is in the tables, not in a verdict: nothing here is judged.
- **The layout lottery** (6.3 %, R0460) is not cancelled (section 4.3).
- **Titles with no speedup figure.** *Workbench 1.3* gives none (R paced in all 35 windows) and *State of the Art* gives one over only 3 of 31 windows. A-Q3 (a) accepted this on ratification ("State of the Art may end without a Reference-based figure"); Q7 (c), the unpaced harness, would give one for every title and stays an option for Francesco, not decided here.

## 6. Rows touched by this reading

- **R-GNG-REFSTALE: closed** (section 4.1).
- **R-REF-LINE: closed** (section 4.2).
- **R-FLIP-L1D: read and recorded** (section 3.4); stays open with its trigger for R0541's sittings (no R-against-F comparison is possible: the R image has no `pmu:`).
- **R-SMP-STACKSIZE: closed** earlier, at ratification (304 B against 16 KiB, D3 W5); unchanged here.
- **R-REF-APPLY: stays open** (owner R0540 Gate 3 delivered the recipe's `patch -p1 --fuzz=0` and the identity proof; its trigger, any other script that applies a Reference patch, has not fired).
- **R-GNG-TRIPWIRE: stays**, trigger R0541's Gate 4; its two open points were settled in ADR-0079 D5. This sitting supplies the Reference baseline beside it (4.3), not a tripwire reading.
- **Unchanged:** every other row (R-QUEUE-WAIT-READING, R-WORKER-DEADLINE, R-Q3-RETURN, R-CORES-DEFAULT, R-CLASS-TABLE, R-BAR-RING2, ...), with the owners and triggers ADR-0079 D10 and the state file give.
- **New observations, not decided by the session:** none new as rows. The 0.80 of section 4.3 is the milestone's denominator, recorded in the state file and carried to R0541's Gate 0 as an input.
