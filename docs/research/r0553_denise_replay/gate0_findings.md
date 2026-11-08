# R0553 Gate 0 research: where Denise's replay time goes, what auto-vectorisation does, and what an integer NEON form would be

> **Committed 2026-11-08 as a research record** (`docs/research/r0553_denise_replay/`). The paths `out/…` below are in `evidence/` here; the large outputs (rows, manifests) and the build trees stay in `/home/francesco/aminds-build/r0553-g0-out/` and are not committed. The scratch worktree's changes are `evidence/prototype.patch`: prototypes, not code for `src/`. The text is otherwise as the research wrote it; the session checked its source citations (`am_denise.c:956-960`, `:1713-1726`, `:2164`) and the Oracle outputs (16 `VERDICT PASS`, 0 `FAIL`/`DIFFERENT` in each of the two files).


Research under Roadmap §6, done by the session (Opus 5.5) on 2026-11-07/08 for R0553 ("Denise's SIMD path", SIMD Paths milestone). No Gates, no freeze; nothing was committed or pushed. The checkout at `/home/francesco/projects/Aminds` was not touched (it stays clean on `main` at `d6cc763e`). All the work is in the scratch worktree `/home/francesco/aminds-build/r0553-g0-wt` (branch `r0553-g0-research`, from `d6cc763e`), with build trees `/home/francesco/aminds-build/r0553-g0-*` and outputs under `/home/francesco/aminds-build/r0553-g0-out/`. The worktree is left in place, uncommitted.

The ROM and the ADFs were read in place and never copied. Their sha256 prefixes: Kickstart 1.3 `ee05862d8102a084...`, `spooky_town_fixed.adf` `df13516d7e994d8d...`, `Capricorn One (Cydonia).adf` `47d891f17eb474c6...`. No ROM or ADF bytes and no rendered pixels are in this record.

Claim labels: **[measured]** (a run on this host, or a board capture already committed), **[read]** (with file:line, line numbers of `main` at `d6cc763e` unless marked "worktree"), **[computed]** (arithmetic on measured figures), **[inferred]**.

**Host is not board.** This host is an aarch64 Linux VM on Apple silicon (`lscpu`: vendor Apple, 4 cores, 24 MHz CNTVCT) [measured]. Every host figure below is a share or a ratio. Board figures come only from the committed K captures (R0552 K1, R0542 sitting (c)).

---

## 0. Summary

- **Q1.** On *Spooky Town*'s slow stretches the dominant cost of Denise's replay is **the sprite path**, not planar-to-pixel or the palette.
  - In t = 65-95 and t = 355-365, **all eight sprite channels are armed with SPRxDATA = SPRxDATB = 0**, on every line, and no sprite register is written [measured, §1.3].
  - Nothing is ever displayed (0 sprite-present periods). But the sprite quiescence flag `den_spr_quiet` needs "no channel armed" (`src/machine/am_denise.c:1713-1726` [read]), so it never sets.
  - The sprite phase therefore runs on all 908 periods of every line. Because the quiet run needs both flags (`am_denise.c:2164` [read]), **no quiet run happens either**: all 227 colour clocks are ticked period by period, the border included.
  - Host samples: den_sprites is **41-42 % of the replay** in those stretches, against 2 % on *Capricorn One*'s heavy phase [measured, §1.4].
  - A least-squares model of the **board's** D_1 over the exact per-line event counts (114 windows, R² = 0.994) gives **≈ 59,000 of the 110,004 cycles at t = 80 to the sprite path**. Without it, D_1 ≈ 51,000, about *Capricorn One*'s heavy phase (47,176) [computed, §1.5].
  - The "twice" is the sprites, plus the loss of the quiet run. It is not planes (4-5, dual playfield, against 2 and 6 on *Capricorn One*), not HAM (0 HAM clocks), not BPU = 7 (0 clocks in these windows), and not Copper writes (1.6 colour and 0.8 BPLCON writes per line) [measured].
  - The second cost everywhere is **collision**: 15-18 % of the replay on *Spooky Town*'s slow stretches, 36 % on *Capricorn One*'s heavy phase. It sits almost entirely in one loop, the per-bit key update at `am_denise.c:956-960` [measured, read].
- **Q2.** (A) auto-vectorisation does almost nothing on the per-period path.
  - With the board toolchain (GCC 15.2, `-O3 -mcpu=cortex-a72`, with and without `-flto`), the only loops it vectorises are of three kinds:
    - Denise's state initialisation and resets;
    - the 16-key copies of the per-line collision fold and merge;
    - the delayed-load queue copy, and **the quiet run's fill loop** (`den_emit_run`, `:1843`).
  - It vectorises nothing inside den_tick's period loop, den_shift_cck's plane loops, den_colour, den_sprites or den_collide. Each is reported missed ("unsupported control flow", "complicated access pattern", "not profitable", "multiple exits"), or is fully unrolled first and not SLP-vectorised [measured, §2].
  - On the host, (A) is worth **0.8 %** (*Spooky Town* t = 65-95) and **1.9 %** (*Capricorn One* heavy) of the replay's time [measured]. The host compiler vectorises the same loops.
  - A ROM-less board image built with `am_denise.c` alone freed of `-mgeneral-regs-only` keeps SIMD inside Denise's functions only, 719 instructions. As expected, it **fails `check_rpi4_boot_image.sh`'s FP/SIMD scan** (R-FLIP-SCAN) [measured].
