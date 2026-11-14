# R0558 Gate 0 - findings (core 0, the bus process; R0555-KSW)

**Gate 0 (research, Roadmap section 6). No `src/` or `reference/` change; nothing here is ratified.** Model: Sonnet 5.5 (the Gate Model Policy default for Gate 0). Date 2026-11-14. Branch `r0558-gate0`, cut from `main` at `548d4dbb`.
Opened by his words, verbatim: *"R0555: Q1 a, Q2 a; R0557 SOTA a"*. His goal, verbatim: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*.
Evidence: `evidence/` (index in section 12). **Corrigendum of 2026-11-14 (after his answers) at the end: section 3.3's attribution of the 14-17 k to Denise's load is corrected by `evidence/inst_regression.txt` (instructions +5-14 %, IPC -8 %), and the Arm event numbers are primary-source (the caveat in section 12 is withdrawn).** The ROM and the diskette were read in place; no ROM, ADF or ADF-derived pixel is in the evidence.

Evidence classes (R0545's): **MEASURED** (observed, instrument named), **DERIVED** (arithmetic on measured figures), **INFERRED**, **ESTIMATED** (a projection with its basis), **HYPOTHESIS**. **Host figures are not board units.** Every board figure below is read from the committed R0555 sitting captures; nothing was run on the board.

## 0. The short version

1. **What the board says (MEASURED, K all-P capture).** Core 0's wall time per line `T_P` exceeds B = 96,450 at t = 30-40 (97,522 / 98,589 / 99,780) and at t = 300-345 (96.3-96.8 k). In both stretches `fq`, `ww`, `mw` are 0 and `lag` is at most 47 lines in those stretches, so `T_P` there **is** core 0's own work `O_P` (no pacing wait hides it). Everywhere else `T_P` = 95,999: the governor's pacing (D8.3 (a), G2-1 C6). **That means `O_P` is not readable in 60 of the 76 windows: it is only known to be at most B.** Denise is not the limit: `D_1` at most 92,940.
2. **Core 0's work rose by 14-17 k cycles a line between R0553 and R0555 on the same stretches** (DERIVED, section 3): R0553's K read `O_P` = 79.4-85.8 k at t = 30-40 and 79.0 k at t = 320; R0555's all-P reads at least 99.8 k and 96.5 k. Two causes can be separated:
   - **+4.5 % on the host** (MEASURED, section 4): R0556's Reference corrections cost core 0 about 4.5 % (host ns a line, three code points, same final state). About +4 k cycles on the board [ESTIMATED]. It also explains the +3 k seen in the light windows (t = 380: 49,940 against 46,852, R0555 F10).
   - **The rest, about +10-14 k, follows Denise's load, not the code** (INFERRED, section 3.3): in the light windows, where Denise is almost idle, core 0 is back within +3 k of R0553; in the heavy windows, where Denise runs at 95 % of B for the whole window, it is +14-17 k. The host sees no such rise (host core-0 cost is flat from R0553 to R0555 once R0556's 4.5 % is taken out). **The best explanation is memory-system contention from a Denise that now never waits** (shared 1 MiB L2, ADR-0074 line 147; 6,680-byte records, `sizeof(am_den_record_t)` measured; up to 48 lines of them in flight). HYPOTHESIS until a board image separates it (section 9, S3).
3. **Where the host says core 0's time goes** (MEASURED, 4 kHz PC sampler tagged by field, 18,500 fields, section 2): **the per-colour-clock machinery, spread flat**. 68000 is 5-9 % of core 0; blitter 1-13 % (13 % only in the forest, t = 30-40); audio about 15 % in every stretch; CIA about 1.5 %; bitplane DMA 7 %; copper 5 %; dispatch, grant loop, tick glue, memory path, timing about 55 %. Core 0's host cost is **flat within +-6 % over the demo**: 565-695 ms per 5 s window. The host does not show the forest or the cathedral as heavy for core 0. The board's stretch-to-stretch differences are board effects (section 3).
4. **The candidates** (section 5, ranked):
   1. **Close the instrument gap first (S1/S3, section 9):** one K image with the pace-wait counted, the field of the worst interval named, and a Denise-off arm. It costs one sitting and decides between candidates 2 and 3.
   2. **Lazy audio countdown and lazy CIA (R0545's R-B and R-A, R-BUS-LAZY re-opened).** MEASURED on the host on *Spooky Town*, final state and rows+audio digests identical over 18,500 fields: **core-0 cost -11.2 % (audio), -8.4 % (CIA), -19.3 % (both)**. Board: ESTIMATED 8-14 % of core 0 (R0545's basis, section 5.1); not measured on the board.
   3. **A pacing lead of about 5 ms in the governor** (HAL side): no speed, but it is what makes "late=0" reachable (section 6). Not a Reference or machine change.
   4. **Less cross-core traffic** (if S3 confirms the contention): record size and queue depth. Potentially the largest lever (12-16 % of core 0 in heavy windows); not yet evidenced beyond the inference.
   5. Not recommended: moving bus work to core 3, SIMD on core 0, a faster Copper loop; a Blitter loop only if the forest alone is wanted.
