# R0562 - the core-0 probe: specification (Gate 1)

**Model and effort:** Sonnet 5.5 (`claude-sonnet-5-5`), the Gate Model Policy default and `gate0_findings.md` section 10's verdict for the instrument ("proven pattern (R0558's A3): Gate 2 on Sonnet"); `.claude/settings.json` carries no model pin.
**Status:** specification, written before the code and its tests (`tests/`, commit order on the branch shows it). Not ratified text: **no ADR is amended** (section 11 says why and what to do if Gate 2 disagrees). Sections 4 and 9 carry file:line citations to the code; they are filled in the commit that adds the code (section 4's table says so itself).
**His decision:** *"R0562: Q1 a; Q2 a; Q3 a"* (2026-11-15, as received, `docs/domande_ratifica.md`). Q2 a: *"Sì, nella visita unica"*: a research option, off by default, on the flip-core image, one boot of about 6.5 minutes on *Spooky Town* in the stacked visit; **B is withdrawn if the clean measures under 2,000 cycles a line** (his Q2 text, Gate 0's recommendation and his answer a). It also sizes R-STEP-GLUE.
**Sources:** [read] = a file at a cited line; [computed] = arithmetic on read inputs; [unsourced] = no source exists in the repository (No Fabricated Knowledge, section 6.4).

## 1. What the instrument is

One CMake option **`AMINDS_CORE0_PROBE`** (default OFF), one macro **`AM_CORES_C0P`** (the AM_CORES prefix so that `tests/r0542_frozen_view.py` resolves every edit OFF, ADR-0084 D8.1's rule, `r0542_frozen_view.py` mechanism (1)), one banner token **` core0-probe=on`**. It adds to the shipped configuration (the Kickstart image, cores on, the flip core and the cut on, `AMINDS_FLIP_CUT`) bracket reads of core 0's **cycle counter `PMCCNTR_EL0`** around eleven pieces of work and prints, at every status line (5 s of machine time), their per-window counts, sums and longest calls. Nothing it reads or writes is a machine word: it reads one system register and writes its own statics. It changes what the board **does** only by the time its reads take (section 6); it changes no byte the machine computes, no cross-core word, no sink call, no row, sample or hash.

**Why PMCCNTR and not CNTPCT.** S1 already runs the PMU on core 0 in every image (`am_pmu_rpi4_begin`, the status line's `pmu: ... cyc=`); `CNTPCT_EL0` ticks far slower than the core (R0558's [CK] lines print `ticks=` against `cyc=`: about 27.8 cycles a tick) [read, `s1_map_reading.txt`: `ticks=246205602` against `cyc=6839044472`], so a 4,000-cycle bracket is read to a quantum of 0.7 %, acceptable for sums only; the cycle counter is exact, is in the unit the rule is stated in (B = 96,450 cycles a line), and is the counter the status line's own `pmu: cyc=` prints, so the probe's window can be tiled against it (rule N5). The cost of that choice: a read of a PMU register is an `mrs` the architecture does not order against surrounding instructions; section 6 says how the read is ordered and what it still leaves.

**Where it runs.** The flip-core image (R0546's shipped configuration: `flip-core=on flip-cut=on`), so it measures the clean as the shipped image does it (`fb_clean_lines_nohook`, `am_fb_rpi4.c:213`, which exists only under `AM_CORES_FLIP_CUT`). A K image refuses the flip core (refusal 16), so this is a separate option, not a K token (`gate0_findings.md` section 9).

## 2. The option and its CMake plumbing (`src/hal/rpi4/CMakeLists.txt`)

1. `option(AMINDS_CORE0_PROBE "..." OFF)`, beside the flip-core options. **Not a term of the cores default's condition** (`_aminds_cores_default`, the sixteen deny terms): that is the opposite of every other research option, on purpose, because the image to measure *is* the shipped configuration plus the probe; with the option ON the computed defaults of `AMINDS_SMP_CORES`, `AMINDS_FLIP_CORE` and `AMINDS_FLIP_CUT` are therefore ON exactly as for the shipped image. It is **never set ON** by any computed default; `check_r0562_instrument.sh` P1 checks both statements.
2. Five refusals (R0546's/R0558's style: each says what to type), numbered R0562-1 to -5, all `FATAL_ERROR` with the text `R0562:`: needs `AMINDS_FLIP_CORE` (and so the cores and the ROM); needs `AMINDS_FLIP_CUT`; needs `AMINDS_KICKSTART_ROM`; refused with `AMINDS_BOARD_HASH`; refused with `AMINDS_CORES_K`. (Refusals 4 and 5 are already implied by refusal (16) of R0546 through the flip core; they are stated so that the message names the probe, and tested.) The configure line `R0562 core0 probe: ON|OFF` is printed beside `R0546 flip:`.
3. With the option ON: `add_compile_definitions(AM_CORES_C0P=1)`; the banner token ` core0-probe=on` after ` flip-cut=on`; `core0_probe.c` added to the sources; and `target_link_options(aminds_rpi4_boot PRIVATE -Wl,--wrap=am_bus_present -Wl,--wrap=am_den_record_close -Wl,--wrap=am_pa_record_close)` (section 4: how three brackets in `src/machine` are made without touching it). With the option OFF none of the four exists.
4. The pinned frozen checks: the CMake edit is one declared patch, **R0562_DECLARED**, an eighth layer in `tests/r0542_frozen_view.py` (comes off first, before R0558's), with its mirror in `tests/check_cores_default.sh` CD1 and, in CD7, an exemption entry for the option with its reason; `releases/R0562_Core0_HAL/tests/host/declared/`. The C/H edits need no patch: they sit under `AM_CORES_C0P` and the off-view removes them (the same argument as R0558's S5).

## 3. The default image is byte-identical (the proof)

The probe's code is `#ifdef AM_CORES_C0P` everywhere it touches an existing file, and `core0_probe.c` is a source only under the option; with the option OFF the compiler sees the same text, preprocessed, as on `main` except **line numbers**: an inserted `#ifdef` block shifts `__LINE__` in later lines. Whether any `__LINE__`/`__FILE__`-derived string reaches the image is **measured, not assumed**: `tests/target/build_r0562_images.sh` builds from two clean clones outside every work tree, `main` at the branch's base commit and the branch's head, the same configure line (the shipped recipe: ROM and `spooky_town_fixed.adf`, the same `AMINDS_IMAGE_NAME`), and compares `kernel8.img` and the ELF byte for byte (sha256), then records `# identity: IDENTICAL` or `# identity: DIFFERS` in `tests/target/r0562_images.txt` (rule P9). Precedent: R0558's identity probe (`build_r0558_images.sh`). If the images differ only by line-number strings the amendment is to move the probe's text to the ends of the files or into `core0_probe.h`-resolved macros until they do not; the shipped image **is not changed by this release**, so a difference is a defect of the probe, not a decision.

## 4. The brackets: what, where, how

The reading is `t0 = c0p_begin()` ... `c0p_end(slot, t0)`; `c0p_begin` is `am_pmu_rpi4_c0p_now()` (`isb; mrs pmccntr_el0`, the one function, in `am_pmu_rpi4.c`: every PMU register access stays in that file, ADR-0057 D2 and `tests/check_pmu_confinement.sh`), `c0p_end` reads again, adds the difference to the slot's `n`, `sum` and `max`. Eleven slots, in this order (the S line's order, section 5; one copy in `core0_probe.c` and `r0562_map.py`, rule P6):

| slot | what it brackets | where | calls | nests inside | his list |
|---|---|---|---|---|---|
| `step` | `am_machine_step(m)` whole: the 68000, the colour-clock loop, Paula's process, the digests, the present glue, the sinks | `guest.c`, around the call in the Kickstart loop | one a step | | the board main loop (as the sum that the rest is read against) |
| `pres` | `am_bus_present` **exclusive of the draw and Paula's sink called inside it**: the drain behind Denise (marks, the peek, the row copy into the log, the sample and row loops, `on_frame`, `ks_cut`) | `__wrap_am_bus_present` in `core0_probe.c` (a linker wrap: no `src/machine` edit) | one a call (a step, or an inline drain) | `step` | the per-step glue |
| `draw` | `fb_on_line` | `am_fb_rpi4.c`: the sink's `on_line` points at a bracketed wrapper under the macro | one a line | `pres`, `step` | the draw |
| `sink` | `audio_on_sample` (a ring write) | `am_audio_rpi4.c`: same wrapper form | 3.55 a line [computed, `gate0_findings.md` section 3] | `pres`, `step` | Paula's sink |
| `digd` | `am_den_record_close` (Denise's FNV-1a digest) | `__wrap_am_den_record_close` | one a line | `step` | the record digests (`bus_rec_close`) |
| `digp` | `am_pa_record_close` (Paula's digest) | `__wrap_am_pa_record_close` | one a line | `step` | the record digests |
| `drain` | `ks_drain` whole: `audio_drain_cb`, `kbd_input_poll`, `uart0_tx_drain` | `guest.c`, around `drain(drain_ctx)` in the Kickstart loop | one in 32 steps | | the audio/keyboard/UART drain |
| `bound` | the line-boundary callback `on_boundary` (`ks_boundary`: the input port's boundary, the flip's publication of a closing buffer) | `guest.c`, around the call | one a line that is not a field's | | the board main loop |
| `field` | the field callback `on_field` (`ks_field`: the governor, the pace-wait, the clean, the keyboard, the swap, the persist) | `guest.c`, around the call | one a field | | the board main loop |
| `clean` | the `fb_clean_lines_nohook` loop of `am_fb_rpi4_fc_publish_closing` (the `dc cvac` loop and its two `dsb sy`) | `am_fb_rpi4.c` | one a field (a call cleans `nclosing` buffers: normally one) | `field` | the picture clean |
| `pace` | the throttle loop of `gov_field_at` (the pace-wait: core 0's idle time) | `main.c` | one a field | `field` | not asked; needed so that the field's other work can be read without it |

**Why a linker wrap and not a `src/machine` edit.** `am_bus_present`, `am_den_record_close` and `am_pa_record_close` are called across translation units (`am_machine.c` -> `am_bus.c`; `am_bus.c` -> `am_denise.c`, `am_paula.c`; the images are `-flto`, `CMakeLists.txt:76`), so `--wrap` redirects the call; the wrapper calls `__real_` and brackets it. `src/machine`, `include/` and `reference/` are not touched (rule P3 greps them for any probe literal). **Whether `--wrap` survives LTO is not assumed**: Gate 3's build step objdumps the instrument ELF and the manifest records that each of the three `__wrap_` symbols is called from where the original was (the count of `bl __wrap_*`/`__real_*` in the disassembly; `tests/target/build_r0562_images.sh` prints it). Calls that LTO inlines inside `am_bus.c` itself (`am_bus_present` from the attach/detach/reset paths, `bus_rec_close` reached from the reset-closed close at `am_bus.c:1472`) are not bracketed if the compiler resolved them before the wrap: they are rare paths (`pres_inline=0` on the F capture, `r0557_f_spooky.log`) and counted by neither side, said in section 9. [read: `am_bus.c:898-963`, `1513-1516`, `1353-1362`, `1472`; `am_machine.c`]

**The nesting rule (so that a bracket is a time and not a time minus its children).** A draw or a sink call inside `am_bus_present` is the present drain's own work, listed separately. The wrapper keeps a statics counter `g_inner` that `draw` and `sink` add their measured call to; `pres` records `(end - begin) - (g_inner_after - g_inner_before)`: its **exclusive** time. `step` is inclusive of everything below it; `field` is inclusive of `clean` and `pace`. The reader subtracts the children (section 7) with the calibration of section 6.

**What each bracket does not see.** `step`'s begin and end sit around the call, so `am_machine_step`'s entry checks and `am_bus_pres_entry` are inside it; the guest.c loop's own code (the line watch, `am_pmu_rpi4_poll`, the LED pin read, the `steps % 32` test, the status check) is **outside every bracket** and is read as a residual (`loop_glue`, section 7). Paula's own process (`bus_pa_through` -> `am_paula_process`, static in `am_bus.c`) is inside `step` and not separately bracketed: R0537 measured it at 0.42-0.48 k a line [read, `gate0_findings.md` section 3] and it is not on his list; it remains in the colour-clock loop's figure.

**The file:line table** is filled in the code commit: `tests/target/r0562_sites.txt` (written by `build_r0562_images.sh` from the source with `grep -n`), so that no line number here can go stale; rule P7 counts the sites.

## 5. The log grammar (rows; the reader's regexes are the parse; rules N1-N3)

Printed by core 0 with `uart0_puts` and `put_dec_width` (nothing else), **immediately after the window's `[R0449 KS] t=<t>s ...` line** (its newline), in the same status block, labelled with the same `t` (R0454's rule: the value the line printed, not re-derived):

```
[C0P] cal n=<N> in_min=<min> in_sum=<sum> full_sum=<sum>              once, before the first window
[C0P] <t> W cyc=<wcyc> lines=<L>                                       every window
[C0P] <t> S step=<n>/<sum>/<max> pres=<n>/<sum>/<max> draw=... sink=... digd=... digp=... drain=... bound=... field=... clean=... pace=<n>/<sum>/<max>   every window
```
All fields unsigned decimal; `n` calls, `sum` cycles of `PMCCNTR_EL0`, `max` the longest single bracket in cycles; the eleven slots in the order of section 4's table, no other field, no reordering. `wcyc` is `PMCCNTR` at this print minus `PMCCNTR` at the previous print (the first window: minus the value read at the probe's start): the windows tile exactly. `L` is the number of line boundaries the loop saw (`AM_LINE_WATCH_LINE`). `cal`: `N` empty brackets (4,096), `in_min` the smallest empty bracket read, `in_sum` the sum of the empty brackets' reads, `full_sum` the cycles N brackets back to back cost in all (section 6). The probe's own accumulators are cleared at each print.

## 6. The bracket's own overhead: measured in the image, bounded here

**What a bracket does to the thing it measures, in two numbers**, both measured by the image on the board itself (a 6.5-minute boot cannot be repeated for a calibration, so the calibration is *in* the boot):
- **`in`**: a bracket's reading of itself, the cycles between its two stamps with nothing between (the part of the begin after its stamp plus the part of the end before its stamp). The image runs 4,096 empty brackets before the first window and prints `in_min` and `in_sum` (`in` = `in_sum / N`).
- **`full`**: what a bracket costs the window (all four parts, begin and end, with the slot update): the image times the same 4,096 back-to-back brackets with an outer pair of stamps and prints `full_sum` (`full` = `full_sum / N`).
The reader removes `n x in` from each slot and `(children) x full` from a parent (section 7). The time of those calibrations is not in any window (they run before the loop). **The isb is in the read**: `isb; mrs pmccntr_el0` so that the read is not satisfied before earlier instructions have completed (the architecture does not order `mrs` of a PMU register against surrounding instructions without it [unsourced: Arm ARM DDI 0487 D7/B2 wording is not in the repository; the project's own precedent is `isb; mrs pmccntr_el0; isb`, `am_pmu_rpi4.h:147` and R0536/R0542]), and the second `isb` of that precedent is left out because the next work should not wait on a flush: **the residual skew is therefore one-sided** (work after a begin may start before the begin's stamp is taken, by at most the reorder window; it understates a bracket by less than that, and never overstates it).
**Static bound.** The read is 2 instructions and the end 12-14 (two loads, an add, two compares, a store, a store); a bracket is about 30 instructions and two pipeline flushes. The cost of an `isb` on the Cortex-A72 is **not in the repository [unsourced]**; the bound is the measurement: the instrument prints `full`, and **rule N6 voids a window in which `sum(n x full)` exceeds 10 % of the window's cycles** (about 9,600 cycles a line: at `full` = 60 that is 160 brackets a line; the table's expected count is 25-35 a line on *State of the Art*-like step rates and **unknown for *Spooky Town*** (`gate0_findings.md` section 3), 207 steps a line on *Workbench 1.3* would void the probe on that title, which is not the title it is for). The `pres` bracket is the dominant caller (one a step).
**What the overhead cannot be separated from:** the probe moves what is in the instruction and data caches by its own few hundred bytes and one statics block, and the image's **code layout differs** from the shipped one (R0546's layout lottery: placement changed the B1-HANG outcome and the clean's neighbours; Gate 4 of R0546, `releases/R0546_Flip_Core/docs/gate4_lottery.md`). The probe is a measurement of the shipped *kind*, not of the shipped bytes. Not established (section 9).

## 7. The reading (the reader's arithmetic; `tests/target/r0562_map.py`, selftested against an independent timeline model)

Per valid window (section 6 and 8 say which): with `in`, `full`, `d = full - in` from the calibration; slot values `n`, `sum`; `L` lines; all results in cycles a line:
- net_s = sum_s - n_s x in, for every slot.
- `clean` = net_clean / L; `draw`, `sink`, `digd`, `digp`, `drain`, `bound` likewise.
- `pres_x` (the present glue) = (net_pres - (n_draw + n_sink) x d) / L (the inner subtraction used the children's *measured* calls, which exclude their `full - in`).
- `step` true = net_step - (n_pres + n_draw + n_sink + n_digd + n_digp) x full; `field` true = net_field - (n_clean + n_pace) x full; `field_x` = (field true - net_clean - net_pace) / L.
- `loop_glue` = (wcyc - sum_s(n_s x full) - step true - net_drain - net_bound - field true) / L: the main loop's own code (R-STEP-GLUE's second half).
- `cck` = (step true - pres_x - net_draw - net_sink - net_digd - net_digp) / L: the colour-clock loop, the 68000 and Paula's process, what the instrument leaves unlisted in the step.
- **R-STEP-GLUE's size** = `pres_x + loop_glue`.
Cross-check, printed not judged: `cck + clean + draw + sink + dig + drain + pres_x + bound + field_x + loop_glue` plus `pace` plus the instrument's own `sum(n x full)` equals `wcyc / L` by construction (it is the residual's definition), so the real check is that **`cck` lands near S1's `O_P` minus the rest at t = 40** (`O_P` = 100,088 cycles a line on the S1 image, within 0.7 % of the shipped image's [read, `gate0_findings.md` section 1]): a `cck` in the tens of thousands is credible, one at 10 k or at 200 k is a defect of a bracket and the capture is read as such.

## 8. What makes a capture null, and how the reading decides B

**Null (the reader says so and prints no decision; his rule: a null is declared, never interpreted):**
- N1 the banner does not carry ` smp-cores=on flip-core=on flip-cut=on core0-probe=on `;
- N2 no `[C0P] cal` line, or `n` under 1,024, or `in_min` = 0, or `full_sum` under `in_sum` (PMCCNTR not counting; the calibration is not a reading);
- N3 a `[C0P]` line that does not parse (a reordered, missing or extra field): the capture is null, not skipped;
- N4 a window is **not read** (and counted) if: its status line is missing, or says `pmu=void`, or `throttled` is not `0x00000000` (his standing stop), or `L` is outside [39,000, 80,000], or a slot's `sum` exceeds the window's cycles;
- N5 a window is not read if `wcyc` differs from the status line's own `pmu: ... cyc=` by more than 2 % (the two are the same counter over tiling windows; a larger gap means the probe's print landed in a different window from the status line's);
- N6 a window is not read if the instrument's own cost exceeds 10 % of its cycles (section 6);
- N7 a window is not read if `clean`'s `n` is under 80 % of `field`'s `n` (the clean's bracket is not a reading when the flip or the cut was refused);
- N8 windows with `t` under 30 s are not read (boot, the diskette's load, the demo's start; R0537's own rule for its captures);
- N9 **no decision** if fewer than 20 windows are read (the 6.5-minute boot has 76).

**The decision (his Q2 a).** The statistic is the **median over the read windows of the window's mean clean in cycles a line** (a window's `sum` of `clean` less `n x in`, over `L`). The median because the windows are 5 s each, the demo's phases differ (R0558: t = 40, t = 120, the credits) and a single window must not decide a design; the longest single clean and the quartiles are printed beside it.
- median **under 2,000** and the quartiles not straddling it: **B WITHDRAWN** (his rule, as written).
- median **at or over 2,000** and not straddling: **B KEPT**; the figure is read against the rule-L deficit it is meant to cover (3,638 cycles a line at t = 40, 964 in the credits).
- p25 under 2,000 and p75 at or over it: **B CONTESTED**: the number goes to him; the instrument does not decide a case his rule did not foresee.
Also printed, with no threshold (none was ruled): the digests' two figures (A's saving, estimated 1.4-3.9 k), the draw, the drain, **R-STEP-GLUE's size** and the colour-clock loop's.

## 9. What is not established

1. **The probe's perturbation.** `in` and `full` are measured back to back on an idle pipeline, the production brackets are interleaved with work; the real per-bracket cost can differ (the A72's `isb` cost is not in the repository [unsourced]). The reader's N6 guards the large case only.
2. **The code layout** of the probe image differs from the shipped image's (section 6); the clean, the draw and the drain share caches with code that moved.
3. **`--wrap` under LTO** is checked on the built ELF (section 4), not assumed; a path inlined in `am_bus.c` is not seen.
4. **The reorder skew** (section 6) is bounded in direction, not in size.
5. ***Spooky Town*'s steps a line**, its present glue and its record sizes are what the capture exists to read; none is known now.
6. **A single boot** is one run; the windows give the within-run spread, not the run-to-run.
7. **The host Oracle is unaffected** (no `src/machine`, `include/`, `reference/` change; P3) and is not run; the board Oracle does not apply (the H image has no flip core and no probe).

## 10. Tests (in this release's own `tests/`, written before the code)

`tests/host/check_r0562_instrument.sh` (P1-P9 and `--selftest`: seven mutants); `tests/target/r0562_map.py` (the reader; `--selftest`: nineteen cases and seven arithmetic checks on a synthetic capture from a timeline model independent of the reader's subtractions); `tests/target/build_r0562_images.sh` and `tests/target/r0562_images.txt` (the identity and the instrument image's manifest); the existing frozen checks run again after the CMake edit (`check_cores_default.sh`, `check_smp_release.sh`, `check_smp_flip.sh`, `check_pmu_confinement.sh`, R0558's `check_r0558_structure.sh`, `default_identity.sh`), with R0562's layer added where each reads the CMakeLists.

## 11. Why no ADR amendment

The probe adds an option and a banner token and changes no ratified rule: ADR-0057 D2 (the PMU is core 0's; the registers stay in `am_pmu_rpi4.c`) holds; ADR-0084 D4.7 and F6 (the clean on core 0; the worker's cache maintenance) hold, the instrument measures the clean where it is; ADR-0085 D8's K instrument is not touched (refusal 16 keeps them apart); ADR-0082 D1's closed-world rule (CD7) has an exemption list that exists to grow, and the eighth declared-patch layer is the precedent's mechanism (R0543-R0558). The ratified authority is his Q2 a. **If the Gate 2 review reads D8 or ADR-0057 D2.4 as needing the amendment form (as R0558 did for the S1 counter), the draft is an ADR-0085 Amendment A4 of this document's sections 1-8 and the release does not proceed to the board until he ratifies it.**
