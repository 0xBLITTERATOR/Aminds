# R0532 Gate 0 research - the presentation log's copy cost on the board

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`). Research only; no `src/`, `include/`, `tools/`, `tests/`, ADR, `reference/` edit; nothing committed. Tree: HEAD `ce569b61`. Scratch tree (a `git archive` of HEAD with a compile-time variant in `bus_pres_push_row`) lived outside the repository and is deleted. Logs: `logs/r0532_host_times.log`, `logs/r0532_pict_window.log`. Marks: [measured] ran here; [read] from code at the cited line; [inferred] reasoning, not measured.

## S1 Where the cost is

1. **The copy is one `memcpy` per delivered row** into the log slot: `src/machine/am_bus.c:1427` (`bus_pres_push_row`, `n = min(units, 912)`, so up to 1,824 B; a PAL line publishes 908 periods = 1,816 B) [read]. The drain's per-row call overhead is `fb_on_line` itself (which HEAD also paid in-clock) and a handful of loads (`am_bus.c:1501-1512`) [read]; nothing else is added per row.
2. **The board's `memcpy` is a byte loop.** `src/hal/rpi4/freestanding.c:74-86` is `for (i...) d[i] = s[i]`, built `-O3 -mcpu=cortex-a72 -flto -mgeneral-regs-only -fno-builtin -fno-tree-loop-distribute-patterns` (`src/hal/rpi4/CMakeLists.txt:51-53, 76, 575-577`), so no NEON and no library `memcpy`. The shipped image confirms it: the copy is inlined by LTO into `am_bus_deliver_rows.part.0` (`build-r0528-bench-rpi4/aminds_rpi4_boot.elf`, `0x9aef4-0x9b008`) as `ldrb / add / strb / cmp / b.ls` per byte, **five instructions per byte** [measured: objdump]. The ADR's cost estimate assumed "2-4 GB/s from cache" (ADR-0072 Consequences, Cost) - **that does not hold for this loop** [read].
3. **Board arithmetic [inferred].** 15,650 rows/s (313 x 50) x 1,816 B = 28.4 MB/s = 142 M byte-loop instructions/s; at an A72's 3-wide issue that is >= 47 M cycles/s = **>= 3.2 % of a 1.5 GHz core** (`config.txt`: `force_turbo=1`, no `arm_freq`; stock 1.5 GHz [inferred]). The sitting measured -2.2 to -2.6 `ratio` points on a base of 74-80 (`logs/r0528_P1.log`, `_P2.log`; `gate4_board_sitting.md:17`), i.e. 2.9-3.4 % relative. **The estimate and the observation agree; the cost is the byte loop, not the drain or the call count.** (A cache-miss component cannot be excluded; it is not needed to explain the figure.)
4. **Host, same loop [measured]** (`logs/r0532_host_times.log`; *Capricorn One*, 2,000 fields, 5 interleaved rounds, user s; the exporter hashes every row, so the copy is a small share of its time and the host is not an A72): glibc memcpy whole row 9.140 (min 8.98); glibc window 9.102 (-0.4 %); **byte loop whole row 9.444 (+3.3 %)**; byte loop window 9.234 (+1.0 %); word loop whole row 9.086 (-0.6 %); word loop window 9.026 (-1.3 %). Spread of the base 4 %: the word variants are inside noise (no measurable cost); the byte loop is the only one outside it.
5. **Related, not part of this release [read].** Denise's own row production copies 3,648 B per row with the same byte loop (`src/machine/am_denise.c:2169-2171`: `colour` 1,824 + `code` 912 + `spr` 912), twice the log's copy, present in `r0530-bench` too (so inside the control, not in the delta). A faster `memcpy` would lift R-DN6 itself. `freestanding.c:80-82` still says "the model's only memcpy is am_memory_load_rom" - stale since R0526/R0528.

## S2 The window: what each consumer reads (the copy must carry every byte any consumer reads)

- **Board** [read]: `fb_on_line` returns for `vpos < 44` and for `win_row >= 256` before touching `colour` (`am_fb_rpi4.c:633-638`); then reads `colour[x + 258]` for `x < n`, `n = min(units - 258, 640, fb->width)` (`:652-662, 679-705`, the reads at `:682` and `:701`). So **lines 44..299, periods 258..897** - the four constants `AM_CHIPSET_PAL_STD_WINDOW_*` (`include/aminds/am_chipset.h:1398-1401`). Nothing else on the Kickstart image reads a row (`g_fb_sink` is `am_fb_rpi4_sink`; `main.c:428-544` are the in-clock measurement stages' own sinks, not logged; sweep: every assignment of `on_line` in `src include tools` is `am_fb_rpi4.c:740`, `refexport.c:433` and the three in-clock stage sinks `main.c:3611, 3633, 3660`; the only log attach on the board is `main.c:3563`).
- **Exporter** (new-machine build, `tools/refexport/refexport.c:142-165`): hashes `vpos`, `units` and **all `units` colour words** of every row, and copies the row (`:164`). It needs the **whole row**; `vpos` 0..312 all. So the range is a property of the logged machine's sink, not of the log: the per-sink copy range Alternatives 2 already names.
- **Oracle**: the exporter's rows; unchanged if the exporter keeps the whole-row default.
- Rows outside the vertical window must still be **appended** (the marker is `vpos` 0, flags, RESET stamp, serial counts), only without colour words. Short lines: copy `[258, min(units, 898))`.
- **Arithmetic check of the ADR's "-43 %":** columns alone are -29.5 % (640/908); lines alone -18 % (256/313); together `1 - 256x640/(313x908)` = **-42.4 %** [measured by hand]. Both axes are needed to get it.

## S3 Prototype and identity [measured]

Scratch copy, `PRES_VARIANT` 1 (window, glibc) and 5 (window, word loop): `pict_run.sh` (T-PICT on the real `fb_on_line`): *State of the Art* 12,800 flips `4be2baf2c4716c47`, *Capricorn One* 11,265 `864df0cdceb7dd1d`, *Workbench 1.3* 6,000 `94c8e9d2640d11e7`, **0 differing flips, 0 differing rows, markers = fields_closed** for both variants (`logs/r0532_pict_window.log`). The exporter was not run with a window (it keeps the whole row by design). Not tested: a mutant window one column too narrow (the plan below), `verify`.

## S4 Estimate of the board effect [inferred]

| form | bytes/field | share of the cost left |
|---|---|---|
| HEAD (byte loop, whole row) | 568 k | 100 % (about -2.2..-2.6 points) |
| window-only, byte loop | 328 k | 58 %: about **-1.3..-1.5 points still below the control** - R-PRES-COPY's own trigger (one point) **would still fire** |
| word-wise copy, whole row | 568 k | about 1/8-1/5 (8 bytes per ~5 instructions): about -0.3..-0.5 |
| word-wise + window | 328 k | about -0.2..-0.3 |

The named remedy alone is, by this estimate, not enough; this is the finding Francesco must see before the release is specified.

## S5 Vehicle

The window is a change of **what the slot holds** (ADR-0072 D2: "copies the row's `colour[units]`") and of one published contract line (`am_display_sink.h:50-57`: the colour valid outside the declared range), plus one setter in `am_present.h`/`am_machine.h`: no change of observation, order, timing, ring protocol, hash or Oracle. An **ADR-0072 Amendment A1 (ratified by Francesco), annotated in place, suffices**: R-PRES-COPY pre-authorised it ("a release of its own", Alternatives 2) and R0526/R0527 used the same vehicle for text that implements named clauses. A numbered ADR is not owed [inferred, his to overrule]. A word-wise `memcpy` in `freestanding.c` changes no ADR clause or HAL boundary; it changes a HAL primitive every model path uses, so it is Question 1.

## S6 Gate Model Policy (decided once)

Sonnet for Gates 1-5. No escalation: no new architecture, no CPU state, no new mechanism - a copy range and a loop. Gate 2 on the main session, Sonnet (a blind Opus review is available if Francesco wants one for an amendment of a ratified ADR; he may ask). No rule-14 deviation.
