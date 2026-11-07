# R0552 — SIMD Paths, Gate 0: research record

*Part 1 (2026-11-07): written before the K sitting. Sections 6 and 8 are filled when the sitting and the source investigation return.*

**This record is research**, under `docs/guides/GATE0_RESEARCH_PROTOCOL.md`. It changes no code, no ADR and nothing under `reference/`.

- **Model.** Opus 5.5 (`claude-opus-5-5`), the session in force. The Gate Model Policy's default is Sonnet; this is a recorded deviation under rule 14. `.claude/settings.json` carries a `permissions` block only, so no effort level is configured by any file and none is claimed.
- **Grades** used below: **[read]** (from the code or a committed record, with its place), **[measured]**, **[computed]**, **[inferred]**.

## 1. What this Gate 0 is asked

These come from `SIMD_PATHS_MILESTONE_STATE.md`, "Gate 0 — to do".

- **RQ1.** On the board, in *Spooky Town*'s slow stretches, which core is late, and by how many cycles a line: core 0 (the bus process, Paula, the rest) or core 1 (Denise's replay)?
- **RQ2.** For each of the Roadmap's paths (Denise's planar-to-pixel and palette; Paula's four-channel mix and five-pole filter): where does it run today, what does it cost on the board, and what makes an integer SIMD path exact?
- **RQ3.** What stands between the image and any SIMD instruction today (flags, scans, rows)?
- **RQ4.** R0545, by Q6 (a): its seven questions, brought up to date for Francesco.
- **RQ5.** R-BPU7, by Q7 (a): what the sources say BPU = 7 displays (a research record of its own).
- **RQ6.** The register rows this milestone's first release touches (R-FLIP-SCAN, R-CORES-INSTR, R-CORES-NOLTO, R-SPEED-SPOOKY, G-GIC).

## 2. What is already known

**Spooky Town on the board.** Source: S2's capture, the H image with the flip core off; `docs/research/spooky_town/findings.md`, "F2, read further" [measured].

- In the slow stretches `ratio` reads 81-93.
- Core 0 waits on Denise for 10-20 % of wall time. The waits are merge waits, at the step's end, with about one line of slack (ADR-0080 D8.3).
- Core 0's own work alone is about 91-106 % of real time [computed]: 91-97 in the forest (t ≈ 30-45) and 98 on the credits (t ≈ 300-345).
- `fq` = 0 throughout.
- S1, the shipped image with the flip core on, reads about 3 points higher in the same stretches.

**Capricorn One's heavy phase, for scale.** Source: R0542 sitting (c), the K image; `releases/R0542_Denise_Core1_Board/tests/target/sitting_c/rule_c.out` [measured].

- `T_P` 80,526-80,592 cycles a line.
- Core 1 is busy 46.7-47.2 k cycles per replay, so Denise is about 49 % of a line's budget.
- `T_S`, Denise inline, is 123.6-127.5 k.
- Core 0's merge waits there are almost nil (`mw` 0 or 182 a window).

**The budget.** B = 96,450 cycles, the tripwire's bar (ADR-0077 D4): one PAL line of real time on this A72 at 1.5 GHz [read].

**Paula's output stage.** Source: `releases/R0498_Audio_Output_Filter/docs/board_sitting_2026-09-24/rpo_ladder.md` §3-4 [read, measured there].

- The four-channel mix and five-pole filter run "at every 64th colour clock, whether or not a sink is attached".
- Each invocation costs ≈ 268 ns, ≈ 400 cycles. The record notes that "four hundred cycles for fifteen MACs is not what that arithmetic costs".
- At 3,546,895 cck/s ÷ 64 ≈ 55,420 invocations a second, that is ≈ 22 M cycles a second, **≈ 1.5 % of core 0** [computed]. R0498 measured ≈ 2 % of the stage's baseline.
- **Paula stays on core 0** (ADR-0079 D10, R-PA6) [read]. So this path is a core-0 saving.

**R0545's estimates** for the bus process. Source: `docs/research/r0545_bus_cia/q_domande.md`, introduction [read, estimates there].

- Lazy CIA timers: 1.3-1.9 k cycles a line on the board.
- Lazy audio countdown: 5-8 k cycles a line.
- Both are exact at epsilon = 0 on the three titles on the host, and neither has been measured on the board.
- Together they are of the order of core 0's shortfall on *Spooky Town* (2-9 % of B) [computed; the estimates are Capricorn One's].

