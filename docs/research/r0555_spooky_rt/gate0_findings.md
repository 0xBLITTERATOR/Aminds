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
