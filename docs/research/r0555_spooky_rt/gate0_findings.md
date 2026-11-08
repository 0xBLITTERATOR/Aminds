# R0555 Gate 0 — findings (research, Roadmap §6)

**Model:** Opus 5.5, the session in force.

**Base:** `main` at `f2b112bf` (R0553 and R0554 frozen), merged into `r0555-gate0`.

## F1 — No title in scope reads CLXDAT. Denise's only CPU-visible output is never read.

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
