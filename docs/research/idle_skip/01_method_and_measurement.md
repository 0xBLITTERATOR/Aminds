# Idle-skip research: the method and the measurement

**Exploratory Research (Roadmap section 6): no Gates, no Freeze, may be discarded.** Base `main` `ea11ce18`. Model Sonnet 5.5, 2026-11-15. No `src/`, `reference/` or test change on this branch; the instrument and the prototype are patches to scratch copies of the tree (`evidence/`). The ROM and the diskettes were read in place; no ROM or ADF byte is in the evidence. Evidence classes are R0545's: **MEASURED**, **DERIVED**, **INFERRED**, **ESTIMATED**, **HYPOTHESIS**. **Host figures are not board units.**

## 1. The instrument and the definition of "idle"

**The instrument** is a wrapper around `enter_one_cck` in a scratch copy of `src/machine/am_bus.c` (`evidence/instrument_am_bus.patch`) and a harness derived from R0558's `r0558_prof.c` (`evidence/idle_instr.c`, `evidence/bench_idle.c`). It copies the 560-byte `am_chipset_t` before the clock, runs the clock, and compares. It changes no machine state: the state digests of the instrumented runs equal those of the unmodified build (checked on the four titles, section 6).

**A colour clock is idle when, after `enter_one_cck`:**
1. the chipset's 560 bytes equal their value before the clock, except the stamps the tick rewrites (`den_hpos`, `den_tick_phase`, `irq_prev_a/b`) and, **by variant**, the closed-form counters below;
2. no entry was appended to the open Denise record (`den_recs[open].n` unchanged);
3. it is not a drive boundary clock (`cck == am_drive_next_boundary_cck`);
4. it is not the line-closing clock (post-tick `hpos == 0`): the record close, the TOD, the POT stage, the deliveries and the barrier's inputs belong to it.