## 3. The paths (RQ2)

| path | code | runs on | board cost known | exactness of an integer SIMD path |
|---|---|---|---|---|
| Denise: planar-to-pixel (the shifters, the merge of planes into a colour index), the emit runs | `src/machine/am_denise.c`: `den_shift_cck` `:1183`, `den_emit_run` `:1833`, `den_quiet_run` `:1899`, `den_tick` `:1531` [read] | **core 1**, the replay (R0541-R0543) | per replay, 47 k cycles on *Capricorn One* (R0542 (c)); **not read on *Spooky Town*** (RQ1, the K sitting) | integer bit operations; a lane-wise transcription computes the same integers. Exactness is by construction, and the Oracle at epsilon = 0 confirms it |
| Denise: palette (index to RGB, EHB, HAM) | `am_denise.c`, the emit path [read; the exact function to be named at Gate 1] | core 1 | inside the 47 k | table lookups and integer arithmetic; HAM is sequential within a line (each pixel depends on the previous), so only the non-HAM lookup is lane-parallel [inferred] |
| Paula: four-channel mix and five-pole filter | `src/machine/am_paula.c`: `pa_filter` `:203`, `am_paula_process` `:325` [read] | **core 0** | ≈ 400 cycles × 55,420 a second, ≈ 1.5 % of core 0 (R0498) | Q30 / int64 multiply-accumulate. An integer SIMD path must reproduce the same rounding and widening order. A floating-point path ships only on an exactness argument the Oracle confirms (Roadmap §9B) |

## 4. What stands between the image and SIMD today (RQ3)

1. **`-mgeneral-regs-only` is image-wide.** It is in `add_compile_options` in `src/hal/rpi4/CMakeLists.txt:53` [read]. No translation unit may contain an FP/SIMD instruction, and the compiler may not auto-vectorise.
   - **Any SIMD path first needs that flag lifted for named translation units.** That is a build-architecture decision: an ADR with a blind Gate 2 and his ratification (§6.3).
   - Two mechanisms follow, to be compared at Gate 1:
     - **(A) auto-vectorisation.** Lift the flag for `am_denise.c` and `am_paula.c` with no source change, and measure what `-O3 -mcpu=cortex-a72` does;
     - **(B) hand-written NEON intrinsics** in named functions.
   - (A) is the smallest correct change and should be measured first [inferred].
2. **The FP/SIMD scan.** `tools/check_rpi4_boot_image.sh:101-117` and `tools/rpi4_fpsimd_filter.sh` guarantee that "no FP/SIMD instruction may be in the image" outside the declared FP enables [read]. **R-FLIP-SCAN fires here.** The scan must learn which functions may hold SIMD, so that a stray FP instruction elsewhere is still caught.
3. **Where FP/SIMD runs.** FP/SIMD is enabled on every core (R0535, R0539) [read]. No exception handler saves FP registers. That is safe while `DAIF` stays all 1 on every core and only a fault can enter a handler, which stops the machine (R-SMP-ASYNC, G-GIC) [read: ADR-0084 D14.5]. The first release that unmasks an interrupt would also have to save the FP/SIMD state. That is already R-SMP-ASYNC's trigger.
4. **Host and board share `src/machine`.** On this aarch64 host the same flags apply. An x86 host would need an equivalent or a scalar fallback [inferred]. The Oracle runs on the host.

## 5. The K sitting (RQ1): image, reading rule, protocol (declared before any capture)

**Image.** `kernel8-r0552-k-spooky.img`, sha256 `cd1a624fc6fae173fe249155f0b4323dd73fbce327e7e1717ba49784981cc89a`.

- **How it was built.** From `4114b9ca` by `tests/target/build_k_spooky.sh`, which uses a clean clone in `/home/francesco/aminds-build/r0552-g0/`. The configure prints `R0542 cores: ON, K: ON` and `R0546 flip: OFF`; the banner carries `cores-k=on`, `disk=spooky_town_fixed.adf`. `check_rpi4_boot_image.sh` passes.
- **What it is.** R0542's tripwire instrument, unchanged (ADR-0081 D6, D10): the class switch runs 8 of every 16 fields serial, with Denise inline (S), and 8 parallel (P). The `[CK]` lines carry each class's PMCCNTR cycles and lines, core 0's waits, and core 1's busy cycles per replay.

