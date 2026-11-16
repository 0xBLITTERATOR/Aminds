# Spooky Town t = 10 under R0559, second round - findings

Exploratory research (Roadmap §6), branch `research-t10b`, from `stack-r0559-r0562a` `c89a304c`. Written into the branch by the orchestrating session from the research agent's report: the agent's own write of this file was refused by the harness. The evidence files beside it are the agent's.

## Established

1. **The lateness is core 0 running behind real time.** Samples do not arrive in bursts.
   - `lead_us` is the field's absolute deadline minus the time at field end, read on core 0 after the field's present work.
   - `fill_min` (the audio output queue, sampled once a field) follows from the lateness: adding back what the lateness drained gives about 2,200 pairs on every image.
   - R0559 does not change when samples reach the sink (the tap every 64 colour clocks, Paula at line close).
   - S1 at t = 10 shows no wait (`fq`, `ww`, `mw`, `sw` all 0).
   - Evidence: `status_t10.txt`, `s1_t10.txt`.
2. **The cost sits in the period-1 fields (host fields 314-392).** R0557 already runs them at the line budget (-1.35 ms). The R0559 images add 27-36 ms over about 75 fields, about 1.7-2.3 k cycles a line.
3. **It is not R0559's added instructions.** P1 removed them from exactly these fields; the lateness did not fall.
4. **R0559 changed the code layout.** GCC's loop splitting (`-fsplit-loops`, on at `-O3`) now splits `aud_tick`'s channel loop at `channel == 3`. The split point is `aud_attach`'s `if (channel >= 3u)` (`am_chipset.c:5299`), inlined through `aud_arc -> aud_pbufld1/2`. Every R0559 image therefore carries two copies of the arc path, and in period 1 both run on every colour clock.
   - `aud_arc`: 145 instructions on R0557, 288 on R0559, 285 on P1.
   - `-g` rebuilds of the three sat images are byte-identical to the images sat.
   - Evidence: `codegen.txt`, `loop_asm.txt`.
5. **S1's `tmax` is the slowest field's mean per line, not a single line.** No single expensive line exists. The window mean falls because about 101 music fields each save about 7.5 k cycles a line, while the period-1 fields get dearer.
6. **Host counts (`host_counts.txt`).**
   - Period-1 line: +4.6 % instructions on the stack against the unchanged machine.
   - Music line: -8.1 %.
   - Quiet line: +0.2 %.
   - Steps and the state, stream and bus-trace digests are equal over 2,500 fields.

## Hypothesis (not established)

The loop split is the regression. The mechanism is not visible in the board's counters. L1I refills are counted but not printed; the static footprint (`footprint_per1.txt`) shows no I-cache conflict.

## Proposals

- **F1** (`f1_attach_guard.patch`): `if (channel >= 3u)` becomes `if (((0x7u >> channel) & 1u) == 0u)` in `aud_attach`.
  - Effect: the same truth value for channels 0-3, the only values any caller passes. The split disappears in the board build (`aud_arc` 150).
  - Host digests are equal to the stack's and the unchanged machine's over 2,500 fields (`f1_equivalence.txt`).
  - It touches no ratified text, but it is source, hence release work. It depends on a GCC heuristic, so it needs a build check that the split has not come back.
  - Research image `t10b-f1-bench-f`, kernel8.img `872e33ace4ecb88e344c2ffc289c3c1770b82fc97c118a6660572d34e1090b7e`.
  - Prediction: t = 10 returns near R0557's -1.35 ms. If it stays near -30 ms, the hypothesis is wrong.
- **F1'**: `-fno-split-loops` on the whole board build (image `85bb717e…`). This changes the shipped build flags, so it is a proposal for Francesco. Cross-check only.
- **F2**: even with F1, t = 10 sits at the budget edge on R0557's own code. "ratio=100 on every frame" with margin would need a cheaper period-1 path, a new ADR or amendment.
- **I1**: print L1I refills on the F status line, HAL only. An instrument, not a fix.

## Not established

- whether the split is the cost (a board boot of F1 decides it);
- the hardware mechanism;
- boot-to-boot noise at t = 10;
- whether the board's period-1 fields match the host's (the counts agree; not proven);
- t = 120.