- **Q3.** Integer NEON forms are sketched in §3 for the converters, collision, planar-to-pixel, the palette (normal, dual playfield, EHB, and HAM as a 4-step segmented scan) and the emit, each with its exactness argument.
  - Two drop-in NEON prototypes were measured on the host:
    - the eight sprite converters as eight u16 lanes, with a `present == 0` early exit: −23 % of *Spooky Town*'s replay;
    - the collision key update as eight 2×64-bit selects: −12 % / −24 %.
  - **Two scalar changes beat or match them:**
    - visiting only the set bits of `hits`: −18.5 % / −38.5 %;
    - an exact extension of the sprite quiescence predicate: −42.5 % on *Spooky Town*.
  - All four together: **−62.7 % on *Spooky Town* t = 65-95 and −39.6 % on *Capricorn One*'s heavy phase**.
  - The rows equal the shipped machine's, and the Oracle passes against the Frozen Reference on the acceptance set and *Spooky Town* (§3.6).
  - The two scalar changes alone, built at `-mgeneral-regs-only` with no SIMD at all, give **−61.1 % / −36.6 %**.
  - So the largest levers on R-SPEED-SPOOKY are **not SIMD**. This is a finding for Gate 1 and Francesco, not a design decision.

---

## 1. Q1: where the replay's time goes

### 1.1 Method

1. **The host exporter.** The machine runs headless as `refexport_new` (`CMakeLists.txt:2204` [read]), the serial schedule, with `--rom --adf --fields --rows --audio --out`. This is the same invocation as `/home/francesco/aminds-build/research-spooky/run.sh` and `docs/research/spooky_town/findings.md:11` [read].
   - The host build is `CMAKE_BUILD_TYPE=Release` (`-O3 -DNDEBUG`), as earlier verify builds were (`r0550-r0551-g5verify/vclone/build-verify/CMakeCache.txt`) [read].
2. **A research probe**, scratch branch only, behind `R0553_PROBE` (default builds unaffected). The files are `tools/research/r0553_probe.{c,h}` (worktree), a hook at the field increment in `tools/refexport/refexport.c`, and probes in `src/machine/am_denise.c`. It runs on field windows `[a, b)` set by `R0553_WINDOWS`, in three exclusive modes:
   - `R0553_TIME`: CNTVCT around each `am_denise_replay`, which is core 1's unit of work. It is the host analogue of the K image's D_1.
   - `R0553_COUNT`: event counters per line (§1.3).
   - `R0553_SAMPLE`: a 20 kHz PC sampler (`timer_create` CLOCK_MONOTONIC → SIGRTMIN, PC from `ucontext`). It runs on a `-O3 -g -no-pie` binary, and each PC is resolved with `addr2line -f -i`, which resolves through the inline chains. Each sample is attributed to the **innermost function of `am_denise.c`** in its chain. The functions are all inlined into `den_replay_range` at `-O3`, so a per-function profile needs the inline chain; gprof would only see `den_replay_range`.
   - **Every probe build's rows are byte-identical to the unprobed shipped build's**, on both titles' full runs (`cmp` [measured]).
3. **Windows.** The K image's status lines carry `t` and `frame` together. `t` is machine time: frame ≈ 50·t, e.g. t = 80 ↔ frame 4006 (`out/k1_t_frame.txt`, from `k1-k-spooky.log` [measured]). So the board's window t covers host fields [50(t−5), 50t).
4. **Host idle for timing.** Every timing run ran alone (load average ≈ 1.0, one process). Builds and the Oracle runs were never run alongside a timing run.

### 1.2 The host reading tracks the board's D_1

Host ns per replay against board D_1 per 5-s window [measured] (`out/corr_time.out`, `out/corr.py`):

| title | windows | Pearson r | board cycles per host ns |
|---|---|---|---|
| *Spooky Town* (K1, t = 15-370) | 72 | **0.986** | 8.4-10.1, mean 9.2 |
| *Capricorn One* (R0542 c1, t = 15-220) | 42 | **0.990** | 6.0-10.3 for t ≥ 20 (t = 15, a near-idle window at 246 ns, reads 41); **7.0 on the heavy phase t = 185-200** |

| | board D_1 (cycles) | host ns per line | Denise's share of the host serial run |
|---|---|---|---|
| *Spooky Town* t = 80 | 110,004 | 11,916 | 46.6 % |
| *Spooky Town* t = 320 | 97,582 | 10,533 | 44.6 % |
| *Spooky Town* t = 360 | 106,980 | 11,608 | 47.7 % |
| *Spooky Town* t = 280 (light) | 48,959 | 5,771 | 31.9 % |
| *Capricorn One* t = 185 (heavy) | 47,176 | 6,728 | 31.2 % |

- The board ratio *Spooky Town* t = 80 / *Capricorn One* t = 185 is **2.33**; the host's is **1.77** [computed].
- So the A72 pays relatively more per host-nanosecond for *Spooky Town*'s work: 9.2-9.4 against 7.0 board cycles per host ns. §1.5 locates that difference in the sprite path [computed, inferred].

### 1.3 What each line contains (exact counts, per line)

The counts are averaged over the windows; they come from `out/counts_table.out` and `out/count2/` [measured]. The machine is deterministic, and the board computes what the host computes (`findings.md:22` [read]), so these are also the board's counts.

