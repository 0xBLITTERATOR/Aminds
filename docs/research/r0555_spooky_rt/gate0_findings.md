# R0555 Gate 0 — findings (research, Roadmap §6)

**Model:** Opus 5.5, the session in force.

**Base:** `main` at `f2b112bf` (R0553 and R0554 frozen), merged into `r0555-gate0`.

## F1 — No title in scope reads CLXDAT. Denise's only CPU-visible output is never read.

*(Annotation, 2026-11-08, Gate 2 attempt 2 B-1: the heading's "in scope" is wider than the evidence. The counts cover the three acceptance titles and *Spooky Town*, the four titles below; other titles in Roadmap scope may read `CLXDAT`.)*

**The fact the design rests on [read].** `src/machine/am_chipset.c:3044-3050`, `am_chipset_custom_read_effect`: *"CLXDAT IS THE ONE CPU-READABLE OUTPUT OF THE DENISE PIPELINE (F-DD1)"*. Every custom read, byte or word, reaches that path (`am_memory.c:485`). Everything else Denise produces goes to presentation, which the cores schedule already waits for once a field, at the wrap (ADR-0080 D7.4).

**The probe.** It is a research build, a scratch patch that is not committed in `src/`; the patch is `evidence/clxr_probe.patch` and `evidence/r0555_clxr.c`. It prints the record's frame and vpos at every CPU read of CLXDAT. It runs `refexport_new` on the machine tree at `f2b112bf` plus the probe.
- **Positive control:** `test_denise_sprites` (machine tree) prints `CLXR 0 0`, its one CLXDAT read. The probe is live, and `nm` shows `r0555_clxr` defined and called.
- **The probe changes no output:** the *Spooky Town* rows are `cmp`-identical to R0553 Gate 3's serial run.

| title | fields | CLXDAT reads |
|---|---|---|
| *Spooky Town* | 18,500 | **0** |
| *State of the Art* | 12,800 | **0** |
| *Capricorn One* | 12,000 | **0** |
| *Workbench 1.3* | 6,000 | **0** |

[measured]

## F2 — What the per-line wait costs, and what a field-granular Denise would leave

**Today (ADR-0080 D8.3)** core 0 waits at every step's boundary merge for `replayed_serial >= S+k-2`, so Denise can never be more than about two lines behind. R0553's K reading on *Spooky Town* shows the cost: in the 19 late windows `T_P ≈ D_1 + 9-10 k`, with `W_P` / `T_P` 16-23 %.

**If core 0 waited for Denise only at a CLXDAT read, at the field's end (the wrap wait) and on a full queue,** the cores form a two-stage pipeline over a field.
- The field's time is about max(Σ O, Σ D) plus one line of the other stage.
- **The model, from R0553's K windows** (5 s windows, per-line averages): `T` ≈ max(`O_P`, `D_1`) per line.
  - In the worst *Spooky Town* window this is 91,979 cycles, **95.4 % of B**.
  - Every one of the 70 valid windows falls under B. Today 19 do not.
  - [computed, model: it ignores the hand-off's per-record overhead, which `D_1` already contains as Denise's own work, and the intra-field distribution beyond its sum.]
- **The lag stays small.** In the worst window Denise falls behind by about (`D_1` − `O_P`) / `D_1` × 312 ≈ 45-50 lines a field, recovered at the wrap. That is well inside today's pool of 256 records (`AM_DEN_POOL`), so `fq` would not fire [computed].
- **The margin is thin.** 95.4 % is under B but not under the proposed 0.95 B target. A second gain (the board split, compiler flags, SIMD) would still be wanted for margin.

## F3 — What it would change (the rules), and what not

**Unchanged:**
- the bus process;
- Denise's arithmetic;
- every output: frames and audio, so the Oracle against the Frozen Reference stays at epsilon = 0;
- what a program reads from CLXDAT, which the read itself would synchronise.

**Changed:** *when* the collision bits are merged into the machine's state.
- Manifest v2.1 §17.3 with Erratum E1 places Denise's collision bits into barrier N+1.
- ADR-0066 D4 and ADR-0068 D1 define the merge at every step's boundary.
- ADR-0080 D8.3 defines the wait.
- The barrier hash and the "barrier groups equal between the serial and the cores schedule" proof (R0541 onwards) would have to be restated: the state at a barrier would differ while the observations stay identical, so either the merged mask leaves the hash, or the merge becomes lazy on both schedules.

**This is architecture and Manifest content (§6.3): his decision, then an ADR and a blind Gate 2.**

## Next

1. **Put F1-F3 to him as the scope question,** in Italian.
2. If he says yes, the ADR. Before it:
   - read every reader of `clxdat` and `clx_merged` (the hash, the merge, the reset filter, the snapshot);
   - read the Manifest's §17.3 and E1 text exactly;
   - prototype the lazy merge on the host, with the Oracle and the barrier proof restated;
   - then the K reading on the board.

## F4 — The host prototype of the lazy merge (after his "R0555: Q1 c; Q2 a.")

**The prototype** is `evidence/lazy_prototype.patch`: scratch, behind `R0555_LAZY`, not committed in `src/`.
- At the step's boundary `machine_merge` records the merge's `S+k-2` and does not merge. The serial schedule still replays there; the cores schedule does not wait.
- At a CLXDAT read, a hook runs the unchanged merge body with that recorded bound: the wait to it, the accumulators, the reset filter and Erratum E1's OR.
- The hook is a function pointer in `am_chipset_t`. That is a prototype shortcut: it makes `test_denise_sprites`' "two machines byte-identical" check fail, because the pointers differ. The design will not keep it.

**What it reads** (`evidence/lazy_oracle_spooky.out`, `evidence/lazy_oracle_cores.out`):
- **Exactness holds everywhere.**
  - *Spooky Town*, 18,500 fields: frames and audio of the serial and the cores runs VERDICT PASS against the Frozen Reference. Serial and cores SAME on manifest, rows, audio and barriers, and identical across two delay seeds.
  - **Manifest, rows and audio are byte-identical to the R0553 machine's.**
  - The three acceptance titles: serial and cores SAME, and their F lines equal the committed goldens line by line (no golden changes). The `/KBRST` case SAME.
  - The barrier files differ from the pre-R0555 machine's, as F3 expects: the merged mask is no longer ORed in at every boundary.
- **The merge waits are gone:** `mw 0` on every cores run, against thousands before.
- **The queue now waits instead, under the test's injected delays.** `fqw` is 239-818 a run. The cores Oracle injects worker delays of up to 10 ms (D10.6 (c)); with the per-line wait gone, nothing bounds Denise's lag but the 256-record pool, so during a 10 ms delay the pool fills and core 0 waits at `fq`.
  - That is the designed backpressure, and it is correct.
  - It contradicts ADR-0080 D11 (5) ("fqw = 0"), which the oracle scripts assert. So the scripts FAIL on that check alone.
  - The rule must be restated by the ADR. The board, with no injected delay, is modelled at a lag of about 50 lines (F2).

## F5 — The board images for the research sitting

Built from this worktree with `-DCMAKE_C_FLAGS=-DR0555_LAZY=1`. The ELF carries `r0555_clx_sync`, and `check_rpi4_boot_image.sh` passes on both (41 PASS).

| image | options | sha256 |
|---|---|---|
| `kernel8-r0555-klazy-spooky.img` | the K instrument (`AMINDS_SMP_CORES` + `AMINDS_CORES_K`, VSYNC OFF), *Spooky Town* | `fc00ad58…` |
| `kernel8-r0555-flazy-spooky.img` | the shipped configuration (flip core and cut ON), *Spooky Town* | in `SHA256SUMS` |

Both are research images and never shipped.

## F6 — The board refutes F2's model. The lazy merge moves the wait; it does not remove it.

**The sitting** (2026-11-08, `evidence/sitting_2026-11-08/`). His words: *"1. Si; 2.SI."* That is: the firmware is the same, and **the crackles are still there**.

**The F image with the prototype:** 22 of 72 windows with `ratio < 100`, minimum 93, against 22 and 94 with R0553. Unchanged.

**The K image with the prototype** (`rule_k_lazy.out`, R0552's reader): 69 valid windows in t = 15-365; `D_1 > B` in 0; **`T_P > B` in 19**, the same as R0553; the largest `T_P` is 103,379.

**Why** (the `[CK]` P lines, t = 145):

| | `mw` (merge) | `ww` (wrap) |
|---|---|---|
| R0553 | 25,380 waits, 26,988,402 ticks | 287,860 ticks |
| prototype | **0** | **29,979,642 ticks** |

Core 0's wait is the same size. It is now taken at the field's end instead of at every line: `T_P − O_P` = 24.7 k cycles a line in both.

**F2's error, stated.** F2 assumed that Denise's elapsed time per line is `D_1`, her busy cycles per replay, so that a field would take max(Σ O, Σ D). The board says otherwise. In the late windows Denise is never idle, yet her elapsed time per line equals `T_P` ≈ 101-103 k, while `D_1` is 91-92 k. **About 10 k cycles a line on core 1 lie outside the busy bracket**, and they are on her critical path. So the bound is Denise's throughput: busy plus that overhead. It was never the per-line coupling, which only decided where core 0 waits.

**Consequences:**
1. **The lazy merge alone gives no gain on the board.** It is exact, and it removes a coupling, but the target is not reached. A Manifest and ADR change with no measured gain is not worth proposing (§6.5's spirit: the smallest correct change). The question goes back to him.
2. **The target needs Denise's per-line elapsed time at or below 0.95 B = 91.6 k, from about 102 k: −10 %.** The parts are:
   - (a) the about 10 k outside the bracket: unknown, and the first thing to measure (worker loop, record pickup, cache traffic between the cores, the row copy, the K instrument's own cost);
   - (b) `D_1` itself: playfield, colour, collision and emit, split on the board (R-COLL-BOARD);
   - (c) compiler flags (R-CORES-NOLTO, R-CORES-INSTR).
3. **The prototype stays in the evidence** as a measured negative result.

## F7 — F6's cause was wrong. The 10 k is Denise's idle time, forced by the field-end wait. Removing that wait is the lever.

**What was done** (research, no `src/` change). A host line profile: `evidence/lineprof.patch` (scratch, behind `R0555_LINEPROF`) stamps each line's close and times each Denise replay in `refexport_new`. *Spooky Town* ran to field 16,200 (`lp.txt`, not committed: 194 MB, sha256 in `evidence/lp_sim_r0553.out`). `evidence/lp_sim.py` replays the two-core chain from those per-line costs.
- **The shape comes from the host, the level from the board.** Per 5 s window, core 0's and Denise's host costs are scaled so their means equal the board's `O_P` and `D_1` (R0553's `rule_k_spooky.out`). That is an assumption [stated, not measured]: the host's per-line *shape* stands for the board's.
- No overhead term is added (wake latency 0). A 3,000-cycle wake changes the shipped schedule's figure by 0.2 %.

**The model reproduces both board readings** (`evidence/lp_sim_r0553.out`):

| t | R0553 board `T_P` | simulated (shipped schedule) | lazy prototype, board `T_P` | simulated (lazy) |
|---|---|---|---|---|
| 105 | 83,012 | 84,033 | 82,233 | 81,516 |
| 145 | 100,323 | 101,677 | 101,798 | 99,318 |
| 190 | 100,936 | 103,574 | 101,161 | 98,898 |
| 230 | 100,177 | 101,875 | 99,805 | 97,905 |
| 320 | 101,721 | 102,355 | 103,301 | 101,980 |

- The waits are reproduced too: merge 23.6 k a line simulated against 22.5 k on the board (t = 145, shipped); field-end 21.5 k against 24.7 k (lazy).
- So are Denise's sleeps: 69 a field simulated against the board's `wk` = 6,925 / 108 = 64 (shipped), and 43 against 6,133 / 108 = 57 (lazy).
- **The agreement is within −2.5 % to +2.6 %, with busy costs only.**

**F6's error, stated.**
- F6 said Denise "is never idle" in the late windows and that "about 10 k cycles a line on core 1 lie outside the busy bracket". The board's own `wk` counter contradicted the first claim: 57-64 sleeps a field.
- The simulation needs no outside-the-bracket cost to reach the board's `T_P`. **The 10 k is Denise's idle time.**
- **The mechanism** [simulated]:
  - At each field's end core 0 waits for Denise (D7.4).
  - Then both start the next field together. Denise must wait for core 0 to produce lines, and the field's first lines are light for her, so she sleeps.
  - In the display lines she is heavier than core 0, falls behind, and core 0 waits for her again at the field's end.
- The field-end wait is what F2 left in place ("at the field's end (the wrap wait)") and what the prototype kept. F2's own caveat named the gap: it ignored "the intra-field distribution beyond its sum".

**What each path gives** (simulated; worst of t = 145, 190 and 320; B = 96,450):

| path | `T_P` / B |
|---|---|
| today (per-line wait + field-end wait) | 105.4-107.4 % |
| the lazy merge (field-end wait only) | 102.5-105.7 % |
| **no field-end wait either: Denise up to N lines behind, core 0 waits only on a full pool** | **91.6-95.1 %** (N = 64 to 256) |
| that, with N = 32 | up to 98.1 % |
| Denise 15 % faster, today's schedule | 92.5-94.3 % |
| Denise 10 % faster, today's schedule | 97.0-98.6 % |
| Denise 5 % faster, no field-end wait | 87.0-90.4 % |

- **Without the field-end wait, `T_P` ≈ max(`O_P`, `D_1`):** Denise is never idle, and core 0 waits only when she is 64+ lines behind. The worst window is then bounded by `D_1`: 92.0 k on the board (t = 145), **95.4 % of B**. That meets the bar but not the 0.95 B margin (Q2 a).
- The model reads 1-2.5 % low on the lazy schedule, which has the same field-end-free middle. So the board could read up to about 97-98 % [inferred].
- **"Denise faster" alone needs about −15 % of `D_1` on the board**, to reach 0.95 B with today's schedule. G4-1 warns that host gains do not carry to the board.
- **Lag and latency.** A pool of 64 records suffices. Denise is then at most 64 lines (about 4 ms) behind core 0, and only in the stretches where she is the slower stage. The presented field completes at most that much later. Not a whole field.

**What it would change** (F3's rules plus one):
- the merge's per-line wait goes, and CLXDAT reads wait instead (F4, exact on the host);
- **the field-end wait (ADR-0080 D7.4) goes as well**. The field's last rows reach the presentation log when Denise replays them, not in the step that wraps. Core 0 is bounded by the pool (`fq`), which ADR-0080 D11 (5)'s "fqw = 0" must then allow (F4).
- Manifest §17.3 ("one line behind") and ADR-0066, ADR-0068 and ADR-0080 are amended. This is his decision (§6.3).

**Consequence.** His "R0555: sì, Denise più veloce." answered F6, and F6's cause was wrong. The question goes back to him with F7.

## F8 — The host prototype of path (a): no per-line wait and no field-end wait. Exact. (After his "R0555: a".)

**The prototype** is `evidence/nowrap_prototype.patch`: scratch, behind `R0555_LAZY` and `R0555_NOWRAP`, not committed in `src/`. It is F4's lazy merge plus:
- **No field-end wait.** `am_bus_cores_step_end` no longer waits at the wrap (ADR-0080 D7.4).
- **The drain delivers step groups once Denise has replayed them.** Each step's end records a mark: the samples logged so far, and the rows through the step's last close (`den_serial - 1`). `am_bus_present` delivers a group (its samples, then its rows) only when `replayed_serial` has reached its close, in step order. Consecutive samples-only groups merge. So the sinks see exactly the serial schedule's sequence, later.
- **One field end per read.** After a group that ends a field, the drain delivers nothing more until the driver has read the field. That is the next `am_machine_line_advance` for a line driver (the exporter), or the next `am_machine_step` for a step driver (the board).
  - Why: on the serial schedule the end-of-field step is always the last of its line advance, so the exporter's F line closes exactly there.
  - Without this rule, 4 samples a field moved into the earlier field. That was found on the host, and is fixed by this rule.
- **The marks live in `am_bus.c`** (4,096 entries, one machine per process), so `am_machine_t` keeps its pinned size (`main.c`'s static assert, `mmu.h`).
- **Two exporter changes, cores build only** (`tools/refexport/refexport.c`):
  - the scripted events follow the watch's FIELD, the bus's wrap counter (ADR-0069 D6's driver-independent field, which the keyboard tick and the pointer hook already follow), instead of the presented field count;
  - a field end delivered by the `/KBRST` reset's drain is read before the next advance.

**What it reads** (`evidence/nowrap_oracle_three.out`, `evidence/nowrap_oracle_spooky.out`, the patch as built for the board):
- **Exactness holds everywhere.**
  - *Spooky Town* (18,500 fields) and the three acceptance titles: frames and audio of the cores runs VERDICT PASS against the Frozen Reference.
  - Rows and raw audio are SAME, serial against cores.
  - Every F line of the three titles equals the committed golden line by line.
  - The `/KBRST` case: rows, audio, F lines and E lines SAME.
- **Core 0 no longer waits at the merge or at the field's end:** `mw 0` and `ww 0` on every cores run.
- **What differs, and why** (both are consequences of the designed lag, not divergences):
  - the barrier streams are byte-identical up to the serial run's end, but the cores runs are up to 151 lines longer. At the stop, core 0 has run ahead while Denise delivered the last field. The manifest's `barriers`/`writes` line differs for the same reason. The `/KBRST` manifest also writes its E and F lines in another interleaving, with the same content.
  - `fqw` is non-zero under the test's injected 10 ms delays: the pool's backpressure (F4).
- **So these Oracle rules must be restated by the ADR:**
  - (1) manifest and barrier identity becomes: F and E lines as separate streams, and the barrier prefix through the serial run's count;
  - (3) and (5): barriers compared on the common prefix;
  - (6): `fqw = 0` and `ww = F lines`.
- **A disk-full episode, recorded.** One rerun was invalid: my scratch outputs filled the host disk (100 %). Those directories were deleted and the run repeated. The evidence above is the repeat.

**The board images** (`evidence/build_nowrap_images.sh`, *Spooky Town*; research only, never shipped; 41 boot-image checks PASS each):

| image | options | sha256 |
|---|---|---|
| `kernel8-r0555-knowrap-spooky.img` | the K instrument | `ac2e2b83c706bc0d3564306f389b1765fed15fb14d243c736763e3231fcf662d` |
| `kernel8-r0555-fnowrap-spooky.img` | the shipped configuration | `d7e3fc0c286ebc21757b404567711c66dc00c1fc749e5eda1113d7a3e2ca89dc` |

- The first build passed the diskette as a full path. The board refused the load (`storage: load refused argument`), and Kickstart waited for a disk. That boot is kept as `evidence/sitting_2026-11-08b/r0555_knowrap_spooky_INVALID-disk-path.log`: my error, not counted against the sitting's one repeat.
- The script now passes the name and checks the banner.
- The run sheet: `evidence/run_sheet_nowrap_it.md`, with the prediction written before the sitting.

## F9 — The board reads path (a): real time reached on the F image; on K the waits are gone, but the prototype cost core 0 up to 31 % more instructions. Fixed.

**The sitting** (2026-11-08, `evidence/sitting_2026-11-08b/`; images `r0555-knowrap` `ac2e2b83…` and `r0555-fnowrap` `d7e3fc0c…`). His words, verbatim:
- *"Ho eseguito entrambi i kernel. Nella f: nessun crepitio, L'immagine è più gluida; restano i buchi e gli sfondi con artefatti"*
- to the two questions: *"1. Si, 2. Si sono i soliti difetti video individuati dalle prime esecuzioni."*

That is: the firmware is unchanged, and the video defects pre-exist (his account). They are noted beside R-SPOOKY-CREDITS, not mapped onto it.

**The F image:**
- `ratio=100` in **every** status window after t=30: 0 of 75 below, against 21 (minimum 94) with R0553;
- `throttled` 0;
- no crackles (his ear).

**His target, *Spooky Town* always at 100 %, is met on the board** by the shipped configuration plus the prototype.

**The K image** (`rule_k_nowrap.out`): 76 valid windows; `W_P` ≈ 0 everywhere (`ww` = `mw` = `fq` = 0).
- The worst `T_P` falls from 102,149 to 97,840.
- But **`T_P > B` in 11 windows** (t = 300-345, labelled "core 0 over"), and above 0.95 B in 18.

**Why:** `O_P` rose in **every** window, including those with no wait before.
- +18 k a line in the heavy windows;
- +10-13 k at t = 265-280 and 375-385, where Denise is almost idle;
- core 0's instruction count at t = 380: 2.68 G → 3.51 G (+31 %).

**So it was code on core 0, not memory and not Denise.**

**The cause, counted on the host** (debug counters, *Spooky Town* 18,500 fields):
- The machine takes 122.8 steps a line.
- The prototype pushed a mark on 58 of them: when Denise was caught up, the drain emptied the ring at every step, so samples-only groups could not merge.
- Each push then cost a drain iteration with atomic reads of Denise's counters.
- The host's wall time did not show it (89-91 s against 89-90 s for the unmodified machine).

**The fix** (in `evidence/nowrap_prototype.patch`):
- with nothing waiting and no new close, no mark is pushed, and the drain delivers the step's samples directly;
- `replayed_serial` is reread only when a group's close exceeds the last value read;
- the rows are collected only for a group that has new ones.

Marks pushed fall from 58 to 1.94 a line.

**Exactness after the fix** (`evidence/nowrap_oracle_three.out`, `evidence/nowrap_oracle_spooky.out`, rerun on this code): the same as F8. Frames and audio PASS on the four titles; rows and audio SAME; goldens equal; `/KBRST` clean; barrier prefixes identical. Only the declared run-tail and counter rules read FAIL.

**The next images:** `r0555-knowrap2` (`620ffdc6…`) and `r0555-fnowrap2` (`8ceae8a5…`), to measure the margin.

## F10 — knowrap2/fnowrap2: the light windows' cost is gone. K cannot measure path (a): its P → S switch drains Denise inside the P interval, an uncounted field-end wait.

**The sitting** (`evidence/sitting_2026-11-08c/`). His words: *"OK fatto"*.
- **F** (`r0555-fnowrap2`): `ratio=100` in every window after t=30 (0 of 76 below), `throttled` 0.
- **K** (`r0555-knowrap2`, `rule_k_nowrap2.out`):
  - In the light windows `O_P` is back near R0553's figures: t = 380, 49,940 against 46,852; it was 59,709 with `r0555-knowrap`.
  - In the heavy windows `T_P` stays about 97 k: t = 305, 97,619, 101.2 %. `T_P ≈ D_1 + 5 k`, with `W_P` = 0. 12 windows read over B.

**Why K reads that.**
- K alternates classes (`k_class_table`, ADR-0079 D5.3: 5 P in 16).
- At each FIELD, `guest.c` calls `am_machine_cores_set_class` before `board_cores_k_field_end` stamps the interval's end. A P → S switch runs `am_bus_cores_drain_switch`, a wait for every record replayed: **inside the ending P interval**.
- That wait is not one of the three K counts (`fq`, `ww` and `mw`; `cores_spin` accumulates time only for those three). So it shows as `O_P`.
- Every P interval is followed by an S one, so in K every P field takes back the field-end wait that path (a) removes.
- With R0553's schedule the wrap wait drained Denise first, so the switch found nothing to wait for. That is why the question never arose before.

**The instrument for path (a):** `r0555-kallp`, the K image with every interval P (`R0555_KALLP`: `board_cores_k_class` returns P). Its reading is declared before its sitting: `evidence/k_allp_reading.py`, the same counters and R0542's grammar, with a window valid iff `throttled` = 0 and the P line counts at least 80 intervals. It was checked equal to R0552's reader on `r0555_knowrap2_spooky.log`'s P figures (t = 145, 305 and 380).
- **Prediction** (F7, simulated): in the heavy windows `T_P` ≈ max(`O_P`, `D_1`), about 92 k (95 %), with `fq` waits possible.
- If it reads otherwise, it is written as read.
- Image sha256: `732cf25566244be25ad8aca2be98fca4c865fc20235783ef8ae8125b4a2e7c75`. knowrap2 and fnowrap2 rebuilt byte-identical: the build is reproducible.

## F11 — Path (a) measured on the board (`r0555-kallp`, every interval P): core 0 never waits for Denise; Denise is the bottleneck at 95.3 % of B; real time holds with no drift.

**The capture** (`evidence/sitting_2026-11-08c/r0555_kallp_spooky.log`, to t=445, FATAL 0, WARNING 0). His words: *"fatto"*.

**The reading** (`rule_k_allp.out`, by `k_allp_reading.py` as declared in F10): 89 valid windows.
- **`T_P` = 96,000 in every window.** That is the real-time line (64 µs at 1.5 GHz), the pacing.
  - With every interval P the machine keeps real time, so the pacing wait falls inside K's interval.
  - With R0552's alternating classes the machine never kept up, so the pacing never showed.
  - So under path (a), K's `T_P` reads the pace, not the margin. That is stated here, not hidden.
- **`W_P` = 0 in every window: no `fq`, `ww` or `mw` wait on the whole run.**
- **The largest lag is 44 lines** (t = 40), against the pool's 256.
- **`D_1` (Denise's busy cycles per line) is at most 91,941** (t = 145): 95.8 % of the real-time line, **95.3 % of B**. As F2 and F7 predicted (95.4 % and 95.1 %).

**The audio windows** (`aw:`, the status lines; the shipped F images and this one):

| capture | windows `ratio<100` (t=30-360) | windows with `late>0` | worst `lead_min_us` | lowest `fill_min` |
|---|---|---|---|---|
| R0553 F | 21 | 33 (`late` up to 251) | −2,699,383 (drifting) | 408 |
| fnowrap2 | 0 | 10 (`late` 1-2) | −2,728 | 1,963 |
| kallp | 0 | 14 (`late` 1-4) | −3,259 | 1,949 |

- R0553's lead drifted for whole stretches: the ring nearly emptied, and he heard crackles.
- Under path (a) the lead never drifts. A few single fields come 1-3 ms late in the heaviest stretches and are recovered at once: the ring stays near 2,000.
- His ear twice: *"nessun crepitio"*.

**Conclusion of the research:**
- Path (a) meets his target on the board (*Spooky Town* always at 100 %, no crackles), exactly (F8, F9).
- **The margin:** on average it is about 4-5 % (Denise at 95.3 % of B in the worst window). The single heaviest fields are at the edge (late by 1-3 ms, absorbed by the ring).
- Q2 a's 0.95 B is therefore **not** met by path (a) alone. The second release of his Q1 c (a Denise speed gain) is what would give it.

**Next:** Gate 1 for the change itself: the Manifest §17.3 amendment and the ADR amendments (0066, 0068, 0069, 0080, and the Oracle rules F8 names). Then the blind Gate 2 and his ratification, before any `src/` change.

## F12 — A presentation regression on the F images: the cut's buffers published a field late; ten times R0553's dropped and repeated fields. Fixed in the prototype; to be read on the board.

**What the counters say** (the F captures' status lines, which F9 did not read: my omission):

| capture | `cdrop` at t=315 | `frep` at t=315 | `fdrop` | `mix` |
|---|---|---|---|---|
| R0553 F | 345 | 503 | 147 | 0 |
| fnowrap2 | 3,347 | 3,587 | 327 | 0 |

- With the prototype, about 57 cuts a 5 s window find no free buffer (`cdrop`, ADR-0084 D4.3: "none is free and the field is dropped"), against about 5 with R0553. In light windows too.
- Repeated frames (`frep`) run at about 22 % of the flips.
- His ear did not report it (*"nessun crepitio, tutto come prima"*; earlier *"L'immagine è più gluida"*). It is a regression all the same, and it is recorded.

**Why.**
- In the shipped configuration (ADR-0084 D6, the cut at the marker), `ks_cut` runs at the marker, from the drain (`on_frame`). It closes D, and the governor's `am_fb_rpi4_fc_publish_closing` runs at core 0's FIELD hook (`gov_present_gated`'s `AM_CORES_FLIP_CUT` branch, `main.c`).
- ADR-0072 D8 rests on "every FIELD step has drained a marker".
- Under path (a) Denise is at least one line behind when core 0 wraps, so the marker, and the cut, come **after** core 0's FIELD hook.
- The closed buffers then wait a whole field for the next hook, are held meanwhile, and the next cut finds none free.
- The not-started paths (no flip core) would read a stale parity at the hook for an interlaced title. Those paths are the instrument images', not the shipped one; recorded for the ADR.

**The prototype's fix** (`main.c` `ks_boundary`, behind `R0555_NOWRAP` and `AM_CORES_FLIP_CUT`; in `evidence/nowrap_prototype.patch`):
- at every line boundary that does not close a field, `am_fb_rpi4_fc_publish_closing` runs (a no-op when nothing is closing);
- so the cut's buffers are published at the first line boundary after the cut;
- the FIELD hook's publication stays (a no-op when already published).

**The images:**
- `r0555-fnowrap3` (*Spooky Town*, `af5be59e…`);
- `r0555-fnowrap3c` (*Capricorn One*, interlaced at t = 45-72, `3553d1f9…`; the parity under path (a)).

**Read before the sitting** (the rule):
- `cdrop`, `frep` and `fdrop` per 5 s window, against R0553's F captures of the same titles: within R0553's range, or the fix has not worked;
- `mix` 0;
- `ratio=100` after t=30;
- his eye on *Capricorn One*'s interlaced stretch (t = 45-75) and on both titles' picture.

## F13 — F12's fix read on the board (2026-11-08, sitting d)

**The sitting:** `r0555-fnowrap3` (*Spooky Town*, to t = 380) and `r0555-fnowrap3c` (*Capricorn One*, to t = 250). Captures, hashes, his words and the counter table: `evidence/sitting_2026-11-08d/` (`f13_counters.out`).

**Clean on both titles:**
- the banners are right;
- `throttled` = 0 in every window;
- no `FATAL` or `WARNING`; `refused` and `torn` = 0;
- `mix` = 0, `late` = 0;
- `ratio` = 100 in every window after t = 30.

**His words** (verbatim in `statement_words_verbatim.txt`):
- *Spooky Town*: "niente crepitii e l'immagine era come al solito";
- *Capricorn One*'s interlaced stretch: "è tutto com eprima".
- His *Capricorn One* line on picture and sound repeats the question's own words, question mark included ("immagine e suono come al solito?"). It is not read as an answer: asked again. His answer, asked again: "Capricorn One: immagine e suono come al solito, come prima".

**The rule written before the sitting** was `cdrop`, `frep` and `fdrop` within R0553's range on the same titles. The range is taken from the four shipped-equivalent F captures of *Capricorn One* (R0546, R0549, R0551, R0553).

| | R0553 (or the range) | fnowrap3 |
|---|---|---|
| *Spooky Town* t=380 `cdrop` / `frep` / `fdrop` | 553 / 633 / 122 | **421 / 424 / 56** |
| *Capricorn One* t=250 `cdrop` | 227 – 245 | **404** |
| *Capricorn One* t=250 `frep` | 1,123 – 1,155 | **1,234** |
| *Capricorn One* t=250 `fdrop` | 179 – 206 | 135 |

**The verdict, by the rule:**
- *Spooky Town*: the fix works, and the counters are below R0553's.
- *Capricorn One*: **the fix is not sufficient**. `cdrop` is about 1.7 times the range's top, and `frep` is 7 % above it.
- The interlaced stretch's `frep` rate (125 per 5 s) is the same in every capture. It is interlace's structural repeat, not a difference.

**What the capture shows; the cause is a hypothesis, not proved:**
- The frame reaches the screen older: `fage` minimum about 13–14 ms, against 7–10 ms.
- The presentation queue peaks at 20 steps, against 3 (`pres_peak` 2/20 against 2/3).
- The hypothesis: under path (a), the publication follows the cut by up to the lag, while core 2's target keeps its fixed phase (`phi = -6112`, ADR-0084). So some publications miss their vsync. Then the previous frame repeats (`frep`), and the next cut finds no free buffer (`cdrop`).
- *Spooky Town*'s R0553 baseline already carried Denise's lateness, which is why its comparison is favourable and *Capricorn One*'s is not.

**Carried to the design (ADR-0085), not to another research sitting now:**
- the presentation's phase reference must account for path (a)'s lag;
- Gate 4's acceptance carries the criterion "`cdrop`, `frep` within the shipped range on *Capricorn One*, *Spooky Town* not above R0553's".

**F13, a post hoc reading.** It was done after the verdict, and it does not change the verdict or the rule. Table: `evidence/sitting_2026-11-08d/f13_lost_rep_intervals.out`.
- `cdrop` and `fdrop` both count a field that never reaches the screen. `cdrop` is counted at core 0's cut (no free buffer); `fdrop` is counted at core 2's take (a newer publication supersedes it).
- Their sum ("lost") and `frep` per interval on *Capricorn One*, with the four shipped builds' range then fnowrap3c:

| interval | lost: shipped range | lost: fnowrap3c | `frep`: shipped range | `frep`: fnowrap3c |
|---|---|---|---|---|
| t=0-40 | 54-65 | **91** | 28-45 | **66** |
| t=40-80 | 1-16 | **23** | 747-751 | **768** |
| t=80-125 | 43-59 | **92** | 46-55 | **77** |
| t=125-250 | 290-321 | **333** | 283-311 | **323** |

- Part of the higher `cdrop` is a shift from `fdrop` to `cdrop`: the same field is lost earlier, at the cut.
- What remains is a real excess, concentrated in the first two minutes: about 1.5 times the shipped builds, and +4 % on t=125-250.
- On *Spooky Town* every interval is at or below R0553.
- The mechanism is not established. One capture per build cannot separate path (a)'s effect from run-to-run variation inside an interval.
- His eye saw no difference on either title.
- This is a decision for the ADR's questions: accept the residual as a disclosed difference, or require a mechanism and its measurement before Gate 4. It is not a criterion to be loosened.

**F13, his decision (2026-11-08), verbatim:** *"ok la accetto come differnza dichiarata"*.
- It was given after the explanation in Italian: the residual is about 0.4 more micro-stutters a second, concentrated in t=0-125; option (a) "accettarla come differenza dichiarata", option (b) a mechanism before Gate 4.
- His words take up option (a)'s own wording.
- **Consequence:** R-PRES-F13 stays a disclosed difference. At Gate 4 the counters are recorded and his eye decides. If he sees stutter at that sitting, the matter returns to option (b).
- ADR-0085's Q2 is answered by this. The ADR's text is updated after Gate 2, so that the review reads the revision it was given.
