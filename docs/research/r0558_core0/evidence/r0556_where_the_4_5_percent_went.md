# Where R0556's +4.5 % of core 0 went (his Q6 sì, 2026-11-14) - host profile, function and line level

Research (Gate 0 follow-up); no `src/` change. Scratch trees (git-archive copies) under `/home/francesco/aminds-build/r0558-lp-*-src`, builds `r0558-lp-*-build`; harness `r0558_prof.c`, per-field cost by `lp_fields.py` (R0555's `lineprof.patch`), PC samples by `compare_samples.py` and `lines_range.py` (4 kHz, field-tagged). Release `-O3 -g`, **no LTO** (the board image is `-flto`), this host. Spooky Town, 18,500 fields, serial schedule; Denise's functions are taken out, so "core 0" is the rest.

**The A/B pair.** A = `7cf18bdb` (R0553's merge, no R0556), B = `dabf1c90` (R0556's merge). `git diff 7cf18bdb dabf1c90 -- src include` is **two files**: `am_chipset.c` (the lores BPU = 7 remap at the head of `bpl_tick` and in `am_ep_bpl_class`; the Blitter's line-pixel `blt_pt[3] = blt_pt[2]`; comments) and `am_denise.c` (BPU = 7 as six planes in lores: `den_colour_reference`, `den_cpath`, `den_shift_cck`, `den_shift_reference`). (R0555's tree without R0556 is not a tree that exists on `main`; R0555 merged after R0556, and R0555's code adds no host work to core 0 in the serial schedule, `host_core0_by_commit.txt`, so `dabf1c90` against `7cf18bdb` is the R0556 delta alone. The cores queue's own code is not in the serial schedule: see the corrigendum in `../gate0_findings.md`.)

## 1. The size (core 0's host cost, ns a line; `r0556_ablation_core0.txt`)

| build | runs | all, t = 5-370 | against A |
|---|---:|---:|---:|
| A (R0553) | 3 | 8,174 | - |
| B (R0556) | 3 | 8,461 | **+3.5 %** (per-run spread 8,358-8,631: +-1.5 %) |
| B with the lores BPU = 7 remap reverted (scratch) | 2 | 8,108 | **-0.8 %** (-4.2 % against B) |
| B with the Blitter `blt_pt[3] = blt_pt[2]` reverted | 1 | 8,378 | +2.7 % (-0.8 % against B: noise) |
| B with Denise's hunks reverted | 1 | 8,350 | +2.3 % (-1.1 % against B: noise) |
| B with the remap written as a select (same value, V1) | 2 | 8,374 | -1.0 % against B (noise) |
| B with the remap branchless (`bpu ^ (7 -> 3)`, V2) | 2 | 8,351 | -1.3 % against B (noise) |

Every variant ends in the **same end state** (`b47e47fc6b53fac7`) as B; V1 and V2 also give the same rows+audio stream digest as B over the 18,500 fields (`4433a79a55eb2b2f`, 20,472,562 samples). The reverted variants (remap, Blitter, Denise) change output and are for timing only.

**So the +3.5-4 % is the one remap in `bpl_tick` (and its twin condition in `am_ep_bpl_class`), not the Blitter and not Denise's hunks** [measured: reverting it returns core 0 to A's cost, two runs; the others are inside the noise].

## 2. Function and line level (`compare_remap_samples.txt`, `compare_R0556_samples.txt`, `remap_lines_bpl_tick.txt`)

- **By outermost function**, B against the remap-reverted build (2 runs each, ms a run): **`am_chipset_tick` +1,686 of 21,725 (+7.8 %)**; `am_memory_storage_read16` +216; `enter_one_cck` +93; `am_timing_tick` +88; `am_bus_cpu_cycle` +85; `am_chipset_slot_class` -77. Core 0 side +5.4 % in this sampler's reckoning (it includes the harness).
- **By innermost function** (inlined callees counted as themselves): `am_chipset_tick` +250, `aud_tick` +199, `cop_tick` +160, `enter_one_cck` +152, `am_timing_tick` +139, `resolve_cycle` +137, `bpl_ddf_window` +117, `am_memory_storage_read16` +99; `bpl_tick` **-38**. (`am_den_vertical_open` +760 is the same code attributed to a different symbol: it is inlined elsewhere in the reverted build.)
- **By line, `bpl_tick`'s own lines (4130-4336): 2,682 ms in the reverted build, 2,633 ms in B**: no increase. The remap's own line (`if (bpu == 7u && !hires)`, 4144) costs 34 ms of 86,000.
- **Reading [INFERRED]: it is not the work of the branch.** One compare and a conditional move on a value already in a register, executed once a colour clock, costs 34 ms in the whole run; the 1,100-1,700 ms appear spread over the other members of `am_chipset_tick` (audio, Copper, timing, storage reads), which the compiler inlines into one very large function. **A change in that function's code generation** (register allocation, inlining and layout of a function of this size) **is the likely mechanism**; R0460 measured the same kind of effect ("alignment is a lottery of up to 6.9 %"). Two output-identical rewrites of the remap (select, branchless) recover about 1 %, inside the noise: **a local rewrite of the remap is not the cure.**
- **Does it carry to the board?** The board image is `-O3 -flto` with `-mcpu=cortex-a72`; a codegen effect of this kind may differ. The board's own figures read the same direction: instructions on core 0 rose **+5 % at t = 30-40** against R0553 (`inst_regression.txt`), the size this host measures (+3.5-4.5 %), so the effect is not a host artefact at least in instruction count.

## 3. What it would take to recover it (candidates, none tried beyond V1-V2)

| candidate | gain | exact? | note |
|---|---|---|---|
| A. split `bpl_tick` out of the inlining (e.g. `noinline` on `bpl_tick`) and look again | up to 3.5-4 % [HYPOTHESIS: this is what the revert does by chance] | by construction (code motion only) | a layout lottery: measured on the host **and** the board (the shipped build is `-flto`) |
| B. compute the effective plane count once, where `am_chipset_tick` reads BPLCON0, and pass it | unknown | exact if the value is the same | touches the interface of `bpl_tick`; more than a rewrite |
| C. accept | 0 | - | a 3.5-4 % cost on a machine at 96-104 % of the line is about 4 k cycles a line: **not negligible for R0558's goal**; it equals about a third of the lazy audio's board estimate |

Gate 3 of the first R0558 release that touches `am_chipset.c` can take A or B in the same release, behind the Oracle and the per-line hash, because the file is already open; a stand-alone release for 4 % is not recommended.
