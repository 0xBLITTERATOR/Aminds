# R0561 (the lazy CIA) - code layout on the board F image: findings

Exploratory research (Roadmap section 6), branch `research-r0561-codegen`, from `research-t10b`. Read-only: no `src/` change anywhere, no board run, the delivery directory untouched. Model: Sonnet 5.5.

## Answer

**No. R0561 adds no loop split and no duplication of the CIA code.** The set of "loop split" lines of the board link is the same on R0559 and R0561 (line numbers shifted only). The one regression-shaped split, `aud_attach` at `channel == 3`, is R0559's and is already in R0559's image; R0561 inherits it and F1 removes it there as well (the patch applies to `b492e026` with an offset of 23 lines). R0561 adds about 40 instructions (160 bytes) to `enter_one_cck.part.0`, all of them CIA code on the every-fifth-clock E-tick branch, called out of line from single shared copies.

## Builds

Each is the F-configuration board image (Spooky Town ADF, defaults: `smp-cores=on flip-core=on flip-cut=on`) built from `git archive` with `-g` added (debug info only), by `tools/research/r0561cg/build.sh`. Compiler aarch64-none-elf-gcc 15.2, `-O3 -mcpu=cortex-a72 -flto`.

| build | commit | kernel8.img sha256 (-g build) |
|---|---|---|
| main | c0f6f000 | fa683434fa05dd239c50aa5d71cf6ce6d4beca36fdd74ab43d2eb056d91ae859 |
| R0559 | b329a372 | 2806d075ec76cf83b23648ef49b806f85c14fb7b303f408f6607e3c171e432c6 |
| R0561 | b492e026 | 3bafe059a450436ac8c49faf27bc644fb863f25f9c6143adf21890cc8a5c31ad |
| R0561 + F1 | b492e026 + `f1_attach_guard.patch` | f6652e69cbd5573cfc57e1f6f8b22589c9dee8a7e9a33450ed20c63becbc066e |

(Not compared with any shipped or sat image here: the -g builds were not matched to a shipped sha, so this is evidence about the code of these commits, not about a sitting image.)

## The lsplit dump

Taken at the LTO link, which is where loop splitting runs on this build: the link command of each build re-run with `-fdump-tree-lsplit-details -dumpdir`; the ELF so produced is **byte-identical** to the build's own. (The earlier round compiled am_chipset.c alone without LTO; with `-flto` the object holds only GIMPLE, so the link is the place that sees cross-unit inlining such as `am_cia.c` into `am_chipset.c`.) Files `lsplit-*.txt`.

"loop split" lines in `src/machine/am_chipset.c`:

| build | am_chipset.c lines | note |
|---|---|---|
| main | 7084 | blt_line_pixel |
| R0559 | 5299, 7261 | 5299 = aud_attach (`channel >= 3u`), split point `channel == 3`; 7261 = blt_line_pixel |
| R0561 | 5322, 7393 | the same two, shifted |
| R0561 + F1 | 7393 | audio split gone |