**Variants of the closed-form allowance** (what a skip could apply in bulk instead of evaluating):
- **V0, strict:** nothing. Any change of the chipset state makes the clock an event.
- **V1:** an audio channel's period counter stepping down by exactly 1 in an output state (010/011) is closed-form. This is the state R0559's lazy audio makes the engine's own.
- **V2:** V1 plus a CIA timer counter stepping down by exactly 1 (R0561's lazy CIA).
- **V3:** V2 plus the UART's two bit counters. (In all four titles the UART changes state in 0.00 % of the clocks, so V3 = V2 below.)

**Levels** (where a run of idle clocks is cut, by what the 68000 does):
- **A:** at every 68000 bus cycle and at the start of every `settle_debt` / `am_bus_elapse` / grant-wait segment. This is the run a skip placed *inside* `settle_debt` or `am_bus_elapse` can use: the chunk of a word cycle (2 clocks), the E-sync wait, the instruction's internal remainder. A stopped 68000 is one `am_machine_step` per clock, so each clock is its own segment at this level.
- **B:** only at a 68000 access to the register space `0xBF0000-0xDFFFFF` (CIAs, custom registers). The chipset would lag the 68000 across its grants to RAM and ROM. **This is not what the code does today**; it is the ceiling of the larger design (section 3.1 of `03_design_space.md`).
- **Bt:** as B, but the audio tap's clock (`cck % 64 == 0`, one Paula entry) is closed-form instead of an event. In A and B the tap's clock is an event.

**Runs.** For a run of `n` consecutive idle clocks, "skippable" counts `n - 1` (the first clock is the one at which the horizon would be learned) and only runs with `n >= L`. "Whole runs" counts `n`. With a horizon that is **persistent** (kept valid until an event or a write) the first clock need not be evaluated, so the whole-run figure is the ceiling and `n - 1` is the on-demand figure.

**Sampling and windows.** One field in four was instrumented (`field % 4 == 0`) on every run; all figures are ratios of the sampled clocks, and field-sampling cannot bias the within-line run structure. A window is 50 fields (1 s of Amiga time, `t = field / 50`). Runs: *Spooky Town* 17,500 fields (350 s: through the credits), *State of the Art* 12,000, *Capricorn One* 12,000, *Workbench 1.3* 6,000 (the Oracle's field counts, R0545's). The 68000 of *Workbench* is STOPped most of the time.

## 2. The measurement (MEASURED)

`evidence/tables_idle.md` is the full table; `evidence/series_*.txt` give the 10-second series; `evidence/hist_*.txt` the histograms.

| stretch | origin of clocks: elapse / grant-wait / settle | idle, V0 strict | V1 | V3 | idle clocks per line (V3) | whole runs, level A: length >= 2 / length 1 | skippable (n-1), level B, runs >= 2 / >= 4 / >= 8 / >= 32 | clocks in which: bitplane DMA / Copper / Blitter / audio changed state |
|---|---|---:|---:|---:|---:|---|---|---|
| *Spooky Town* forest t = 30-44 | 69 / 7 / 23 % | 0.0 % | 12.3 % | **15.4 %** | 35 | 10.1 / 5.4 % | 10.6 / 6.9 / 4.5 / 2.2 % | 56 / 7 / **67** / 1.5 % |
| *Spooky Town* cathedral t = 115-124 | 48 / 12 / 40 % | 0.0 % | 22.3 % | **28.0 %** | 64 | 18.7 / 9.3 % | 18.9 / 12.3 / 7.0 / 2.1 % | 49 / 1 / 38 / 3.2 % |
| *Spooky Town* credits t = 300-349 | 86 / 2 / 12 % | 0.0 % | 15.7 % | **19.6 %** | 44 | 11.0 / 8.7 % | 13.7 / 9.6 / 4.9 / 2.2 % | 58 / 48 / 10 / 3.4 % |
| *Spooky Town* calm t = 60-94 | 31 / 15 / 54 % | 0.0 % | 16.4 % | 20.5 % | 47 | 14.6 / 5.9 % | 13.5 / 7.9 / 4.9 / 1.3 % | 61 / 17 / 19 / 3.1 % |
| *Spooky Town* Denise-heavy t = 145-164 | 29 / 24 / 46 % | 0.0 % | 11.8 % | 14.8 % | 34 | 11.7 / 3.1 % | 8.6 / 3.5 / 1.2 / 0.4 % | 55 / 18 / 48 / 3.3 % |
| *Spooky Town* quiet end t = 265-279 | 96 / 0 / 4 % | 0.0 % | 52.3 % | 65.6 % | 149 | 4.3 / 61.3 % | 46.9 / 31.9 / 29.2 / 10.2 % | 29 / 0 / 2 / 2.8 % |
| *Spooky Town* whole run | 51 / 11 / 38 % | 1.7 % | 23.6 % | 29.1 % | 66 | 16.9 / 12.3 % | 19.8 / 12.6 / 8.3 / 3.4 % | 50 / 17 / 24 / 3.3 % |
| *State of the Art* whole run | 18 / 38 / 45 % | 6.1 % | 18.8 % | 21.5 % | 49 | 19.0 / 2.5 % | 17.0 / 14.1 / 11.6 / 3.5 % | 57 / 12 / 52 / 2.6 % |
| *Capricorn One* whole run | 16 / 31 / 53 % | 7.5 % | 29.9 % | 30.1 % | 68 | 28.2 / 1.9 % | 27.3 / 26.4 / 24.2 / 9.3 % | 33 / 8 / 50 / 2.0 % |
| *Workbench 1.3* whole run | 85 / 0 / 15 % | 42.3 % | 42.3 % | 44.3 % | 100 | 10.5 / 33.8 % | 40.9 / 39.7 / 35.8 / 24.7 % | 53 / 0 / 2 / 0.0 % |

(Idle clocks per line is V3 share x 227.)

### What the table says

1. **Under the strict definition there is almost nothing to skip on the demos** (0-7.5 %; *Workbench* 42 %, because its audio is quiet and its CIA timers are slow). **The whole idle share depends on two countdowns being closed-form**: V0 to V1 adds 12-22 points on *Spooky Town* (12 in the forest, 22 in the cathedral), 13 on *State of the Art*, 22 on *Capricorn One*, nothing on *Workbench*. An audio channel in an output state changes the state at every clock, so an engine that evaluates it per clock leaves no idle clock. **Any bulk skip therefore sits on top of R0559's deferral (V1), and R0561's adds 0.2-6 points more (V3; 3 in the forest, 5.7 in the cathedral).** Alone it would find nothing.
2. **On *Spooky Town* the machine is idle (V3) in 15 % of the clocks of the forest, 28 % of the cathedral and 20 % of the credits.** The three stretches R0558 names as core 0's limit are therefore the **least idle** part of the title apart from the Denise-heavy stretch: the Blitter changes state in 67 % of the forest's clocks and the Copper in 48 % of the credits'.
3. **Where the idle clocks are** (`hist_*.txt`, the per-`hpos` fractions): flat across the line's middle (13 % in the forest, 18 % in the cathedral, 17 % in the credits), higher at both ends (forest 21-30 % before the display window and 26 % at its end; cathedral 46-59 % before it and 54 % at its end). INFERRED: the flat part is lines in which nothing happens (the top and bottom of the screen), the edges are the horizontal blanking; the per-line (`vpos`) distribution was not recorded.
4. **The runs are short.** The commonest idle run is 2 clocks long: in the forest, 437,000 of 645,000 runs (V3, level B), 874,000 of 2.05 M idle clocks (43 %, 6.6 % of all clocks); in *Spooky Town* as a whole 19.0 M of 29.0 M runs, 38.1 M clocks (42 % of the idle ones, 12.3 % of all clocks), and 3.3 M runs of 1. The share of clocks skippable (`n - 1`) in runs of 4 or more is 12.6 % over the title, 6.9 % in the forest, 9.6 % in the credits; **in runs of 8 or more, 4.5 % in the forest**. At level A the 2-clock runs (23.6 M of 62.8 M runs in *Spooky Town*, 15.2 % of its clocks; 9.2 % in the forest) are the word cycle's debt chunk with an idle chipset: the commonest shape, and the one a skip inside `settle_debt` reaches.
5. **The Blitter is the largest blocker.** It changes state in 67 % of the forest's clocks, 52 % of *State of the Art*'s, 50 % of *Capricorn One*'s and 24 % of *Spooky Town*'s whole run. A busy Blitter makes every clock an event (R0545 C8: "every word is real work"), and no horizon helps. The failure histogram of the prototype's horizon (`evidence/why_horizon_failures.txt`) shows the same: 55 % of the attempts on *Spooky Town* fail on "Blitter busy".
6. **Bitplane DMA** changes state in 50-60 % of the clocks of every title. The free cells inside a fetch window are 1-2 clocks long and are not skipped (`bpl_fetched` and the window); only the border and the blank lines yield longer runs.
7. **The origin of the clocks** shows what a level-A skip would sit in: 38-54 % of the clocks are `settle_debt` (the chunks), 16-86 % `am_bus_elapse` (the instruction's remainder or a stopped 68000), and 0-38 % the grant-wait loop (**never idle**: a wait for a slot is a wait for a DMA owner).
8. **The tap, the line end and the drive are small events**: the line-closing clock 0.44 % (1 in 227), the audio tap 1.56 % (1 in 64), the CIA's non-counter changes 0.44 %. They bound every run (a skip never contains them) but cost little. Bt against B adds 0.3-0.5 points of idle share.
9. **Event sources, by clocks in which a field group changed** (V3): see the last column. These are groups of fields, so a CPU or Copper register write shows as the group of the register's owner; the instrument cannot tell who wrote.

### Series

`evidence/series_spooky.txt` (10 s blocks): V3-B idle share 70 % in the boot (t = 0-9, before the first picture), 52 / 44 / 12 % in t = 10-39, **12 % in t = 30-39**, then 29 / 37 / 31 / 17 / 16 / 19 / 25 % to t = 109. Every window of the three stretches is in `series_spooky.txt`. *State of the Art* (`series_sota.txt`): 41 % in the first 20 s, 7-12 % in the Blitter-heavy stretches (t = 60-79, 120-139), 24-48 % between. *Capricorn One*: see its file.

## 3. Limits of this measurement (stated)

- The instrument's idleness is the state-diff's, which is the **exact set of clocks that could be replaced by a closed form and leave every byte of the chipset the same**. A clock at which something happens that leaves the 560 bytes unchanged (a read of the chipset by the 68000, which has no side effect here) counts as idle, correctly. A clock in which the chipset changes and changes back inside the clock would count as idle; the engines have no such state.
- It is a ceiling for a **perfect horizon**. A real horizon is conservative (its failure histogram, section 5 of `02_bound_and_prototype.md`, is the distance between the two).
- Field sampling 1 in 4. Windows of 1 s.
- The strict definition (V0) is stated at the chipset's state; the whole machine's state includes the 68000 (executes at the grant, outside the clock) and the bus's accounting (`cycle_cck_debt`), which are not part of a clock.
- The Reference is unchanged and untouched; this is a measurement of the new machine's loop, which is the Reference's loop whole (the Oracle's identity, Manifest v2.1/v2.2).