**The protocol.**
- **K1** (required): one cold boot, *Spooky Town*, to t = 380.
- **K2** (optional): a repeat, for repeatability only.
- The screen need not be watched.
- The K image runs slower than the shipped image, because half its fields are serial. The music will be worse than at S1, and that is expected, not a finding.
- Francesco's words afterwards: the firmware unchanged (`fw-2026-10-06/`, no `armstub*.bin`), and anything unusual (a `FATAL` on the screen, a freeze).

**The reading rule** (`tests/host/k_spooky_reading.py`; recorded, not judged):

- **Validity.** R0542's validity rule is used unchanged, through R0542's own functions (`read_k`, `window`), imported. A window is valid iff:
  - `late == fields`, so the window is unpaced;
  - `throttled` = 0;
  - there are at least 80 counted intervals of each class;
  - the cross-check is ≤ 1e-3.
- **Figures.** For each valid window, in cycles a line:
  - `T_P`, core 0's line in the shipped schedule;
  - `W_P`, core 0's waits on core 1 within it;
  - `O_P = T_P - W_P`, core 0's own work;
  - `D_1`, core 1's busy cycles per replay;
  - `T_S`, Denise inline, for context.
- **Labels.** "core 0 over" iff `O_P > B`; "core 1 over" iff `D_1 > B`; "waits" iff `W_P / T_P >= 5 %`.
- **Self-test.** It runs on R0542's committed capture `sitting_c/c1-k-capricorn.log` and reproduces R0542's own figures (`T_P` 80,591.63, `T_S` 127,311.5, `D_1` 47,176 at t = 185): 6 PASS.
- **What it answers.** For RQ1: in the windows of *Spooky Town*'s slow stretches, `O_P / B` is core 0's share and `D_1 / B` core 1's.
  - SIMD on Denise lowers `D_1`, and with it `W_P`.
  - SIMD on Paula, and R0545's candidates, lower `O_P`.