5. **t = 120** (section 6): not a burst of a few fields. On the shipped image **159 of 250 fields were late** and the lead fell to -109 ms. After a cluster of spike fields (host and K: +10-17 % over the line for a handful of fields) core 0 has no slack to give the time back. A deeper ring cannot absorb 109 ms (the ring's capacity is 4,096 pairs, 85 ms) and **does not change `late`**, so it is not an honest answer under rule L.
6. **R0555-KSW** (section 7): the `sw` ticks are not a wait: they are the cost of the call that brackets a `P -> P` no-op (8.8-16.7 ticks, 244-464 cycles a call, 1.1-1.5 cycles a line). Proposed text for D8.3 (a) and a reader that reads `W_P = 0` on every one of the 76 windows while a real drain still counts.
7. **Escalation verdict** (section 10): Gate 0 stays on Sonnet. A release that implements candidate 2 (deferred-state evaluation of the CIA and audio, ADR-0022 and ADR-0041 amendments) is genuinely new mechanism in the bus process: **Gate 2 blind on Opus and Gate 3 on Opus**, as R0545 already argued. A governor lead (candidate 3) is new architecture in the HAL's pacing: Gate 2 on Opus as well.

## 1. The board evidence, re-read

Source: `releases/R0555_Spooky_Real_Time/tests/target/sitting_2026-11-14/` (`r0555_kallp_spooky.log`, `r0555_f_spooky.log`), the reader `k_allp_rule.py`. Tables: `evidence/ck_table_kallp.txt` (every `[CK] P` window), `evidence/f_late_windows.txt`.

- **What `T_P` is.** `cyc / lines` of the P class, in core-0 cycles, over the intervals of a window. `B` = 96,450 is the real-time line (64 us at 1.5 GHz = 96,000, plus the margin). The governor's deadline is per field and absolute (`gov_deadline(cck)`, `main.c:1264`; the throttle waits until it, `:1535`). **A field that ends early waits, a field that ends late does not**, so:
  - when the machine is ahead, `T_P` reads 95,999 (the pace) whatever `O_P` is;
  - when it is behind (the deadline already passed), `T_P` reads the work.
- **Consequence for what is known.** `O_P` is read directly only in the windows where `T_P` > 96,000: t = 30, 35, 40, 45 (90,865: catching up), 50 (93,851), 300-345 and 350 (90,961, catching up). In the other 62 windows `O_P` <= B and nothing more. **No window can tell a 70 % core 0 from a 99 % core 0.** This is the instrument's gap and it is the reason section 9 asks for a pace-wait counter.
- **The deficit has memory.** The F image on the same stretches (`f_late_windows.txt`): t = 30-50 the lead falls to -54, -165, -319, -398 ms and recovers at t = 50-55 (-78 ms, 25 late fields); t = 120 -109 ms, 159 late fields; t = 300-345 **160-200 late fields a window but the lead never below -3.5 ms**: core 0 sits at B and ends each field a hair late, then recovers at the next.
- **Rule L, as ratified, reads `late` = fields whose end passed their deadline** (R0489, `audio_status_window.md`, row `late`: "paced fields with `lead_us < 0`"). It is a per-field zero-tolerance count.

## 2. Where core 0's time goes on the host (RQ1)

**Method.** A scratch harness (`evidence/r0558_prof.c`, derived from R0545's `bench_bus.c`: `am_machine_step` loop, trivial sinks, presentation log started, no hashing, the serial schedule) with a 4 kHz timer-signal PC sampler that records the **field number with every sample** (`SAMPLE_HZ`, `SAMPLE_OUT`), symbolised with `addr2line -i` by `evidence/analyse_windows.py`. *Spooky Town*, 18,500 fields (370 s, so t = field / 50), main `548d4dbb`, Release `-O3 -g`, no LTO, this host (QEMU VM on Apple Silicon, 4 cores). Core 0 = everything that is not `am_denise.c` or `bus_den_*` (Denise's replay) or `am_paula.c`. **A second instrument** gives core 0's host cost per line **per field**: R0555's `lineprof.patch` (scratch copy of the tree, behind `R0555_LINEPROF`; it stamps each line's close and times each Denise replay) with `evidence/lp_fields.py`: `c` = a field's wall time minus Denise's replay time. Both runs end in the same state digest as the unpatched machine (`b47e47fc6b53fac7`).

**Core 0's host time per 5 s window, by component, in ms (MEASURED, `evidence/host_profile_windows_spooky.txt`, windows are `t` = field / 50 of the window's end)**:

| stretch | blitter | 68000 | audio | bitplane | copper | memory path | bus/grant loop | tick glue | machine step | timing | sprite | disk | CIA | **core 0 total** | (Denise) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| calm 60-95 | 16 | 57 | 101 | 51 | 36 | 79 | 103 | 108 | 36 | 21 | 9 | 13 | 10 | 674 | 417 |
| **forest 30-40** | **88** | 39 | 79 | 43 | 25 | 63 | 96 | 104 | 59 | 21 | 19 | 14 | 10 | 695 | 659 |
| **cathedral 115-125** | 39 | 58 | 101 | 45 | 29 | 71 | 101 | 110 | 47 | 22 | 9 | 14 | 8 | 690 | 358 |
| **credits 300-345** | 8 | 34 | 99 | 44 | 40 | 35 | 85 | 105 | 68 | 23 | 19 | 12 | 11 | 619 | 743 |
| Denise-heavy 145-165 | 52 | 40 | 97 | 46 | 31 | 76 | 96 | 112 | 27 | 22 | 19 | 12 | 10 | 667 | 773 |
| quiet end 265-280 | 7 | 26 | 96 | 63 | 21 | 14 | 81 | 94 | 75 | 23 | 6 | 14 | 9 | 565 | 319 |

**Readings.**
- **The 68000 is 5-9 % of core 0** in every stretch (the instruction mix does not matter here: R0545's finding stands, section 3.1 there).
- **The blitter** is the only component that visibly differs in the forest: 88 ms (12.7 % of core 0) against 16 ms when calm. It is also 39 ms in the cathedral and 52 ms at 145-165. A blitter inner loop 30 % cheaper would take about 4 % off core 0 in the forest and nothing elsewhere (R0545 C8: "no skip exists").
- **Copper** 21-40 ms (3-6 %) and **disk DMA** 12-14 ms (2 %) are small; the disk's cylinder is static in the credits (`dsk=m1c75`) and at t = 120 (`m1c35`), so a disk load is not what makes those stretches heavy.
- **Audio** is 79-101 ms in every stretch: about 15 % of core 0, the largest single participant, as R0545 found on the other two demos.
- **The dispatch** (bus/grant loop, tick glue, memory path, timing, machine-step glue: about 380 ms) is 55 % of core 0 in every stretch.
- **Core 0's host cost is flat: 565-695 ms**, +-10 % about the mean of 650. The per-field cost `c` has the same shape (`evidence/calib_out.txt`: `host_c` between 7.4 k and 9.7 k ns a line over the demo). So **the host does not identify what makes t = 30-40, the cathedral or the credits cost more than a line on the board**; whatever does is not in the host's instruction stream (section 3.3).
- **Spike fields.** Fields whose host `c` is more than 1.15 x the local median in two independent runs: 61 of 18,499, 33 of them in the boot (t < 15) and 11 at t = 260 (`evidence/spikes.json`); none in the forest (1 of 850 above 1.08), 19 above 1.08 in t = 112-126, among them fields 5902-5906 (t = 118.0-118.1) at +6-11 %. The board's `tmax` (+16 % of B at t = 120) is larger than the host's spike; the board adds noise of its own.

## 3. Relating host time to board time (RQ1, last part)

### 3.1 The anchor: Denise

Denise's `D_1` is read on the board for every window; the host's `d` is the replay's own time. **`D_1 / d` has a median of 10.5 cycles per host ns and lies between 9.9 and 11.5 in 67 of 74 windows** (`evidence/calib_out.txt`; the others, 8.6-9.7 and one of 14.4 in the boot, are windows where Denise is nearly idle). The host's per-window shape stands for the board's shape for Denise, with one constant. That is the assumption R0555's F7 used (it reproduced the board's `T_P` within -2.5 % to +2.6 %).

### 3.2 Core 0: the same constant does not hold

For core 0 the only windows where the board shows the work are the ones above B (section 1). Dividing:

| window | board `T_P` = `O_P` | host `c` (ns/line) | cycles per host ns |
|---|---:|---:|---:|
| t = 30 | 97,522 | 8,999 | 10.8 |
| t = 35 | 98,589 | 9,735 | 10.1 |
| t = 40 | 99,780 | 9,381 | 10.6 |
| t = 300-345 (10 windows) | 96,308-96,768 | 8,270-8,505 | 11.3-11.7 |
| R0553 K, t = 40 (`O_P` 85,781, host `c` at the R0553 code about 9.0 k) | 85,781 | about 9,000 | about 9.5 |
| R0553 K, t = 320 (`O_P` 79,014) | 79,014 | about 8,230 | about 9.6 |

(R0553's `O_P` from `releases/R0553_Denise_Replay/tests/target/sitting_2026-11-08/rule_k_spooky.out`; its P intervals had per-line waits, so it is `T_P - W_P`.) **The board cost per host ns of core 0 is not constant: 9.5 at R0553, 10.1-10.8 in the forest at R0555, 11.3-11.7 in the credits at R0555.** So **no single host-to-board constant exists for core 0 on this title**, and I do not claim one. What can be said is bounded: from the host the shape is flat (+-10 %); from the board the level is 95-104 % of B in the stretches where it is readable.

### 3.3 What changed between R0553 and R0555 (the 14-17 k)

Three code points built in scratch copies (`7cf18bdb` R0553's merge, `dabf1c90` R0556's merge, `548d4dbb` main), the same harness and the same line profile (`evidence/host_core0_by_commit.txt`, `c` in ns a line; **the three runs reach the same end-state digest**):

| stretch | R0553 `7cf18bdb` | R0556 `dabf1c90` | R0555 `548d4dbb` (two runs) |
|---|---:|---:|---:|
| all, t = 5-370 | 8,227 | 8,614 | 8,586 / 8,573 |
| forest 30-40 | 9,001 | 9,203 | 9,239 / 9,372 |
| credits 300-345 | 8,228 | 8,776 | 8,326 / 8,379 |
| quiet 265-280 | 7,448 | 7,770 | 7,604 / 7,431 |

- **R0553 -> R0556: +4.7 % overall** (the Reference corrections C-BL21 and BPU = 7: they are work the bus process now does). Run-to-run noise is about +-2 %. **R0556 -> R0555: +0 %** (-0.3 %): **R0555's code does not add host work to core 0** (the F9 fix holds on the host; on the board the light windows read +3 k against R0553 at t = 380, R0555 F10, consistent with R0556's +4.5 % alone).
- **On the board the heavy windows rose by +14-17 k**, which is 15-22 %, four times what the code explains. **In the light windows (Denise almost idle) the rise is +3 k; in the heavy windows (Denise at 95 % of B) it is +14-17 k.** A rise that tracks Denise's busy time and not core 0's code is a shared-resource effect.
- **What is different between the two schedules** (DERIVED from ADR-0085 and the K logs): under R0553 core 0 waited for Denise every line (`mw`: 22 % of `T_P` in the credits), so the two cores overlapped in time for 78 % of core 0's line and Denise's records were consumed hot. Under R0555 they overlap 100 % of the time, her records sit in the queue up to 48 lines (`lag` max 48 at t = 160; 6,680 bytes each, about 320 KiB in flight) before she reads them, in a **1 MiB L2 shared by all four cores** (ADR-0074 line 147, where its footprint is "inferred") that also holds chip RAM and core 0's working set.
- **Status: INFERRED, not measured.** Nothing on the board counts L2 events (the PMU's six counters: instructions, L1I refill and access, branch mispredict and predict, L1D refill; `am_pmu_rpi4.h:37-42`). L1D refills per line are the same (153 against 155 at t = 40), so the extra is beyond L1. **The discriminating images are in section 9.**

## 4. Hot spots and what the host can and cannot say

- **No single hot function.** The innermost functions by sampled share in the stretches (`am_chipset_tick` 6.5-9.8 %, `aud_tick` 6.6-11.5 %, `enter_one_cck` 3.7-6.0 %, `blt_tick`+`blt_step` 5.6 % in the forest, `bpl_tick` 2.5-4.2 %, `resolve_cycle` 1.3-3.3 %, `cop_tick` 1.8-3.5 %, `am_timing_tick` 1.7-2.5 %, `am_den_vertical_open` 1.5-2.2 %, `am_bus_present` 0.4-1.4 %) are the loop's participants, none alone above 12 % of the sampled run. `evidence/host_profile_windows_spooky.txt` has every window.
- **The picture is R0545's** (its section 3): instruction-bound, 556 instructions per colour clock on the board, a flat profile. What Gate 0 adds is that on this title the flat profile does not move from calm to heavy; the board's variation is not in it.

## 5. Candidates for making core 0 cheaper (RQ2)

Every candidate is judged on the four questions asked: gain on the measured hot spots, scanline determinism and epsilon = 0 **by construction**, the Reference, and whether it is new architecture.

### 5.1 R-B, the lazy audio countdown (R0545 C2) and R-A, the lazy CIA (C1): R-BUS-LAZY, trigger fired

- **Why it was parked and whether that still holds.** Parked by his *"Q3 parcheggiare; Q4 non ora"* (2026-11-07) because R0552's K1 read core 0 at most 87.5 % of B and R0545 had framed the gain as margin only. R-BUS-LAZY's own trigger was "a title whose core-0 work `O_P` exceeds B". **It is met**: `T_P` = `O_P` > B at t = 30-40 and 300-345 (section 1). Q1 (the reading of section 4.4 stands, no erratum), Q5 (the refusal of 29 September does not bind) and Q6 (Oracle at epsilon = 0, the whole-machine hash at every line, the bus trace: all mandatory) bind a release that opens it.
- **Measured here** (host; R0545's `prototype.diff` applied to `548d4dbb` with offsets only, `-DR0545_LAZY_CIA` / `-DR0545_LAZY_AUD`, scratch trees; `evidence/lazy_spooky_core0.txt`; core-0 host ns a line):

| stretch | lazy CIA | lazy audio | both |
|---|---:|---:|---:|
| all, t = 5-370 | -8.4 % | -11.2 % | **-19.3 %** |
| calm 60-95 | -9.9 % | -12.9 % | -20.1 % |
| forest 30-40 | -4.2 % | -10.2 % | -17.2 % |
| cathedral 115-125 | -9.4 % | -12.1 % | -19.5 % |
| credits 300-345 | -8.6 % | -7.2 % | -19.1 % |

- **Exactness, as far as Gate 0 can show:** the harness's end-state digest (registers, `cck`, INTREQ/INTENA/DMACON, both CIAs' timers and ICR after `am_cia_sync`, the audio counters and state) **and** the rows+audio stream digest (every display line and every audio sample, `-d`) are identical between the unchanged and the lazy-both machine over 18,500 fields and 20,472,562 audio samples (`state b47e47fc6b53fac7`, `stream 4433a79a55eb2b2f`; `evidence/lazy_spooky_core0.txt`). **That is weaker than the Oracle and the per-line hash**, which are the proofs the Manifest prescribes (section 1 of R0545's findings; section 4.4 of Manifest v2.2, line 738/747 of the file: the Oracle exactly, the per-cycle bus trace) and which a release must run. R0545 ran them on the three titles and caught a wrong first version of the audio prototype by the per-line hash.
- **Board gain: ESTIMATED 8-14 % of core 0, not measured.** R0545's basis (its section 7): the CIA is about 2 % of core 0's instructions on the board (the host's 5-8 % is sampler skid, and the host's 4-9 % gain "is not the CIA's own work", unexplained), the audio countdown 5-8 k cycles a line on the demos. *Spooky Town*'s audio is as heavy as theirs (15 % of core 0 on the host). So on the worst windows `O_P` of 98-104 k would fall to about 85-93 k. **Carrying the host's -19 % to the board would be wrong**; R0545 said the same.
- **Determinism and epsilon = 0 by construction.** The evaluation is deferred to every observation point (a 68000 access, a deadline that raises an interrupt or a DMA request, the barrier, the audio output tap) and exact there; nothing outside the bus process sees the state (section 1.3 of R0545). Core 0 only, no cross-core traffic, the record unchanged. Inside section 4.4 and section 17.3's "no estimate among the bus process's own members". The caution stands: the audio prototype was wrong at first.
- **The Reference:** untouched (the change is in `src/machine`; the Reference is a frozen tree).
- **New architecture?** An evaluation strategy that changes *when* the model's state is computed: R0545 judged it an ADR-0022 amendment (CIA) and an ADR-0041 amendment (audio), the form of ADR-0061 A1 (the drive). **Yes: Gate 2 blind, Opus.** Sizes (R0545): about 100 lines and a differential harness (CIA), about 60 lines and a harness (audio, the harness first).
- **Order.** Audio first on this title's evidence (-11.2 % against -8.4 %, and the CIA's host gain is the unexplained one), CIA second; R0545 ordered them the other way (the CIA is the simpler pilot). That is his choice (section 11, Q2).
- **Cost:** two releases of Gate 1-5 weight each, plus a board sitting per release (the K image reads core 0 directly in the windows above B; with S1 it reads it everywhere).

### 5.2 A pacing lead in the governor (new; HAL side)

- **What it is.** Today the throttle waits until the field's deadline, so a fast field gains nothing: the machine never gets ahead and the lead at each field's end is about 0. The slack of a light stretch is thrown away, and any field that ends after its deadline is `late`, however slightly. A lead `L` (the throttle's target = deadline - `L`, so the machine runs up to `L` ahead of real time when it can) keeps the slack as a buffer. The audio queue already holds 48 ms (`AM_AUDIO_RPI4_TARGET_FILL` 2,304 pairs, ring cap 4,096 pairs = 85 ms); the flip's buffers (`n=5`) hold frames; the machine's published state is unchanged, only when fields complete in wall time.
- **Gain on the evidence.** No speed. It removes the lateness that has no deficit behind it: **t = 300-345** (160-200 late fields a window, lead never below -3.5 ms; 11 windows), **t = 145-215** (about 1-2 ms; 11 windows), and any cluster of spike fields of +10-17 % (3-4 ms each). `L` of 4-5 ms clears every late window whose lead is no worse than -3.5 ms: 27 of the 33 late windows (the six it does not clear are t = 30-50 and t = 120) **if the mean has slack**. It does **not** clear t = 30-50 (0.40 s, mean above B) nor, by itself, t = 120 (0.11 s); those need the speed of 5.1/5.4.
- **Cost of `L`:** input-to-output latency + `L` (input is applied at field boundaries; the model is `L` ahead of the wall clock), a presentation that holds frames about `L`.
- **Determinism / epsilon = 0:** the published state does not depend on the governor; the Oracle compares content, not time. The Reference is not touched.
- **New architecture?** The governor is `main.c`/`guest.c` (HAL) and ADR-0052/ADR-0056/ADR-0058's subject. It is a pacing-model change and moves what rule L means in practice: **a Gate 2 on Opus, and his decision** (section 6, section 11 Q3).

### 5.3 Less cross-core traffic (new; contingent on S3)

- **If section 3.3's inference is right**, 10-14 k of core 0's heavy-window cost is Denise's presence. Levers, all in the record and the queue (not in the Reference): the record (6,680 bytes a line; a smaller layout), the queue depth (`AM_DEN_DEPTH`, ADR-0081 A1 D18; `aminds_machine_cores_d32` already exists as a build), prefetch or streaming stores, placement of the pool.
- **Gain:** up to the 10-14 k; **not evidenced** until S3 reads it. **Determinism:** layout and depth do not change what Denise replays; the Oracle at epsilon = 0 and the barrier hashes prove it (ADR-0080 D11). **The Reference:** untouched. **New architecture:** a layout change to a ratified structure (ADR-0066/0080) is an amendment; depth is already a ratified knob.
- **Risk:** a shallower queue brings back `fq` waits where `lag` reaches 48 (t = 30-50, 160, 300-345).

### 5.4 Core 0's own dispatch (R0545 C4, hoisting)

- The dispatch is 55 % of core 0 on the host and it does not vary; R0545 named it the block "that belongs to nobody" and left the gain **unmeasured**. A hoisting release (the `lace` publication, the line length, the `cck % 5` and `cck % 64` tests, the `derive_ipl` guard) is exact if it moves only what is invariant over a line; it is not exact if it reorders stages (forbidden). **Gain: HYPOTHESIS, 3-6 %**, not evidenced. Do it only after 5.1 changes what is left (R0545's own ordering).

### 5.5 The R0556 regression (+4.5 % of core 0)

- R0556's Reference corrections (C-BL21, BPU = 7 lores) cost core 0 about 4.5 % on the host (section 3.3). The **Reference must not change**, but how the new machine implements the corrected rules is its own. A profile of `7cf18bdb` against `dabf1c90` would find where the 4 % went (the forest's blitter first; the BPU = 7 plane handling). **Gain: at most the 4.5 %, ESTIMATED; exact by construction only if the output is bit-identical** (the Oracle and the barrier hashes). Small; a candidate for the same release as 5.4.

### 5.6 Not recommended, with the reasons

| candidate | verdict |
|---|---|
| **Move bus work to core 3** | Paula's output and the records' digests are 3-5 % of core 0 on the host; the bus process's members must see one another at their exact colour clocks (section 17.3), so only bookkeeping outside observations could move, and it would add cross-core traffic to the very resource 5.3 suspects. Not recommended. |
| **SIMD on core 0** | The loop is scalar and branchy (22.7 % branches, 546 mispredicts a line, R0545). The one SIMD-shaped part is Paula's mix: 8 ms of 650 on the host. Nothing to gain. |
| **A cheaper Copper loop** | 21-40 ms of core 0 (3-6 %). Nothing to gain. |
| **A cheaper Blitter inner loop** | 88 ms (12.7 % of core 0) in the forest only; -30 % would give about -4 % there and nothing elsewhere. R0545 C8: no skip exists. Low value; only if the forest alone is the target. |
| **A deeper audio ring** | Hides the ear symptom for deficits under 85 ms; does not change `late`; section 6. |

### 5.7 Ranking

| # | candidate | gain on the measured stretches | determinism / epsilon = 0 | Reference | new architecture | cost |
|---|---|---|---|---|---|---|
| 1 | S1 + S3 (instrument) | decides between 2 and 3; reads `O_P` everywhere | n/a (instrument) | no | no | one sitting |
| 2 | R-B audio, then R-A CIA | host -11 % / -8 % of core 0; board 8-14 % [ESTIMATED] | exact by construction at every observation; proof by the Oracle, the per-line hash and the bus trace | no | **yes** (ADR-0041, ADR-0022 amendments; Opus Gate 2, Gate 3) | two releases, two sittings |
| 3 | pacing lead (5.2) | 0 speed; clears about 27 of the 33 late windows if the mean has slack | published state unchanged | no | **yes** (governor) | one release, Francesco's decision |
| 4 | less cross-core traffic (5.3) | up to 10-14 k in heavy windows [INFERRED, unmeasured] | by Oracle and barrier hashes | no | amendment | after S3 |
| 5 | dispatch hoisting (5.4) + the R0556 4.5 % (5.5) | 3-6 % + 4 % [HYPOTHESIS / ESTIMATED] | exact if invariants only | no | probably not | one release, after 2 |

**What would close the goal.** No row alone reaches "late = 0 on every field": the worst field of the K capture is 112.3 k (116 % of B), and a clean rule L needs either every field at or below B (about -14 % of the worst field, uniformly: rows 2 + 4 together, or more) or a lead (row 3) over a core 0 that has slack. **The honest plan is rows 2 and 3 together, with row 4 if S3 supports it.** The evidence does not allow a stronger claim.

## 6. The t = 120 spike and rule L (RQ3)

**What was seen.**
- The shipped image (`r0555_f_spooky.log`), window t = 120 (`f_late_windows.txt`): `fields=250 fill_min=324 rs_step=64268..66847 lead_min_us=-109499 late=159`. The windows on each side: t = 115 `late=1`, `fill_min=2202`; t = 125 `late=0`, `fill_min=2471`.
- The K image at t = 120: `T_P` = 95,999 (paced), `tp95` = 107,520, `tmax` = 112,154 (`[CK] 120 P`). `tp95` means at least 5 % of the 218 intervals (11) read 107.5 k or more a line: **a cluster, not one field**.
- **The host** (section 2): spike fields at +6-11 % over the local median at fields 5902-5906 (t = 118.0-118.1) and a run at 5631-5716 (t = 112.6-114.3). The same content costs core 0 more on the board (the board's `T` is relative to B, and the stretch has no slack).

**Reading.**
1. It is **a cluster of fields that each cost +7-17 % over a line, arriving where core 0 has about no slack**: 11 or more fields at about +12 % are 11 x 2.4 ms, about 26 ms; the F image lost 109 ms, so the F image's cluster was larger or its slack smaller than the K image's. The deficit stays because a late field is only recovered by fields that end early, and a core 0 at 97-100 % of B recovers 0.2-0.6 ms a field. **159 late fields is the recovery time, not 159 slow fields.**
2. **A deeper audio ring.** The ring's capacity is 4,096 pairs (`AM_AUDIO_RPI4_RING_CAP`), 85.3 ms at 48 kHz; its target fill 2,304 pairs (48 ms). A deficit of 109 ms cannot be absorbed even by a full ring. The elastic controller already slowed the resampler to protect the ring at t = 30-50 and t = 120 (`rs_step` 64,268-64,747 against 65,536: down to -1.9 %), which is what he heard as "la musica rallentava" earlier.
3. **Honesty under rule L.** Rule L's items (ratified 2026-11-10, "R0555: L sì"): `aw: late=0`, `ratio=100`, `throttled=0` in every window, and his ear. `late` counts **fields**, not underruns (R0489: "paced fields with `lead_us < 0`"). A deeper ring changes none of them except possibly the ear: **`late` stays > 0 and rule L stays failed**. So a deeper ring may be offered as an improvement of the ear (item (c)), never as meeting the rule; and not for t = 120's 109 ms.
4. **What makes `late = 0` reachable** is slack plus buffering: a core 0 with 7-10 % slack on the mean (row 2 of section 5.7) and a lead `L` of a few ms (5.2). With a 10 % reduction a +16 % spike field costs +6 % of a line (1.2 ms), recovered in the next field; with `L` = 4-5 ms it is never late. **Whether `late` is allowed to be measured against a lead-shifted deadline is a statement of rule L, his to make** (section 11, Q3): the field still ends before the real-time deadline, so the picture and the sound are on time; the count would simply be of a stricter definition of "on time" than today's. I do not propose to redefine `late`; I propose a lead and that he says whether the rule stands as written.

**His ear.** *"CI sono crepitii a t=45; 115 e 130."* t = 45 is the end of the 0.40 s drift (`fill_min` 479, the ring nearly empty). t = 115 and t = 130: **the shipped capture shows `fill_min` 2,202 and 2,238** (115, 130) with `late` 1 and 0: the ring was full at the status samples. t = 120's near-empty ring (324) lies between his two times; his times are approximate. **A crackle at t = 130 is not explained by the status lines**; `max_drain_gap_us` is 5,395 from t = 115 on (1,759 at t = 110), the audio FIFO's largest drain gap in the window, a status counter that rose and stayed up; unexplained. It is registered here as a finding for the next sitting (S1 adds nothing for it; the F image's `fifo_empty_drains=0` at the sampled times).

## 7. R0555-KSW (RQ4)

**What `sw` measures** (`src/hal/rpi4/guest.c:1038-1042`, `board_cores.c:303-311`, `:443-446`). At each field end the stage brackets its call of `am_machine_cores_set_class(m, board_cores_k_class(...))` with two reads of `CNTPCT` (54 MHz: one tick is 27.8 cycles at 1.5 GHz; `cyc / ticks` in the `[CK]` lines is 27.8). In the all-P image `board_cores_k_class` returns 1 always. After the first call the machine is already in P, so `am_machine_cores_set_class(m, 1)` takes neither branch (`am_machine.c:1561-1572`): **it is a no-op**. The ticks are the cost of the two timer reads and the call, with cold lines at the field boundary.

**Measured** (`evidence/ck_table.py`, the 76 windows of `r0555_kallp_spooky.log`): `sw_n` 218-219 a window (one per field), `sw_t` 1,737-3,642 ticks: **8.8-16.7 ticks a call (mean 12.1), 244-464 cycles a call, at most 1.49 cycles a line**. `lag` was 0 in the windows where `sw` is smallest and up to 48 lines where `T_P` > B; the per-call cost does not follow the lag (t = 30: 12.4 ticks a call with `lag` 709/32; t = 120: 10.7 with `lag` 0/0). **It is not a wait.** A real `P -> S` drain waits for Denise's lag: at least one line's replay, about 90,000 cycles = 3,200 ticks for a single line, against the no-op's 8.8-16.7.

**Why the reader says `W_P` = 1.** `W_P` = (`fq` + `ww` + `mw` + `sw` ticks) x `cyc` / (`ticks` x `lines`); `sw` is always nonzero (the bracket counts), so `W_P` rounds to 1 in all 76 windows: D8.3 (a)'s `W_P = 0` cannot hold by construction (R0555-KSW as registered).

**Proposed text for ADR-0085 D8.1 and D8.3 (a)** (an Amendment A2; for his ratification):

> **D8.1 (amended).** `drain-switch`'s cycles join `W` in the K reading **when the call changes the class**. A call that changes nothing (`P -> P` in the all-P image, `S -> S`) is not a wait and adds nothing to `W`. The instrument brackets only a call whose requested class differs from the machine's (`board_cores_k_class(f)` against the class of the interval that is ending). A capture that brackets every call is read by the reader with the floor in D8.3 (a).
>
> **D8.3 (a) (amended).** On the all-P K image, every valid window reads `T_P <= B`, `W_P = 0` and `D_1 <= B`, with `throttled` = 0, where `W_P` counts the waits `fq`, `ww`, `mw` and the `sw` ticks **in excess of `SW_FLOOR` = 32 ticks a call**. `SW_FLOOR` is twice the largest per-call cost of a call that changes nothing, read on the R0555 all-P capture (8.8-16.7 ticks, 76 windows), and is a floor of the instrument's own cost, not a tolerance on waits: a drain of one line's replay is about 3,200 ticks. `T_P <= B` under all-P reads the pacing (G2-1 C6) and states that core 0 keeps the pace.

**The reader** (`evidence/k_allp_rule_proposed.py`; R0555's `k_allp_rule.py` with one function, `sw_wait(n, t) = max(0, t - 32 n)`). Its selftest: a clean window holds; a drain of `sw=1/3200` makes `W_P` nonzero; 90 no-op calls of 12 ticks (`sw=90/1100`) do not; a pre-R0555 line without `sw=` parses; a throttled window is not valid: **PASS**. On the R0555 capture it reads `W_P = 0` in all 76 windows and the rule still fails, on `T_P > B` alone, in 9 windows (t = 30, 35, 40, 300, 305, 315, 320, 330, 340; `evidence/k_allp_rule_proposed_reading.txt`). R0555's reader is not edited (it is the instrument of record of a frozen release).

**What the instrument fix needs:** a change in `src/hal/rpi4/guest.c` (the bracket under a class comparison) at R0558's Gate 3, in a K image, with the reader; neither touches `src/machine` or the shipped image.

## 8. The R0555 board readings that this Gate has not been able to explain

- **Core 0's `O_P` is unread in 62 of 76 windows** (section 1). The K image cannot tell 70 % from 99 %; the host's flat shape suggests the whole demo sits at 90-100 %.
- **Whether the 14-17 k is contention** (section 3.3).
- **A crackle at t = 130** (section 6).
- **Whether the F image's core 0 is cheaper than the K image's by presentation's 4 k** (the K image has `vs: off`, no flip core: `pres_inline=0` is the flip's own counter; ADR-0083 puts presentation at 3.9-4.3 k a line on core 0 inline). At t = 40 the K image's lead is -400 ms and the F image's -319 ms, so the two drift at about the same rate; K is no cheaper-looking than F. The F image's `O_P` is unreadable in the same way.

## 9. What a board sitting would add (RQ5): proposed, not run

All three are K-style research images (built at R0558's Gate 3, ADR-0081's instrument family), each one boot of *Spooky Town* (about 6.5 minutes), read by one reader declared first.

| id | image | adds | resolves |
|---|---|---|---|
| **S1** | K all-P with **(a)** the pace-wait ticks counted (`pw`: the throttle's busy-wait, bracketed by `CNTPCT`) so that `O_P = T_P - W_P - pw` in every window; **(b)** the field number of the worst interval in the P line (`tmaxf`), so that the worst fields can be replayed on the host and named; **(c)** L2D events (`L2D_CACHE`, `L2D_CACHE_REFILL`, ARMv8 events 0x16 and 0x17) in place of the two denominator counters | `O_P` of core 0 in every window; the fields behind `tmax` (t = 120, 330); L2 refills a line | the 62 unread windows; whether a spike is a few fields; the contention inference's own counter |
| ~~**S2**~~ | **WITHDRAWN 2026-11-14 (Gate 2 review 2 of A3, B1; coordinator's decision).** It was "S1 with the flip core on ... core 0 as shipped, presentation on core 2": **false**. ADR-0084 Q1 a keeps the drain, draw and clean on core 0 (`0084:86`), D4.3: "core 2 never writes a pixel", ADR-0083 D3: "a flip-only placement is not off core 0"; the draw is core 0's in every image. What the flip core changes on core 0 is not sized anywhere. | - | - |
| ~~**S3**~~ | **WITHDRAWN 2026-11-14 (his *"R0558: L1 c0, L2 5, A3 a"*: A3 narrowed to S1; its reading rule was BLOCKED three times; section 13's corrigendum points to instructions and IPC, not contention).** Was: S1 with Denise's replay drained (S3a, S3b). | - | - |

- **What each host-side question needs the board for.** The host cannot see contention (a QEMU VM; section 3), cannot see the audio FIFO, and cannot give a board level for core 0 (section 3.2). It can name the fields (with `tmaxf`) and measure each candidate's own work.
- **Not proposed:** a sitting for the lazy candidates (their own release carries their sitting, R0545 Q2).
- **[SUPERSEDED by section 15 and section 16: the sitting is S1 only, five boots with R0557-BOARD's four rows.]** **Cost to him:** one sitting with S1, S2, S3 in one table (kernel, log name, the reading to verify), about 25 minutes of boots. His rule: no sitting for useless runs; S3 is the one that changes the plan, S1 the one that makes every later reading usable.

## 10. Escalation verdict (Gate Model Policy)

- **Gate 0 (this record):** Sonnet, done.
- **A release implementing 5.1** introduces **genuinely new mechanism** (state deferred between observations, with sync points at every observation, in the bus process): R0545 §5.1 already argued an ADR-0022 and an ADR-0041 amendment. Per the policy: **Gate 2 blind on `gate-architecture-review` (Opus), Gate 3 on `gate-new-mechanism-implementation` (Opus)**, with the differential harness first for the audio.
- **A release implementing 5.2** changes the governor's pacing model: **Gate 2 on Opus**; Gate 3 can stay on the default.
- **A release implementing 5.3, 5.4 or 5.5** is a proven-pattern change (layout, hoisting) once S3 / a profile have said where; Gate 2 on the session model unless the layout touches a ratified structure.
- **The instrument fix (KSW, S1-S3)** is a K-image change: the session model.
- R0555's Gates 3-5 ran on Opus by his Q6 a; I record that this Gate 0 stayed on Sonnet and found nothing that required stopping to ask for a model.

## 11. Questions for Francesco

(Short options, a recommendation each; the Italian rendering for him is in the Release Document.)

- **Q1. Is R-BUS-LAZY re-opened now?** (a) Yes: open the audio countdown first (ADR-0041 amendment), the CIA second, both with R0545's mandatory proofs (Oracle at epsilon = 0, per-line hash, bus trace). (b) Not before the S1/S3 sitting. (c) Keep parked. **Recommend (b), then (a):** the trigger has fired, but S3 decides whether contention is the larger lever; the instrument costs one sitting and no `src/machine` change.
- **Q2. If (a): audio first or the CIA first?** R0545 ordered the CIA first as the simpler pilot; this title's evidence puts audio first (-11.2 % against -8.4 % on the host, and the CIA's host gain is unexplained). **Recommend audio first** if he wants the gain sooner; the CIA first if he wants the safer pilot.
- **Q3. A pacing lead in the governor, and what "late" means.** (a) Open a lead `L` of about 5 ms (HAL side), rule L unchanged in words: a field is late if it ends after its real-time deadline (with the lead, the buffer is spent before that happens). (b) No lead: rule L as written is then unreachable on this title unless every field is under B. (c) Restate rule L's `late` as a count of fields later than 5 ms. **Recommend (a).** It is the only item here that can make `late` zero without a core 0 under B in every field, and it costs 5 ms of latency.
- **Q4. The audio ring.** (a) Leave as is (4,096 pairs, target 2,304). (b) Raise it for the ear only, knowing `late` does not change. **Recommend (a).** A deeper ring does not meet rule L and cannot hold 109 ms.
- **Q5. R0555-KSW.** Ratify the Amendment A2 text of section 7 (the instrument brackets a class change only; the reader's floor of 32 ticks a call for old captures). **Recommend yes.**
- **Q6. The R0556 +4.5 %** (section 5.5): include a profile of where it went in the first release, or leave it. **Recommend include,** it is small and exact by construction.
- **[SUPERSEDED by sections 15-16: S2 and S3 withdrawn.]** **Q7. The sitting S1+S2+S3** (section 9): authorise it as R0558's first board sitting (images built at Gate 3). **Recommend yes, before any lazy-evaluation code.**

## 12. Evidence index (`evidence/`)

| file | what |
|---|---|
| `ck_table.py`, `ck_table_kallp.txt` | every `[CK] P` window of the all-P capture: cycles, instructions, IPC, refills, mispredicts, `tmed`/`tp95`/`tmax`, `sw`, `lag`, `wk`, `D_1` |
| `r0558_prof.c` | the harness (R0545's `bench_bus.c` plus the field-tagged sampler); build with the tree's `libaminds_machine.a`, `-lrt -lm` |
| `analyse_windows.py`, `host_profile_windows_spooky.txt` | the sampler's reading: per-window share by component |
| `lp_fields.py`, `calib.py`, `calib_out.txt` | the per-field core-0 and Denise host cost; the host-to-board relation per window |
| `host_core0_by_commit.txt` | the three code points, host core-0 ns a line |
| `lazy_spooky_core0.txt` | R0545's prototypes on *Spooky Town*: core 0 per stretch, with the digests |
| `f_late_windows.txt` | the F image's late windows |
| `k_allp_rule_proposed.py`, `k_allp_rule_proposed_reading.txt` | the KSW reader and its reading of the R0555 capture |
| `big_files_not_committed.sha256` | sha256 of the line profiles and the sample file (not committed: 194-230 MB) |

- **Scratch builds** (not committed): `/home/francesco/aminds-build/r0558-build`, `r0558-lp-*`, `r0558-lazy-*`; scratch trees `r0558-lp-src`, `r0558-lp-z-src`, `r0558-lp-x-src`, `r0558-lazy-src` (`git archive` of the named commits plus `lineprof.patch`; `lazy-src` also R0545's `prototype.diff`). Nothing under `src/` or `reference/` of the worktree was changed.
- **Citations checked in this Gate:** Manifest v2.2 lines 738 and 747 (section 4.4: "Determinism at the colour-clock level is not required by this contract"; "Scanline determinism is a constraint, not a priority that performance may trade against"), line 1977 (section 17.3, what a component may observe); ADR-0085 D8 (line 263); ADR-0074 line 147 (the shared 1 MiB L2, "inferred" there); `am_audio_rpi4.h:55,78` (ring 4,096; target fill 2,304); `main.c:1264, :1535` (the deadline, the throttle); `am_machine.c:1554-1574` (`am_machine_cores_set_class`); `guest.c:1038-1042` and `board_cores.c:303-311, 443-446` (`sw`); `am_pmu_rpi4.h:37-42` (the six events); `R0489 audio_status_window.md` (`late`, `fill_min`). The ARMv8 L2D event numbers (0x16, 0x17) and the Cortex-A72's L2 behaviour are **from the ARM architecture, not from the Authorized Technical Ground Truth** (which covers the Amiga and the MC68000): they are hypothesis-grade and Gate 1 of the instrument must cite the Arm ARM or the Cortex-A72 TRM for them before use.
- **Not done, and why:** the Oracle and the per-line hash on the lazy prototypes (R0545 ran them; this Gate has only the digests); the board cannot be run by me; no host profile of where R0556's 4.5 % went (section 5.5).

## 13. Corrigendum (2026-11-14, R0558 follow-up, after his "R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì")

1. **Section 3.3 / section 0 item 2: the split of the 14-17 k is not "the rest follows Denise's load".** `evidence/inst_regression.py` fits R0553's K capture (waits counted) as instructions a line = a x work + b x wait: **work IPC 1.71**, wait 0.47 instructions a cycle (72 windows, residual 2 %), and reads R0555's all-P windows where `T_P` > B (no pacing spin):
   - **instructions a line +5 % at t = 30-40 and +13.5 % at t = 300-345** over R0553's work;
   - **IPC 1.51-1.59** against 1.71, about **-8 %**.
   So the 16-23 % rise in cycles is **instructions (5-14 %) and a fall in IPC (about 8 %)**. R0556's +4.5 % (host, section 3.3) explains the forest's instruction rise and about 4.5 of the credits' 13.5; **the other 7 or so is code the serial host cannot show** (the serial machine runs none of the cores queue's code: marks, drains, the `lag` and `pulled` words), not contention. The IPC fall remains unexplained by L1 (L1D refills equal, L1I and mispredicts lower).
2. **Section 3.3's contention hypothesis is weakened by core 1's own counters, already on the board** (the K cell's `ev=`, `[CK] ... 1`): Denise makes about **26 L2D refills and 300 bus accesses a replay** against core 0's 153 L1D refills a line. A bandwidth or capacity effect of *that* traffic on core 0 is implausible; coherence stalls on shared words and the queue's code paths are open. This changes what S3 is for (A3.3): it reads the **whole of Denise's presence** on core 0 (code path, coherence, traffic) and S3b separates the record traffic.
3. **Section 12's caveat on the Arm event numbers is withdrawn:** the numbers are in the repository from primary sources: Cortex-A72 TRM r0p3 Table 11-24 (`releases/R0460_Image_Layout_Policy/docs/sources/a72_trm_r0p3_pmu_events.txt`: `L2D_CACHE` 0x16, `L2D_CACHE_REFILL` 0x17, `L2D_CACHE_WB` 0x18, `BUS_ACCESS` 0x19) and DDI 0487 M.d D14.1 (`releases/R0540_Cores_Allocation/docs/sources/ddi0487_md_d14_1_pmu_event_numbers.txt`), the pairing by order in an extraction (as those releases recorded); core 1's worker already programs them (`am_pmu_rpi4.h:170-175`).
4. **Section 6 and 5.2: the new evidence from R0557's sitting.** The credits (t = 305-350), drawn whole, are now **29-101 ms behind at `ratio=100`** (the lead falls about 1.7 ms a second; 3,972 late fields in the run), where R0555 sat 1-3.5 ms behind with no drift. A 5 ms lead does **not** cover them: a lead is a buffer, and a mean 0.2 % over the line uses it up in about 3 s. The lead alone clears 16 of R0557's 34 late windows (the table in `releases/R0558_Spooky_Core0/docs/adr_lead_draft.md`); the credits, t = 30-50 and t = 120 need core 0's speed. **Section 5.7's "the honest plan is rows 2 and 3 together" stands, with the weight on row 2**; and the credits need only a few percent, which the lazy audio's host -11 % (board estimate 6-11 %) would give.


## 14. Corrigendum (2026-11-14, after the blind Gate 2 of the governor lead, `releases/R0558_Spooky_Core0/docs/gate2_lead_review_1.md`)

Section 5.2, section 6 and section 11 Q3 are **corrected**:
1. **The lead is not "the only item here that can make `late` zero".** Its throttle exit `D_k - L` makes every field complete exactly `L` earlier once established, so `late'` is today's count of fields with `lead < -L`: **in steady state it is the same as counting only the fields more than 5 ms late**, which an instrument can print with no change to the governor (algebra, simulation with 0 mismatches in 2,000 runs, and R0557's capture: `adr_lead_draft.md`, `evidence/lead_equivalence_sim.py`).
2. **It does not "cost 5 ms of latency"** (section 11 Q3, the Italian L-Q3) **and the picture does not lead the sound by up to 5 ms in steady state** (section 5.2): the controller servos the raw queue fill, so after the lead builds the sound is earlier too; the only physical effect is a transient after each re-prime (277 pairs, +0.27 % pitch, tau 1.85 s). Input latency in wall time is unchanged on average (the stamp is line-granular), not "+ `L`" (section 5.2) and not "lower".
3. **"Rule L unchanged in words" was misleading**: reading `late` with a lead relaxes what `late = 0` certifies, exactly as restating it ("more than 5 ms late") would; and 5 ms has no source (a 3.5 ms steady offset at `ratio=100` is the only floor). His Q3 a was answered on these premises; the question has been put to him again.
4. Counts: R0557 has **33** late windows (t = 30-50 is five), not 34; the 16 that "clear" are the windows whose `lead_min_us` is at or above -5,000.

## 15. Corrigendum (2026-11-14, after the blind Gate 2 review 2 of ADR-0085 A3)

**S2 (section 9, section 11 Q7, section 0 item 4.1) is withdrawn.** Its premise, "the flip core takes presentation off core 0", is false (ADR-0084 Q1 a and D4.3, ADR-0083 D3: the draw stays on core 0 in every image); my Gate 0 section 9 repeated it, as did A3 revisions 1-2 and the Italian questions. The sitting that remains is **S1 and S1+S3a (two boots), with S3b and a second S1 conditional** (`releases/R0558_Spooky_Core0/docs/adr_0085_a3.md` rev 3); R0557-BOARD's four rows join the visit (six boots minimum, eight maximum). Section 9's "S1+S2+S3, about 25 minutes of boots" and Q7's recommendation are superseded by that count.

## 16. Superseded by his answers (2026-11-14, *"R0558: L1 c0, L2 5, A3 a"*)

- **A3 is narrowed to S1 and ratified for S1.** S2 (section 15) and **S3** (the Denise-drained image; section 9's S3 rows, section 5.3's use of it) are **withdrawn**: his answer; S3's reading rule was blocked three times by blind review; and section 13 shows core 0's rise is instructions and IPC, so "less cross-core traffic" (section 5.3) is no longer decided by S3. Section 5.3 and the 5.7 table's row 4 stay as inferences, unmeasured.
- **Rule L is restated as a reading rule** (L1 c0, L2 5): in every 5 s window `lead_min_us >= -5000`, `ratio=100`, `throttled=0`, and his ear; the strict `late` stays printed. **No governor lead and no firmware** (section 14's equivalence is why). Section 5.2 and section 11 Q3 are superseded. Reading of the two Spooky captures: `releases/R0558_Spooky_Core0/docs/readings/rule_l_*.txt` (R0555: 6 of 76 windows fail, all on `lead_min_us`; R0557: 17 of 74, all on `lead_min_us`).

