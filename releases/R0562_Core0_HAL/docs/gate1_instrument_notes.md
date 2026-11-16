> **Superseded in part (2026-11-15):** these notes describe revision 1 of the probe. Revision 2 dropped the `src/machine` digest hooks and the B12 edit, moved the clean into `bound`, and is specified by `specs/core0_probe.md` and ADR-0085 A4 (`docs/adr_0085_a4_probe_draft.md`); where they differ, those win.

# R0562 Gate 1 - the core-0 probe: what was specified, built and proven, and what is not established

**Model and effort:** Sonnet 5.5 (`claude-sonnet-5-5`), Gate 1 and the instrument's Gate 3 under the Gate Model Policy (`gate0_findings.md` section 10: the instrument is a proven pattern, Gate 2 on Sonnet). `.claude/settings.json` carries no pin. **No board work was done or simulated**: the images are built, nobody has booted them. Branch `r0562-gate0`.
**His decision:** *"R0562: Q1 a; Q2 a; Q3 a"* (2026-11-15). Q2 a is this release's instrument: a research option, off by default, on the flip-core image; B is withdrawn if the clean reads under 2,000 cycles a line.

## 1. What was specified (`specs/core0_probe.md`)

- **Vehicle:** a release specification, not an ADR amendment. No ratified rule is changed (section 11 of the spec says why: ADR-0057 D2, ADR-0084 D4.7/F6, ADR-0085 D8, ADR-0082's CD7 all hold); the authority is his Q2 a. If Gate 2 reads it differently the amendment form is ADR-0085 A4 of the spec's sections 1-8 and the board waits for his ratification.
- **Option:** `AMINDS_CORE0_PROBE` (default OFF), macro `AM_CORES_C0P`, banner token ` core0-probe=on`, configure line `R0562 core0 probe: ON|OFF`. Not a deny term of the cores default (the image it measures is the shipped one plus the probe); needs the flip core, the cut and the ROM; refused with the hash image and K.
- **Counter:** `PMCCNTR_EL0` (S1's PMU already runs on core 0 in every image; `CNTPCT` is 27.8 cycles a tick), read `isb; mrs`.
- **Eleven brackets** (`step`, `pres`, `draw`, `sink`, `digd`, `digp`, `drain`, `bound`, `field`, `clean`, `pace`), with file:line, nesting and exclusions in the spec's section 4 table.
- **Log grammar** (section 5): `[C0P] cal ...` once; per 5 s window a `[C0P] <t> W cyc= lines=` line and a `[C0P] <t> S slot=n/sum/max ...` line, after the status line, labelled with its `t`.
- **Nulls N1-N9 and the decision** (section 8): the median over the read windows (t >= 30, throttled 0, tiled against the status line's `pmu cyc=`, instrument share <= 10 %, >= 20 windows) of the clean's mean cycles a line; under 2,000: B WITHDRAWN; at or over: B KEPT; quartiles straddling: B CONTESTED (his call). R-STEP-GLUE = the present glue + the main loop's residual, printed without a threshold (none was ruled).

## 2. What was built (head `b0b36cb6` for the code and specs; the code commit is `8484f870`)

- `src/hal/rpi4/core0_probe.c/.h` (new, whole-file guarded); edits under `#ifdef AM_CORES_C0P` in `guest.c`, `main.c`, `am_fb_rpi4.c`, `am_audio_rpi4.c`, `am_pmu_rpi4.c/.h` (the one read, `am_pmu_rpi4_c0p_now`, in the PMU's one home), `CMakeLists.txt`.
- **Two `src/machine` edits, not none:** a hook pair under the same macro in `am_denise.c` (`am_den_record_close`) and `am_paula.c` (`am_pa_record_close`). **Why:** the first build used `--wrap` for the two digest functions as well; the instrument ELF's disassembly showed `enter_one_cck` calling both unwrapped (only the reset path reached the wrappers), because `-flto` resolves those calls inside the IR. `--wrap=am_bus_present` does work (three calls from the step loop, one from reset reach `__wrap_`; the two inline-drain calls inside `am_bus.c` do not). The hooks are in the two functions' bodies, not in `bus_rec_close`, which A edits.
- The reader `tests/target/r0562_map.py`, the build script `tests/target/build_r0562_images.sh`.
- **The frozen checks amended where they live** (precedent R0543-R0558): `tests/r0542_frozen_view.py` gains `R0562_DECLARED`/`undo_r0562` and an eighth layer (the CMake patch, `tests/host/declared/`), `tests/check_cores_default.sh` the CD1 layer and a CD7 exemption, `tests/check_smp_barrier.sh` B12's R0541 exception list gains `src/machine/am_paula.c` (`am_denise.c` was already there).

## 3. What was proven (all on the host; nothing on the board)

| claim | evidence | result |
|---|---|---|
| the option is OFF by default, not a deny term, never set ON; five refusals; configure lines | `tests/host/check_r0562_instrument.sh` P1, P2 (real configures in scratch dirs) | PASS |
| every probe edit is under the macro; the rest of `src/machine`, `include/`, `reference/` hold no probe literal | P3 | PASS |
| **with the macro resolved OFF each of the eight edited files equals the base's, byte for byte** | P3c (`git merge-base`) | PASS |
| PMU registers stay confined; one read function | P4 + `check_pmu_confinement.sh` | PASS |
| the wrap and slot order are one copy | P5, P6, P7 (each slot's end site counted) | PASS |
| the reader: grammar, nulls, decision, arithmetic against an independent timeline model | `r0562_map.py --selftest` (P8): 15 cases + 7 arithmetic checks | PASS |
| the real emitter prints what the reader parses | `check_r0562_emitter.sh` | PASS |
| the checks catch what they should | `check_r0562_instrument.sh --selftest`: 9 of 9 mutants killed | PASS |
| **the DEFAULT image is byte-identical to main's** | `build_r0562_images.sh main HEAD`: two clean clones (main `2f7fa393`, head `b0b36cb6`), the shipped recipe (ROM, `spooky_town_fixed.adf`, one name): `kernel8.img` 939,764 bytes sha256 `31c04a01d1089b9739126acf8f44e6ae1817bb2e940802344b4e3e355dc7db1c` and the ELF sha256 `805f0418e3088feec074a0affd5d2274bbaaac132b7553df30286cf71f788af7` equal in both; `# identity: IDENTICAL` in `tests/target/r0562_images.txt` | PASS (it was a measurement: inserted lines could have shifted `__LINE__`; they did not) |
| the probe image's boot-image check and tokens | `tools/check_rpi4_boot_image.sh` 41 PASS on the probe and on the default; banner ` smp-cores=on flip-core=on flip-cut=on core0-probe=on `, `disk=spooky_town_fixed.adf` | PASS |
| the brackets are in the ELF | `tests/target/r0562_probe_wrapsites.txt`, `r0562_probe_pmccntr_reads.txt`: the step loop calls `__wrap_am_bus_present` 3 times; `am_den_record_close`, `am_pa_record_close`, `fb_on_line_c0p`, `audio_on_sample_c0p`, `am_fb_rpi4_fc_publish_closing`, `ks_field` hold two reads each; `guest_run_kickstart` 19 | PASS |
| the frozen checks after the CMake and check edits | `check_cores_default.sh` CD1, CD2 (58 configurations), CD4, CD5, CD7; `check_smp_release.sh` 30; `check_smp_flip.sh` 10; `check_smp_barrier.sh` 19; `check_r0558_structure.sh`; R0541's CS7; R0542's `check_cores_options.sh` 48 configurations; R0546's `check_publish_clean.sh` | PASS (CD3 and CD6, which build, were not rerun: the identity script covers the default's build) |

**The host Oracle is unaffected and was not run.** The only `src/machine` text is under `AM_CORES_C0P`, which no host build defines; P3c and CS7 prove the OFF text equals the base's; `include/` and `reference/` are untouched. The board Oracle does not apply to this image (H has no flip core and no probe).

## 4. The bracket's own overhead

Not measured on the board (nothing was booted); **bounded by construction and measured by the image itself**: a bracket is two `isb`, two `mrs pmccntr_el0` and about 14 other instructions (disassembly of `audio_on_sample_c0p` and `__wrap_am_bus_present`, `probe.dis`). The cost of `isb` on the A72 is not in the repository [unsourced]. The image runs 4,096 empty brackets before the first window and prints `in` and `full`; the reader removes them and **voids any window where the brackets cost over 10 % of its cycles**. The `pres` bracket is one a step and dominates; the table's count is 25-35 a line on *State of the Art*-like titles, unknown for *Spooky Town*.

## 5. The images (not in the delivery directory)

`/home/francesco/aminds-build/r0562-g4-images/`: `kernel8-r0562-probe.img` (942,100 bytes, sha256 `f5a308708204544c9aae3c11e01177da2b7152cf4f900161cdd3a64cf21a6297`; `SHA256SUMS`), `r0562_images.txt` (arm, dir, name, disk, sizes, sha256 of image and ELF, base and head commits), the three build directories and their logs, `probe.dis`. Built from a clean clone of `b0b36cb6` (`build_r0562_images.sh main b0b36cb6 <dir>`); the source tree is identical to `8484f870`'s. For the visit: copy as `kernel8.img` with the shipped `config.txt`, *Spooky Town*, a fresh log file, to `t` about 380; read with `python3 -I -B releases/R0562_Core0_HAL/tests/target/r0562_map.py <capture>`.

## 6. What is not established

1. **The perturbation of the probe on the board** (section 4): `in` and `full` are measured on an idle pipeline; the A72's `isb` cost is unsourced; N6 guards only the large case. `pres` at one bracket a step may be the dominant perturbation on a title with many steps a line (*Workbench 1.3* would void it).
2. **The code layout** of the probe image differs from the shipped one (R0546's layout lottery moved the B1-HANG outcome with placement); the probe measures the shipped *kind*, not the shipped bytes. The default image is the shipped bytes (identity proven).
3. **The reorder skew** of an `mrs` against the `isb`-less side: bounded in direction (understates), not in size.
4. **Unbracketed pieces:** the two inline `am_bus_present` calls inside `am_bus.c`; `am_bus_pres_entry`, `am_bus_present_mark`, `am_bus_cores_step_end` and the step wrapper's checks, which land in the `cck` residual, so **the R-STEP-GLUE size the reader prints is a lower bound** (present glue + main-loop glue); Paula's process (`bus_pa_through`) is in `cck`, not listed (R0537 measured it at 0.4 k); `ks_cut` is inside `pres`. The digests' bracket also counts reset-path closes (rare).
5. **The reading's thresholds** (10 % share, 2 % tiling, 20 windows, t >= 30, the median as the statistic, the contested band) are this specification's choices, not his rules; only the 2,000 is his. Flagged for his or the coordinator's review.
6. **The first real capture** may show a defect of a bracket that a synthetic model cannot: the reader's cross-check is that `cck` lands in the tens of thousands (S1's `O_P` at t = 40 is 100,088 cycles a line for the whole of core 0); a value near 10 k or 200 k is read as a bracket defect, not a finding.
7. **One boot** is one run; the windows give the spread within it.
8. The CMake `--wrap` and the two machine hooks mean the probe is **not purely HAL-side**; the spec's section 11 and this note say so. The two hooks cost one `src/machine` frozen-check exception (am_paula.c in B12's list).

---

**Revision 2 (2026-11-15, after Gate 2 attempt 1; `gate2i_review_1.md`, `gate2i_response_1.md`).** This file describes revision 1 and is kept as written; where it differs from `specs/core0_probe.md` revision 2 the specification wins: **nine slots** (the digests are no longer bracketed, sections 2 and 3 above), **no `src/machine` edit and no B12 exception** (HAL-only), **the clean nests in `bound`**, the vehicle is **ADR-0085 Amendment A4 (PROPOSED)**, the identity record and the image are rebuilt (`r0562_images.txt`).