- **Its limits** [inferred]:
  - The K image has the flip core off, so presentation is inline on core 0. `O_P` therefore includes presentation's 3.9-4.3 k cycles (ADR-0083), which the shipped image moves to core 2.
  - Per-line variation (the merge's one line of slack) is visible only in `tmed`, `tp95` and `tmax` and in the `[CH]` histogram at t = 200, not per line.

## 6. The reading (K1, 2026-11-07)

**The capture.** `tests/target/sitting_k/k1-k-spooky.log`, sha256 `75dee57fbd05ffb98d5513817e2fdb2ec728b79d858210850ca1900e6b4dad0d`, Francesco's K1 (his words: "fatto k1"). The rule's output is `tests/target/sitting_k/rule_k1.out`.

- **The image.** The banner reads `spooky-k [... smp-cores=on cores-k=on disk=spooky_town_fixed.adf]`.
- **The grammar.** PASS; `FATAL` 0, `WARNING` 0; the last status line is at t = 460, past the demo's end (t ≈ 365).
- **Validity.** 90 windows are valid; t = 5 and t = 10 are not (the machine was not late for the whole window). 71 valid windows lie inside the demo (t ≤ 365).
- **K2** was not run, and none is needed.
- **His words on K1** (2026-11-07, as received, with his answers below): *"K1: 1:SI; 2:No. R0552: Q1 confermo; Q2 nessuna seduta a parte; Q3 parcheggiare; Q4 non ora; Q5 non vincola; Q6 sì."* The firmware was the 6 October one (`fw-2026-10-06/`); nothing unusual was seen.

**The figures, inside the demo (71 valid windows, t = 15 to 365).**

| | count or maximum | where |
|---|---|---|
| windows with `T_P > B` (the shipped schedule is late) | 43 of 71 | the slow stretches: t = 30-60, 65-95, 115-125, 140-150, 170-195, 225-240, 300-365 |
| windows with `O_P > B` (core 0's own work over a line) | **0 of 71** | — |
| the largest `O_P` | 84,419 cycles, 87.5 % of B | t = 40 |
| windows with `D_1 > B` (Denise's work over a line) | **30 of 71** | — |
| the largest `D_1` | 110,004 cycles, 114.1 % of B | t = 80 |
| the largest `T_P` | 112,970 cycles, 117.1 % of B | t = 90 |
| windows with `T_P > B` but `D_1 <= B` | 13 | t = 45-60, 115, 140, 190-195, 225-240, 300; there `D_1` is 86-99 % of B |

**What it answers (RQ1).** Recorded, not judged.

- **On *Spooky Town*, core 1 is late, not core 0.**
  - Core 0's own work never exceeds a line (at most 87.5 % of B).
  - Denise's busy cycles exceed a line in 30 windows, by up to 14.1 %.
  - The excess of `T_P` over `O_P` is core 0's waits on core 1: up to 36 % of `T_P` in the demo.
- **The 13 windows where `D_1 <= B` and `T_P > B`** [inferred]: there `D_1` is at 86-99 % of B on average. Core 0 still waits, because the merge allows about one line of slack (ADR-0080 D8.3) and some lines are heavier than the average. So Denise needs margin under B, not only an average under it.
- **For the paths (§3)** [inferred]:
  - SIMD on Denise's planar-to-pixel and palette is the path that acts on what is late.
  - SIMD on Paula and R0545's candidates lower `O_P`, which is not what is late on this title.
  - At the peak, `D_1` must drop by at least 12.3 % (110,004 to 96,450) to fit a line on average, and by more for the per-line margin. How much a NEON planar-to-pixel saves is not measured; that is Gate 1's and its pilot's.
- **For context.** On *Capricorn One*'s heavy phase (R0542 sitting (c), t = 185) `D_1` was 47,176. On *Spooky Town* it reaches 110,004, more than twice that. Why Denise's replay costs more on this title (planes, HAM, Copper writes per line) is not read here.
- **After the demo's end** (t = 375 onwards, the final frame): `T_P` is about 89,900, under B. `O_P` falls to about 46,000; `D_1` stays at about 87,100.

**Its limits** (§5): the flip core is off in the K image, so `O_P` includes presentation's 3.9-4.3 k cycles. In the shipped image that work is on core 2, which only lowers core 0's share further.

## 7. R0545's questions, brought up to date (RQ4)

The questions are those of `docs/research/r0545_bus_cia/q_domande.md` (2026-10-14). What has changed since:

- **Q7** (where to keep the record) is **answered by events**: the record was committed (`68e83619`).
- **Q3** ("worth it now, or parked?") was framed as margin only: "il regolatore tiene comunque tutto a 100". S2's inference (findings.md, F2 read further) suggested that on *Spooky Town* core 0's own work was at or below real time in two stretches. **K1 does not bear that out** (§6): `O_P` is at most 87.5 % of B, with presentation still inline. So on the title that misses real time, R0545's candidates act on the side that is not late, and Q3 is again a question about margin.
  - The gap between the two readings is noted, not explained. S2's H image also carries the board hash on core 0, and `ratio / (1 - wait share)` was stated as an upper bound; the hash's cost is not read here [inferred: it is the likely difference].
- **Q2** (no separate profiling sitting) is partly served by this K sitting, which gives the board baseline for core 0 on the title that needs it.
- **Q1, Q4, Q5 and Q6** stand as written.

They go to Francesco in R0552's question page (`docs/q_domande_it.md`), written after the K reading so that Q3 and Q4 carry the board numbers.

**His answers (2026-11-07, as received):** *"K1: 1:SI; 2:No. R0552: Q1 confermo; Q2 nessuna seduta a parte; Q3 parcheggiare; Q4 non ora; Q5 non vincola; Q6 sì."*

- **Q1.** The reading stands: a release may change how the bus process computes, provided every observation is exact. No erratum.
- **Q2.** No separate profiling sitting.
- **Q3.** R0545's candidates (R-A lazy CIA timers, R-B lazy audio countdown) are **parked**. They are carried as **R-BUS-LAZY** (§9).
- **Q4.** The lazy-CIA pilot is not opened now.
- **Q5.** The refusal of 29 September does not bind these releases; they are judged under v2.1.
- **Q6.** When they are opened, the three comparisons are mandatory: the Oracle at epsilon = 0 on the three titles, the whole-machine hash at every line (`--barrier-groups`) and the bus trace.

## 8. R-BPU7's source investigation (RQ5)

A research record of its own, `docs/research/spooky_town/bpu7_sources.md`. It is investigated against the Authorized Ground Truth (the HRM, local copy `/home/francesco/ahrm_adcd21`) first; WinUAE and vAmiga are hypothesis-grade, pinned. **Written 2026-11-07** (by the `gate-deep-investigation` agent on Fable 5.1; read by this session before commit). In short:

- **The Authorized Ground Truth is silent** on BPU = 7 (node0068 "Value not used", node0092 "not used", node0022 "000-110"). That is exactly what CC-14 and C-DN3 recorded.
- **The hypothesis-grade sources agree on lores.** These are WinUAE `3ce96be0`, vAmiga `f51a6bf9`, the vAmigaTS hardware photograph `invplanes1_A500_ECS.JPG` at `bdbc3798`, and two community write-ups. Agnus fetches 4 planes; Denise treats the value as 6 planes; planes 5 and 6 show the last BPL5DAT and BPL6DAT values written. In hires nothing is fetched or shown, as today.
- **With HOMOD = 1, HAM6 is active** ("HAM7"). This rests on the emulators and on inference; no hardware photograph tests it.
- **The one hardware result** is an ECS-Agnus A500, of unstated Denise, in the EHB case. OCS against ECS is unknown.
- **Nothing changes without his decision.** Whether this meets CC-14 and C-DN3's "hardware result" trigger is his decision (the record's §6.1). The row is in the Reference's residual register.

## 9. The register rows (RQ6)

- **R-FLIP-SCAN:** fires at the first release with SIMD (section 4, item 2). Its Gate 1 widens the scan.
- **R-CORES-INSTR, R-CORES-NOLTO:** their trigger (`T_P` near 90,000) is met on *Spooky Town* by K1 (`T_P` up to 112,970). The bracket's and `-fno-lto`'s cost are read at the first Denise release's Gate 0.
- **R-SPEED-SPOOKY:** split by K1. Core 1 is the late side; core 0 is not (§6).
- **R-BUS-LAZY** (new, by Q3): R0545's candidates, parked. Owner: *SIMD Paths*. Trigger: a title on which core 0's own work `O_P` exceeds B, read after Denise's SIMD path ships; or *State of the Art* asks for the capacity above real time; or Francesco asks. Q1, Q5 and Q6 bind it when it opens.
- **G-GIC, R-SMP-ASYNC:** not fired; no path here unmasks an interrupt (section 4, item 3).
- **R-PA6** (Paula on core 0): unchanged. A Paula SIMD path is a core-0 saving.

## 10. Protocol check (two families)

- **Completeness.** Every item of the state file's Gate 0 list is covered: 1 → sections 5 and 6; 2 → section 3; 3 → section 7; 4 → section 4; 5 → section 8; 6 → section 9.
- **Source weighting.** The paths and flags are read from the code at `4114b9ca`, with line numbers. The costs come from committed board records (R0498, R0542, S2) or are marked as estimates (R0545). No hypothesis-grade source is used in this part.

## 11. Result, and the proposed sequence

**The result of Gate 0.**
- On *Spooky Town* the late side is core 1, Denise's replay: up to 114.1 % of a line. Core 0 is not late: at most 87.5 % (§6).
- R0545's candidates are parked, by Q3 (R-BUS-LAZY).
- R-BPU7's sources are recorded (§8). Whether they meet the Reference's correction trigger is Francesco's decision, put to him on 2026-11-07. No real-hardware OCS capture of the HAM case exists yet.

**The proposed sequence** [proposal]:
- **R0553, Denise's SIMD path.**
  - It opens with an ADR (the next free number): lift `-mgeneral-regs-only` for Denise's translation unit only, and widen the FP/SIMD scan to know where SIMD may be (R-FLIP-SCAN).
  - (A) auto-vectorisation is measured first. (B) NEON intrinsics are used only where (A) does not reach.
  - The evidence: the Oracle at epsilon = 0 on host and board on the acceptance set; the K image on *Spooky Town* and *Capricorn One*, before and after (`D_1`); and the bracket's cost (R-CORES-INSTR).
  - Gate 2 is blind; ratification is Francesco's.
- **Paula's path (the mix and the filter).** Its scope is decided after R0553's reading. It is ≈ 1.5 % of core 0, and core 0 is not the late side. The Roadmap names it, so it is not dropped by this record.

## 12. Freeze

R0552 is frozen on 2026-11-07, after his answers above. Gate 0 is its only gate, as a research release under `GATE0_RESEARCH_PROTOCOL.md`: no `src/`, `include/`, `reference/` or ADR change.