| per line | *Spooky* t 65-95 | *Spooky* t 305-345 | *Spooky* t 355-365 | *Spooky* t 265-280 (light) | *Capri* t 185-200 (heavy) | *Capri* t 130-175 (light) |
|---|---|---|---|---|---|---|
| clocks ticked one by one (`den_tick`) | **227.0** | 197.3 | **227.0** | 133.9 | 156.2 | 43.1 |
| clocks in quiet runs | **0** | 29.7 | **0** | 93.1 | 70.8 | 183.9 |
| clocks with the serializers live | 141.3 | 132.9 | 132.9 | 132.9 | 155.3 | 42.1 |
| in-window periods | 525.1 | 525.1 | 525.1 | 525.1 | 561.7 | 168.2 |
| border periods ticked one by one | **382.9** | 264.1 | **382.9** | 10.6 | 63.2 | 4.0 |
| periods through the sprite phase (not quiet) | **908.0** | 788.6 | **908.0** | 0 | 0 | 0 |
| periods with a sprite pixel present | **0** | 300.0 | **0** | 0 | 0 | 0 |
| colour path: normal / dual playfield / HAM / EHB | 23 / **501** / 0 / 0 | 525 / 0 / 0 / 0 | 525 / 0 / 0 / 0 | 525 / 0 / 0 / 0 | 505 / 57 / 0 / 0 | 168 / 0 / 0 / 0 |
| BPU of the ticked clocks | 4 (101), 5 (126) | 4 | 5 | 2 | 2 (141), 6 (15) | 4 |
| collision calls / hit bits set | 525 / 525 | 525 / 835 | 525 / 525 | 525 / 525 | 562 / 562 | 169 / 169 |
| entries: landings / COLORxx / SPRx / BPLCONx | 17.1 / 1.6 / 0 / 0.8 | 16.4 / 0.2 / **20.5** / 0 | 16.4 / 0 / 0 / 0 | 16.4 / 0 / 0 / 0 | 19.1 / 0 / 0 / 0 | 5.1 / 0 / 0 / 0 |
| sprite channels armed at hpos 0 | **8.0** | 2.0 | **8.0** | 0 | 0 | 0 |
| ... of which with SPRxDATA = SPRxDATB = 0 | **8.0** | 0.006 | **8.0** | 0 | 0 | 0 |
| ... with a horizontal start ≥ 454 (never matched) | 0 | 0.008 | 0 | 0 | 0 | 0 |

**What makes *Spooky Town*'s slow stretches cost twice** [measured, read]:

1. **The sprite phase runs on every period, with nothing to show.**
   - The eight channels are armed and their data words are zero, so every converter emits 0, forever, until a sprite register write. None arrives in these stretches (0 SPRx entries).
   - `den_spr_quiet` is set only when no channel is armed, its counter is 0 and its output is 0 (`am_denise.c:1713-1726` [read]). So it never sets.
   - den_sprites then runs its full body on all 908 periods of the line (`:414-825` [read]): on even periods, the eight comparators and converters; on every period, the presence loop and the four-group search.
2. **The quiet run is disabled with it.**
   - `den_replay_range` admits a quiet run only when both flags are set (`am_denise.c:2164` [read]).
   - So the border, 383 periods per line, is ticked period by period through the window compare, the sprite phase and the emit, instead of being filled per run.
   - On *Capricorn One*'s heavy phase, 71 clocks per line go to quiet runs, and the sprite phase is skipped at its first statement (`:451-454` [read]).
3. **What it is not.**
   - Plane counts: *Spooky Town* has 4-5 planes in dual playfield, *Capricorn One* 2 (and 6) in normal mode.
   - The serializer's live clocks are similar (141 against 155), and so are the in-window periods (525 against 562).
   - HAM: 0 clocks in every measured window.
   - BPU = 7: 0 clocks in these windows. It occurs at t = 100-110, 155-165 and 200-210 (`findings.md` F1 [read]), which are not the slowest stretches.
   - Copper register writes: ≤ 2.4 Denise register entries per line in t = 65-95.
4. **t = 300-345 is different.** It has real sprites: 2 armed channels with data, 300 present periods per line and 20.5 sprite register writes per line (sprite multiplexing). The sprite phase there is doing visible work.

### 1.4 Per-path shares of the replay (host PC samples)

The shares come from `out/samples_paths.out` and the attribution scripts `out/samples2.py` and `out/samples.py` [measured]. Windows:

- sp1 = fields 3250-4750 (t 65-95);
- sp2 = 15000-17250 (t 300-345);
- sp3 = 17750-18250 (t 355-365);
- sp4 = 13000-14750 (t 260-295, light);
- sp5 = 250-1250 (t 5-25);
- ca1 = 9000-10000 (*Capricorn One* heavy, t 180-200);
- ca2 = 6250-8750 (*Capricorn One* light, t 125-175).

| path (function, innermost in the inline chain) | sp1 | sp2 | sp3 | sp4 | sp5 | ca1 | ca2 |
|---|---|---|---|---|---|---|---|
| **sprites** (`den_sprites`) | **42.1 %** | **42.1 %** | **41.4 %** | 2.3 % | 10.8 % | 1.8 % | 2.2 % |
| **collision** (`den_collide`) | 14.7 % | 17.6 % | 17.5 % | **38.0 %** | 33.4 % | **35.6 %** | **35.5 %** |
| serializers, planar → index (`den_shift_cck`) | 18.5 % | 15.2 % | 18.2 % | 23.9 % | 22.4 % | 27.0 % | 25.0 % |
| tick glue: period loop, window compare, flags (`den_tick`, `den_window`) | 9.5 % | 9.7 % | 10.1 % | 12.9 % | 12.8 % | 13.2 % | 12.5 % |
| emit (`den_emit`, `den_emit_run`, `den_quiet_run`) | 5.3 % | 5.6 % | 5.2 % | 9.8 % | 8.9 % | 9.1 % | 11.9 % |
| colour: palette, DPF, EHB, HAM (`den_colour`, `den_cpath`) | 4.6 % | 2.5 % | 2.3 % | 4.1 % | 3.6 % | 4.5 % | 3.9 % |
| replay loop, entries, row, fold | 5.3 % | 7.3 % | 5.1 % | 9.0 % | 8.0 % | 8.8 % | 8.9 % |
| replay samples / all samples of the run | 46.2 % | 44.2 % | 47.4 % | 28.3 % | 30.6 % | 31.3 % | 13.0 % |
| samples | 291,424 | 407,676 | 93,402 | 239,546 | 148,952 | 164,100 | 294,344 |