All other lines are identical in all four builds: am_input_port.c:196, am_storage_rpi4.c:137 (19), guest.c:1303, uart0.c:196 (2), am_bus.c:1713/1741/1750, am_denise.c:1261/1307(2)/1330(2), am_drive.c:204, am_pointing_model.c:46. No `am_cia.c` line, no loop split involving a CIA function. (am_cia_advance's `while` loop is not split.)

## The per-colour-clock function

In all four builds it is `enter_one_cck.part.0` (the two other `enter_one_cck` symbols are 0x108 and 0x124 bytes wrappers, unchanged). Attribution by DWARF innermost inlined line (`tools/research/r0561cg/attrib_all.py`, files `r0561cg-attr-*.txt`; rows that differ between builds, or are at least 60 instructions):

| function (file) | main | R0559 | R0561 | R0561+F1 |
|---|---:|---:|---:|---:|
| **size, bytes** | 10544 (0x2924) | 12080 (0x2f2c) | 12240 (0x2fd0) | 11136 (0x2b78) |
| **instructions** | 2636 | 3020 | 3060 | 2784 |
| aud_arc | 145 | 288 | 290 | 150 |
| aud_service | 35 | 80 | 73 | 35 |
| aud_tick | 52 | 138 | 139 | 116 |
| aud_requiet | 11 | 21 | 19 | 8 |
| aud_napnav | 10 | 22 | 22 | 9 |
| aud_ir / aud_pbufld1 / aud_raise_dr | 16 / 7 / 8 | 24 / 14 / 16 | 24 / 14 / 16 | 16 / 7 / 13 |
| aud_attach | 9 | 8 | 6 | 23 |
| aud_lazy_pay (audio) | 0 | 19 | 19 | 20 |
| **cia_lazy_pay** | 0 | 0 | 3 | 2 |
| **am_cia_advance** | 0 | 0 | 21 | 18 |
| **am_cia_e_tick** | 0 | 0 | 26 | 27 |
| am_chipset_tick | 163 | 166 | 165 | 164 |
| am_chipset_disk_input | 51 | 51 | 48 | 51 |
| blt_step / blt_line_pixel | 173 / 119 | 188 / 127 | 187 / 130 | 163 / 119 |
| bpl_tick / spr_tick / cop_tick | 170 / 102 / 92 | 177 / 109 / 91 | 177 / 108 / 91 | 169 / 105 / 92 |

Reading:

- R0559 to R0561: +40 instructions in the function (+160 bytes). The CIA rows add 50 (cia_lazy_pay 3, am_cia_advance 21, am_cia_e_tick 26); the rest is -10 spread over audio and `am_chipset_disk_input` (the audio rows move by a few instructions from inlining choices, aud_arc 288 to 290 is the same split, not a third copy).
- The audio split is the whole of R0559's growth over main (aud_arc 145 to 288) and is still there in R0561 (290). With F1 it is back to 150, and the function is 11136 bytes: +592 bytes over main, which are R0559's and R0561's own lazy-counter code, no duplication.
- The CIA code is **not duplicated**. `am_cia_e_tick` and `am_cia_advance` remain out-of-line single copies (`am_cia_e_tick.part.0.isra.0` 0x10c bytes, `am_cia_advance.part.0` 0x214 bytes, `cia_lazy_arm.lto_priv.0` 0x184 bytes) reached by `bl`; the 21/26 instructions counted in `enter_one_cck.part.0` are their inlined entry checks and the glue. In main the two CIA E ticks were already out-of-line calls (`am_cia_e_tick.isra.0`).
- Where the CIA code sits in the function: the E-tick branch of `am_chipset_tick` (`cck % 5 == 0`), with `cia_lazy_left != 0` taking the short path (decrement left, increment debt) and the evaluated path calling pay, two E ticks and arm. Within the function the calls are at `0xa4218`..`0xa4240` and `0xa4d08`/`0xa4d2c` (the pay).

## Not established

- The dynamic instruction counts per line of R0561 (the host counts of `host_counts.txt` were for R0559). Static layout says the per-clock path gains the five-clock test plus a counter decrement; the evaluated path is the rare one on a quiet CIA, but how rare is a property of the guest (Spooky Town's Timer B/ICR use) that this research did not measure.
- Whether the L1I footprint of the function (now 12.2 KB, with L1I at 48 KB on the Cortex-A72 and the other per-line code beside it) matters; as in the earlier round, no counter was read.

## If a fix were wanted

None for R0561's own code: there is no split or duplication to remove. For the audio split R0559 introduced, F1 applies unchanged on top of R0561 (offset 23 lines, same truth value for channels 0-3), and its build check is the lsplit dump: no `am_chipset.c` "loop split" line other than `blt_line_pixel`'s.

## Method files

`tools/research/r0561cg/build.sh`, `attrib_all.py`, `linemap.py`; the four attribution files `r0561cg-attr-*.txt` and the four `lsplit-*.txt` in this directory. Builds under `/home/francesco/aminds-build/r0561cg-build-*` (sources `r0561cg-src-*`, dumps `r0561cg-dump-*`).