- **Record-side functions are excluded from the replay shares.** These are `am_den_record_*` and `den_fnv`, the record digest. They run in the bus process on core 0 and are 0.7-2.4 % of all samples.
- **Hot lines** (main's numbering; `addr2line` lines at `-O3` are approximate) [measured, read]:
  - den_collide's per-bit loop `if (hits & (1u << b)) den->work_key[b] = den->cur_key;` (`:956-960`) alone is 11.6 % of the replay in sp1, 14 % in sp2 and 30-32 % in sp4, ca1 and ca2;
  - den_sprites' presence loop (`:577-581`), comparator (`:516`), four-group search (`:616-634`) and shift (`:552-560`);
  - den_shift_cck's plane loop (`:1246-1262`).
- In absolute host terms, sp1's replay is 11.66 µs per line and ca1's is 6.74 µs [measured]. Without the sprite phase sp1 would be ≈ 6.7 µs, which is ca1 [computed: 11.66 × (1 − 0.421)].

### 1.5 The same split in board cycles (a model over the board's D_1)

The board's D_1 per window (114 windows: K1 *Spooky Town* t = 15-370, R0542 c1 *Capricorn One* t = 15-220) was fitted by least squares against the exact per-line counts (`out/fit.py`, `out/fit.out` [computed]):

```
D_1 ≈ 65.2·(sprite-phase periods) + 140.9·(serializer clocks) + 35.0·(in-window periods)
      + 6.2·(border periods ticked) + 91.8·(quiet runs) + 8,664        R² = 0.9939, max |residual| 9,967 (10.3 % of B)
```

| | board D_1 | model | sprite phase | serializers | in-window periods | border | quiet runs | const |
|---|---|---|---|---|---|---|---|---|
| *Spooky Town* t = 80 | 110,004 | 108,774 | **59,166** | 20,163 | 18,397 | 2,385 | 0 | 8,664 |
| *Spooky Town* t = 360 | 106,980 | 107,337 | **59,166** | 18,725 | 18,397 | 2,385 | 0 | 8,664 |
| *Spooky Town* t = 320 | 97,582 | 98,842 | 51,390 | 18,725 | 18,397 | 1,645 | 20 | 8,664 |
| *Spooky Town* t = 280 | 48,959 | 46,024 | 0 | 18,725 | 18,397 | 66 | 172 | 8,664 |
| *Capricorn One* t = 185 | 47,176 | 51,275 | 0 | 22,182 | 19,835 | 422 | 173 | 8,664 |

- **On the board, the sprite phase is ≈ 54 % of D_1 in *Spooky Town*'s slowest stretches** [computed, model].
- The model is a regression, not a measurement of each path. The sprite coefficient is well identified, because sprite-phase periods switch between 0 and 908 across windows, and the other terms do not move with them.
- The other coefficients share collinearity and should not be read one by one [inferred].
- The A72's 65 cycles per sprite-phase period is consistent with §1.2's higher board-per-host ratio on *Spooky Town* [inferred].

---

## 2. Q2: what (A) auto-vectorisation does

### 2.1 Commands

`TC=~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin` (GCC 15.2.1 20251203).

```
# per-TU, the board's flags (src/hal/rpi4/CMakeLists.txt:49-53, :76) without -flto; with and without -mgeneral-regs-only
C="-std=c17 -Wall -Wextra -Werror -ffreestanding -fno-builtin -O3 -mcpu=cortex-a72 -I$R/include -c $R/src/machine/am_denise.c"
$TC/aarch64-none-elf-gcc $C -mgeneral-regs-only -o den_gro.o -fopt-info-vec-all=den_gro.vec
$TC/aarch64-none-elf-gcc $C -o den_simd.o
$TC/aarch64-none-elf-gcc $C -o /dev/null -fopt-info-vec-optimized=den_simd.vecopt
$TC/aarch64-none-elf-gcc $C -o /dev/null -fopt-info-vec-missed=den_simd.vecmiss
# (R = /home/francesco/projects/Aminds, read only)
```

The whole board image with LTO, ROM-less (no Kickstart embedded; the ordinary image still links `am_denise.c`, `src/hal/rpi4/CMakeLists.txt:863` [read]):

- The scratch option `R0553_DEN_SIMD` (worktree `src/hal/rpi4/CMakeLists.txt`) drops `-mgeneral-regs-only` from `add_compile_options`.
- It re-adds the flag per source to every source but `am_denise.c`. GCC has no `-mno-general-regs-only`: tried, "unrecognized command-line option" [measured].
- It passes `-fopt-info-vec-optimized` to the LTO link.

```
cmake -S r0553-g0-wt/src/hal/rpi4 -B r0553-g0-board-gro     -DCMAKE_TOOLCHAIN_FILE=/home/francesco/aminds-build/r0553-g0-wt/tools/rpi4-baremetal.toolchain.cmake -DR0553_DEN_SIMD=OFF
cmake -S r0553-g0-wt/src/hal/rpi4 -B r0553-g0-board-densimd -DCMAKE_TOOLCHAIN_FILE=/home/francesco/aminds-build/r0553-g0-wt/tools/rpi4-baremetal.toolchain.cmake -DR0553_DEN_SIMD=ON
cmake --build r0553-g0-board-{gro,densimd}; cmake --build r0553-g0-board-{gro,densimd} --target verify
```

Per-function SIMD counts come from `out/q2/fnsimd.py` over `objdump -d`. It counts an instruction when it names a V/Q/D/S/H/B register, ignoring branch-target addresses.

### 2.2 What vectorises

The list holds for the TU alone and for the LTO image; the LTO report's lines are the worktree's, shifted by the probe lines [measured].

| line (main) | function | what | per |
|---|---|---|---|
| 71, 78 | `den_load_words` | the delayed-load queue shift (6 words × 3 entries), SLP + an 8-byte loop | landing (17-19 per line) |
| 835 | `den_collide_rebuild` | the 64-entry cpf table | CLXCON write (0 per line here) |
| 1298 | `den_shift_cck` | the queue entry copy on removal, SLP | queue removal |
| **1843** | **`den_emit_run`** | **the quiet run's fill: COLOR00 ×n, code 0, present 0** | **quiet run** |
| 1995, 1999 | `am_den_record_append` | the six-word copy into the record | **bus process, core 0** |
| 2049-2072 | `am_denise_reset`/`init` | state zeroing | reset |
| 2203 | `den_fold` | 16 keys copied and zeroed | line |
| 2340-2347 | `am_denise_take_merge` | 16 keys | merge |
| 2369, 2412 | ring peek / last row | 4-byte SLP | row |

- **Missed, in the hot code** [measured] (`out/q2/den_simd.vecmiss`):
  - den_tick's period loop `:1570`: "loop nest containing two or more consecutive inner loops cannot be vectorized";
  - den_shift_cck's plane loops `:1246`, `:1270`: "unsupported control flow in loop" (the `sr == 0` continue) and "may need non-SLP handling";
  - its load decision `:1220-1229`: "complicated access pattern", "Loop costings not worthwhile";
  - its removal loop `:1292`: control flow;
  - den_sprites' converter loop `:475` and group search `:616`: "unsupported control flow in loop";
  - den_replay_range's entry loops `:2159-2162`: "could not determine main exit from loop with multiple exits".
  - **den_collide's 16-bit loop (`:956`) does not appear at all.** It is completely unrolled before the loop vectoriser and is not SLP-vectorised (16 conditional stores) [measured, inferred from its absence].
- **In the LTO image**, Denise's replay (`am_denise_replay.isra.0`, everything inlined) holds 91 SIMD instructions out of 2,444 [measured]: q-register zeroing and copying in the fold/merge/row bookkeeping, and `dup v.8h` + `str q` in the quiet-run fill. In the per-TU object, `den_replay_range` holds 27 of 2,044.
- **Where SIMD ends up.**
  - The `-mgeneral-regs-only` image has 0 SIMD instructions and passes the scan.
  - The `R0553_DEN_SIMD` image has 719, all in Denise's functions: `den_collide_rebuild` 440, `am_denise_replay` 91, reset/init/reset_only 150, take_merge 30, `den_load_words` 6 and **`am_den_record_append` 2**.
  - `verify` reports **`[FAIL] floating-point/SIMD instruction found in disassembly`** [measured]. R-FLIP-SCAN fires, as R0552 §4 predicted.
  - `am_den_record_append` runs in the bus process. So lifting the flag for the TU puts SIMD instructions on **core 0** as well as core 1 [read: `am_bus.c` records, `am_denise.c:1987`; inferred]. A scan that "knows where SIMD may be" has to name functions, not cores. Or the record functions move to another TU, which is a structure decision (§6.3).
- **The host compiler** (GCC 14.2, generic armv8-a, `-O3`) vectorises the same set, plus two trivial SLPs (`:1204-1205`, the `load[2]` init, and `:1979-1983`) [measured] (`out/q2/host_vecopt.txt`).

### 2.3 What (A) is worth

On the host, the `R0553_TIME` build was compared with the same build with `am_denise.c` alone at `-mgeneral-regs-only` (worktree option `R0553_DEN_GRO`). Two interleaved rounds were run each [measured] (`out/proto_table.out`):

| | auto-vectorised (`p0`) | `-mgeneral-regs-only` (`pgro`) | (A)'s gain |
|---|---|---|---|
| *Spooky Town* t = 65-95, ns per replay | 11,656 | 11,753 | **0.8 %** |
| *Capricorn One* t = 185-200 | 6,738 | 6,869 | **1.9 %** |

- This is consistent with §2.2: the only hot loop (A) reaches is the quiet-run fill, and there are no quiet runs in *Spooky Town*'s slow stretches [inferred].
- On the board (A) would move D_1 by a similarly small fraction [inferred]. That is not measured; the K image before and after is Gate 1's or the pilot's.

---

## 3. Q3: integer NEON forms, their exactness, and what was measured

### 3.0 The exactness argument common to all

- Every form below computes, lane by lane, **the same integer expressions** as the scalar code on the same inputs.
- They use no floating point, no saturating or rounding instruction where the scalar does not round, and no reassociation that could change a result. Integer AND/OR/shift/compare/select and table lookups are exact.
- **Order matters only where state is carried.** Each form below either keeps the scalar order of updates for carried state, or argues why the final state is the same.
- The confirmation is the host Oracle at epsilon = 0 (`oracle frames` / `oracle audio` against the Frozen Reference), the F lines equal to `golden/<title>/manifest.txt`, and `oracle barriers` against the shipped serial machine. For any form that replaces a function, the existing per-function oracles under `AM_DENISE_HOISTS_SELFTEST` / `AM_COLLISION_LUT_SELFTEST` (`den_shift_reference`, `den_colour_reference`, `den_collide_reference`, `:236`, `:880`, `:1331` [read]) are available too.

### 3.1 The sprite converters (prototyped: `R0553_P_SPR_NEON`)

- **The form.** Eight channels are eight u16 lanes. Per even period:
  - `hs = ((pos & 0xFF) << 1) | (ctl & 1)`;
  - `match = (hs == p) & armed`;
  - `sra, srb, left = match ? data, datb, 16 : sra, srb, left`;
  - `act = left != 0`;
  - `out = (((srb >> 15) << 1) | (sra >> 15)) & act`;
  - `sra, srb = act ? sr << 1 : sr`;
  - `left += act` (act is all ones, i.e. −1).
- **Presence and the early exit.** `present = vaddv_u8(vtst_u8(out8, out8) & {1,2,4,…,128})`. Then **`if (present == 0) return rgb`**.
- **Exactness.**
  - Each lane is the scalar `for (n)` body on channel n. Channels are independent within a period, so evaluating them at once gives the same state.
  - The early exit is exact: every branch of the four-group search requires a non-zero `spr_out` (`:616-634` [read]), so `present == 0` ⇒ `found == 0` ⇒ the scalar returns `rgb` with `*out_present = 0`.
- **Measured:** −23.1 % of the replay on *Spooky Town* t = 65-95, −1.0 % on *Capricorn One*'s heavy phase, where the sprite phase is skipped anyway [measured].

### 3.2 The sprite quiescence predicate (scalar; prototyped as `R0553_P_SPRQ` for comparison)

- **The change.** At the hpos-0 re-derivation, treat an armed channel as quiet when its SPRxDATA and SPRxDATB are 0 and both its shifters and its output are 0. The scalar predicate needs not armed, counter 0 and output 0.
- **Exactness, argued** [inferred; confirmed by the Oracle runs, §3.6]:
  - In that state, a comparator match would load zeros and count 16 down. Every output is 0 whether or not the match happens. Only `spr_sr_left` differs, and it is unobservable while both shifters hold 0: the output is `(srb>>15)<<1 | sra>>15` or 0, and shifts of 0 stay 0. The next match resets it to 16 in both machines.
  - The flag is cleared by every sprite register write (`den_apply_entry`, `:2118` [read]), which is the only way the data can become non-zero or the channel be re-armed.
  - Collision sees `present = 0` either way. The barrier hash does not include Denise's private converter state (`am_machine.c:1270-1360` [read]).
- **What it gives.** With the flag set, the sprite phase is skipped at its first statement, and the border becomes a quiet run again.
- **Status.** It amends ADR-0042's predicate for the machine's Denise (`src/machine/am_denise.c`). The Frozen Reference keeps its own copy (`am_chipset.c`'s den_spr_quiet) unchanged: the output is identical, and the Oracle against the unchanged Reference passes (§3.6) [measured]. Changing a ratified ADR's predicate is architecture and Francesco's decision. It is not a SIMD path.
- **Measured:** **−42.5 %** on *Spooky Town* t = 65-95; −0.1 % on *Capricorn One* heavy [measured].
- **Board prediction** from §1.5's model: about −59,000 cycles at t = 80, i.e. D_1 ≈ 51,000 [computed, model; not a board measurement].

### 3.3 Collision (two prototypes: `R0553_P_COLL=2`, NEON, and `=1`, scalar)

- **The scalar form (`=1`).** `while (hm) { work_key[ctz(hm)] = cur_key; hm &= hm − 1; }`. It is exact: the same stores of the same value to the same set of indices, and the order is irrelevant because all store `cur_key`.
- **The NEON form (`=2`).**
  - `vtstq_u16(vdupq_n_u16(hits), {1,…,128})` and `{256,…,32768}` give 16 lane masks.
  - They are sign-extended twice to 64-bit masks.
  - Eight `vbslq_u64(mask, dup(cur_key), work_key[2j..2j+1])` are each loaded and stored. It is exact: a per-lane select of the same values.
- **Measured** [measured]:

| | *Spooky Town* t 65-95 | *Capricorn One* t 185-200 |
|---|---|---|
| NEON (`pcoll2`) | −11.6 % | −23.7 % |
| scalar set-bit walk (`pcoll1`) | **−18.5 %** | **−38.5 %** |

- **The scalar form wins** because `hits` has one bit set per period on average (§1.3: 525 hit bits in 525 calls). One `ctz` iteration beats sixteen tests, and beats eight 128-bit loads and stores [inferred].
- It needs no SIMD, so it can ship under `-mgeneral-regs-only` (it compiles there [measured]).
- **The rest of den_collide**, the lookups `g_clx_hits_lut[cpf_lut[code] << 4 | sp_lut[present]]` (`:952`), is three dependent byte/halfword loads per period. A NEON batch would use `vqtbl4q_u8` for the 64-entry cpf table and lo/hi-byte `vqtbl4q_u8` for the 64 × u16 hits table over 16 periods. That only pays inside a batched (per-word) structure, §3.4 [inferred].

### 3.4 Planar to pixel (the serializers): sketch only, not prototyped

- **Today.** Per colour clock, `den_shift_cck` already works four periods at once by SWAR (`k_spread`, `:1188-1193` [read]): six plane taps, LUT spreads and ORs. It is 15-27 % of the replay [measured, §1.4].
- **Inside the per-CCK structure,** a NEON form gains little. The data is six 16-bit registers producing four bytes, the cross-lane OR of six shifted spreads needs a reduction, and the per-parity load decisions stay scalar [inferred].
- **The NEON form that pays works per fetched word,** 16 pixels, between landings. Landings are record entries, 16-19 per line [measured], so a word batch is known in advance, as the quiet run is.
  - Given the six words `w[i]` and the BPU mask, build `idx = OR over i < shown of (vtstq_u8(vcombine(dup(w[i] >> 8), dup(w[i] & 0xFF)), {0x80,0x40,…,0x01,0x80,…,0x01}) & (1 << i))`. That is 4 NEON ops per plane, so 24 for 16 pixels, against ≈ 6 × 5 scalar ops per colour clock today [computed from the source].
  - Lores doubles each pixel into two periods: `vzip1q_u8/vzip2q_u8(idx, idx)` gives 32 period bytes. Hires uses the 16 directly.
  - The odd planes (1, 3, 5) and the even planes (2, 4, 6) are built separately, because PF1H and PF2H delay them separately (BPLCON1 per parity, C-DN12 in hires). Each half is shifted by its delay with `vextq_u8` across the previous and current word's vectors, then the halves are ORed.
- **Exactness.**
  - Each output byte is bit-for-bit the scalar's `out_i` for that period: the same bit of the same word, under the same BPU mask (C-DN3, BPU = 7 → 0).
  - The batch boundary must break at every input change that `den_shift_cck` reads: the delayed-load queue's compare points and age-68 removals (ADR-0037 A1), BPLCON0/1 entries, and `den_pf_quiet` transitions.
  - `den_shift_reference` (`:1331`), the specification's own per-period model, is the oracle to compare against period by period.
- **This is a restructure of the replay loop** from per clock to per word. It needs an ADR and a blind Gate 2, and it is the largest of these changes [inferred].

### 3.5 The palette and the emit: sketch only

- **Normal and EHB.**
  - Split the 32 × u16 palette into a lo-byte and a hi-byte table of 32 bytes each.
  - `vqtbl2q_u8(lo, idx & 31)` and `vqtbl2q_u8(hi, idx & 31)`, then `vzip` gives 16 colours.
  - EHB: `vbslq_u16(vtstq(idx, 0x20), (rgb >> 1) & 0x777, rgb)`.
  - The tables are rebuilt at each COLORxx entry, which must break the batch (C-DN1: a write takes effect from the next period [read: `:1615-1616`]).
- **Dual playfield.**
  - The front/back/background choice depends only on the 6-bit index and PF2PRI. So a 64-entry byte LUT `idx → register number` (one `vqtbl4q_u8`), rebuilt at BPLCON2 entries, followed by the palette lookup, gives the same register as `:121-138`.
  - pf1 and pf2 (needed by the sprite merge) are two more 64-entry LUTs.
- **HAM** is sequential: each pixel modifies the held colour of the one to its left (`:163-172`, `den_hold` [read]). Lane-parallel exactness still holds with a segmented "last writer" scan:
  - For each component (B by ctrl 01, R by 10, G by 11, all three by ctrl 00 from `colour[data]`), the value at pixel x is the one written by the nearest pixel ≤ x that writes that component, or `den_hold`'s component.
  - That is 4 steps of `vextq` + `vbslq` on a "written" mask for 16 lanes (log₂ 16). It is exact because it selects, never combines.
  - HAM appears in none of the measured windows (0 clocks), so it is the last candidate [measured, inferred].
- **The emit.** Per batch of 16 periods: `vst1q_u16` ×2 for colours and `vst1q_u8` for code and present. `den_hold` is the last period's rgb (`:1512-1528`). The sprite merge still overrides per period, so it runs before the store.
- **The emit is 5-12 % of the replay** [measured]. The quiet-run fill is already auto-vectorised (§2.2).

### 3.6 The prototypes measured together, and the Oracle

Commands: `out/run_proto_timing.sh` (two interleaved rounds per variant, host idle) and `out/run_oracle.sh`. All variants are built `Release` + `-g -DR0553_PROBE -DR0553_TIME` from the same worktree source. Each row below is the mean of the two rounds, which agree within 0.2 % [measured] (`out/proto_table.out`):

| variant | what | *Spooky Town* t 65-95 ns per replay | vs p0 | *Capricorn One* t 185-200 | vs p0 |
|---|---|---|---|---|---|
| p0 | shipped code, auto-vectorised | 11,656 | — | 6,738 | — |
| pgro | `am_denise.c` at `-mgeneral-regs-only` (today's board) | 11,753 | +0.8 % | 6,869 | +1.9 % |
| pcoll1 | scalar set-bit walk | 9,505 | −18.5 % | 4,146 | −38.5 % |
| pcoll2 | NEON collision keys | 10,304 | −11.6 % | 5,141 | −23.7 % |
| psprn | NEON converters + early exit | 8,964 | −23.1 % | 6,670 | −1.0 % |
| psprq | quiescence predicate (scalar) | 6,705 | −42.5 % | 6,731 | −0.1 % |
| pneon | psprn + pcoll2 (SIMD only) | 7,479 | −35.8 % | 5,095 | −24.4 % |
| pall | psprq + psprn + pcoll1 | **4,352** | **−62.7 %** | **4,069** | **−39.6 %** |
| pscal | psprq + pcoll1, `am_denise.c` at `-mgeneral-regs-only` (**no SIMD at all**) | 4,535 | **−61.1 %** | 4,268 | **−36.6 %** |
| psprncoll1 | psprn + pcoll1 (NEON converters, scalar collision, **no predicate change**) | 6,129 | −47.4 % | 4,076 | −39.4 % |

The last two rows were measured in a second session, against a p0 re-run that read 11,646 and 6,731 (0.1 % from the first) [measured] (`out/proto_table2.out`). pscal's two *Spooky Town* rounds read 4,475 and 4,596 (2.7 % apart); every other pair agrees within 0.3 %.

**The Oracle on the prototypes** (`out/run_oracle.sh`, output `out/oracle_protos.out` [measured]). It is modelled on `releases/R0541_Denise_Core1/tests/host/oracle_cores.sh` [read]: the same field counts and `--stages golden/<title>/stages.txt`. It runs the Frozen Reference (`refexport`, base build), the shipped serial machine (`refexport_new`, base) and the prototypes `pall` and `pneon`, which between them contain every prototype code path:

| title (fields) | `pall` and `pneon` against the shipped serial machine | F lines against `golden/<title>/manifest.txt` | `oracle frames` against the Frozen Reference | `oracle audio` against the Frozen Reference | `oracle barriers` against serial |
|---|---|---|---|---|---|
| *State of the Art* (12,800) | manifest, rows, audio, barriers SAME | equal (12,800) | **VERDICT PASS**, 12,800 exact | **VERDICT PASS**, 14,164,800 samples, 0 differing | PASS, identical at 3,993,600 barriers |
| *Capricorn One* (12,000) | SAME | equal (12,000) | **VERDICT PASS**, 12,000 exact | **VERDICT PASS** | PASS identical |
| *Workbench 1.3* (6,000) | SAME | equal (6,000) | **VERDICT PASS**, 6,000 exact | **VERDICT PASS** | PASS identical |
| *Spooky Town* (18,500) | SAME | (no golden) | **VERDICT PASS**, 18,500 exact | **VERDICT PASS**, 20,472,562 samples, 0 differing | PASS, identical at 5,772,000 barriers |

- All 24 verdicts are PASS and every comparison is SAME [measured].
- **The same check on `pscal` and `psprncoll1`** (`out/run_oracle2.sh`, output `out/oracle_protos2.out`) also gives 24 PASS, 32 SAME, 0 DIFFERENT, and F lines equal to the golden on the three acceptance titles [measured].
- **Limits.**
  - These runs use the serial schedule, not `refexport_cores`. The cores schedule replays the same `am_denise.c` on a worker thread.
  - Its own Oracle (`oracle_cores.sh`) was not run on the prototypes.
  - The short timing runs' rows were also compared: every variant's rows are a byte-identical prefix of the shipped machine's on both titles (`cmp -n`) [measured].


---

## 4. What this means for R0553 (recorded, not decided)

1. **(A) alone does not act on what is late.** It reaches the quiet-run fill and bookkeeping only: 1-2 % of the replay on the host [measured]. Lifting the flag for the TU also brings SIMD into a core-0 function (`am_den_record_append`) and fails today's scan (R-FLIP-SCAN) [measured].
2. **On *Spooky Town*, the late work is mostly the sprite phase with nothing to show.**
   - This is because all eight channels are armed with zero data [measured].
   - An exact quiescence extension removes it without SIMD. A NEON converter step reduces it [measured on the host].
   - The quiescence change amends ADR-0042's predicate in the machine; the Reference is not touched. The NEON step adds a SIMD path in a process. Either way it is architecture: an ADR, a blind Gate 2 and his ratification (§6.3).
3. **The scalar pair beats the SIMD pair.** The quiescence predicate plus the set-bit walk, with no SIMD, read −61.1 % (*Spooky Town*) and −36.6 % (*Capricorn One*) on the host. NEON converters with the scalar walk read −47.4 % / −39.4 %, and NEON converters with NEON collision −35.8 % / −24.4 % [measured].
4. **Collision is the second cost on every title,** and its best form measured here is scalar (−18.5 % / −38.5 % of the replay on the host) [measured]. It is a smaller change than any SIMD path, and it needs no flag lift.
5. **The Roadmap's named paths are 15-27 % (serializers) and 2-5 % (palette) of the replay** [measured]. A NEON planar-to-pixel needs a per-word restructure of the replay to pay (§3.4) [inferred].
6. **None of this is a board figure.** The board effect of any change must be read with the K image, before and after, on *Spooky Town* and *Capricorn One*: D_1 and `T_P`, Francesco's sitting.
   - §1.5's model predicts D_1 ≈ 51,000 at t = 80 with the sprite phase removed [computed, model].
   - The peak needs D_1 ≤ 96,450 with margin (R0552 §6).

## 5. What could not be answered, and why

- **Board cycles per path.** There is no board profile per function. The host shares (§1.4) and the regression over the board's D_1 (§1.5) are the closest available. A per-path board reading would need a PMU-bracketed image, which is a board sitting and Francesco's.
- **(A) and the prototypes on the A72.** They were measured on the host only (an Apple core, wider than the A72). The board/host ratio differs between titles (7.0 against 9.2 cycles per host ns), so host percentages need not transfer one for one [measured, inferred].
- **The LTO image's vectorisation with the cores build** (`AM_CORES`, the shipped configuration) was not built, because that build embeds the Kickstart ROM. The ROM-less image links the same `am_denise.c`, with the non-cores `am_denise_replay` branch. Denise's hot code is the same TU, and its vectorisation report matches the per-TU one [measured, inferred].
- **HAM and BPU = 7** have no clocks in the measured slow windows, so their cost is not measured here.

## 6. Repeating this

All paths are absolute. Builds:

```
cd /home/francesco/projects/Aminds && git worktree add -b r0553-g0-research /home/francesco/aminds-build/r0553-g0-wt main
cd /home/francesco/aminds-build
cmake -S r0553-g0-wt -B r0553-g0-base -DCMAKE_BUILD_TYPE=Release && cmake --build r0553-g0-base -j4 --target refexport_new refexport oracle
# probe builds (scratch options in the worktree's CMakeLists.txt: R0553_PROBE_SRC, R0553_DEN_GRO)
for m in time count sample; do U=$(echo $m | tr a-z A-Z); cmake -S r0553-g0-wt -B r0553-g0-$m -DCMAKE_BUILD_TYPE=Release -DR0553_PROBE_SRC=ON \
  "-DCMAKE_C_FLAGS=-g -DR0553_PROBE -DR0553_$U -Wno-error" -DCMAKE_EXE_LINKER_FLAGS=-no-pie && cmake --build r0553-g0-$m -j4 --target refexport_new; done
# prototype builds: p0 (no P_ macro), pgro (+ -DR0553_DEN_GRO=ON), pcoll1 (-DR0553_P_COLL=1), pcoll2 (-DR0553_P_COLL=2), psprn (-DR0553_P_SPR_NEON),
# psprq (-DR0553_P_SPRQ), pneon (-DR0553_P_SPR_NEON -DR0553_P_COLL=2), pall (-DR0553_P_SPRQ -DR0553_P_SPR_NEON -DR0553_P_COLL=1),
# pscal (-DR0553_P_SPRQ -DR0553_P_COLL=1 with -DR0553_DEN_GRO=ON), psprncoll1 (-DR0553_P_SPR_NEON -DR0553_P_COLL=1),
# each: cmake -S r0553-g0-wt -B r0553-g0-<v> -DCMAKE_BUILD_TYPE=Release -DR0553_PROBE_SRC=ON "-DCMAKE_C_FLAGS=-g -DR0553_PROBE -DR0553_TIME -Wno-error <macros>" -DCMAKE_EXE_LINKER_FLAGS=-no-pie
```

Runs (scripts in `/home/francesco/aminds-build/r0553-g0-out/`):

- `run_base.sh`: the unprobed baseline, 18,500 / 11,000 fields with rows.
- `run_probe.sh time|count|sample`.
- `run_proto_timing.sh`, `run_oracle.sh`.

Analysis:

- `corr.py time` (§1.2);
- `counts.py count` (§1.3);
- `samples2.py <sample binary> sample/*.pcs` (§1.4);
- `fit.py` (§1.5);
- `proto_table.py` (§3.6);
- `q2/fnsimd.py <objdump>` (§2).
