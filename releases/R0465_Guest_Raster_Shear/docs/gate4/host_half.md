# R0465 Gate 4 — the HOST half of the bar

**Run 2026-09-17 on `main` at `b4400f9305bf6d5b5db82afc3891a8e50f8ae79a`**, working
tree otherwise clean (the only untracked path is this `docs/gate4/` directory).
**Nothing here was measured on hardware.** The board half of §5 — the §7.2 run on
the Pi 4 with the capture inspected pixel-wise, and RTF-3 re-read against the 104
now recorded — remains **Francesco's alone and is untouched by this record**.

**The bar (specification §5, "The host half"):** *§7.2's run repeated, and
Workbench's screen drawn within 6,000 PAL frames.*

**Verdict: GO.** Workbench 1.3's screen is drawn, unsheared, at **frame 3,190** of
6,000 — 53 % of the budget — and is still drawn, pixel-identical, at frame 6,000.
`BPL1PT` advances **+80 bytes on every window line, drift 0**, where Gate 0's
pre-repair measurement read **+78 on all 256 window lines**.

---

## 1. What was run, and with what

| | |
|---|---|
| model library | `build_release/` — `CMAKE_BUILD_TYPE=Release`, `/usr/bin/cc`; rebuilt from this tree before the runs |
| instrument (the §7.2 run) | `releases/R0462_Drive_And_Medium/tests/host/ks_disk_run.c`, **unmodified** — the same instrument R0462's Gate 4 used |
| instrument (screens and line dumps) | `releases/R0465_Guest_Raster_Shear/docs/analysis/shear_probe.c`, **unmodified** — the instrument that produced this release's Gate 0 evidence, including `docs/evidence/pat_f03500.png` |
| ROM | `/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`, 262,144 bytes, sha256 `ee05862d8102a084…` — **read in place, never copied, no byte of it below** |
| diskette | `/home/francesco/Amiga_Floppy/Wb13_1.adf`, 901,120 bytes, sha256 `921ccb7e662e0c28…` — **read in place, never copied, no byte of it below** |
| host cost | 6,000 PAL frames in **16.6 s** (`ks_disk_run`) / **17.8 s** (`shear_probe`) — the §5 note that 700 frames cost 1.9 s holds |

### The exact command lines

```sh
cd /home/francesco/projects/Aminds

# 1. the model, from this tree
cmake --build build_release --target aminds_machine -j4

# 2. the two instruments, both built from unmodified sources
mkdir -p build_release/r0465_gate4
gcc -O2 -Wall -Wextra -I include -o build_release/r0465_gate4/ks_disk_run \
    releases/R0462_Drive_And_Medium/tests/host/ks_disk_run.c \
    build_release/libaminds_machine.a -lm
gcc -O2 -Wall -Wextra -I include -o build_release/r0465_gate4/shear_probe \
    releases/R0465_Guest_Raster_Shear/docs/analysis/shear_probe.c \
    build_release/libaminds_machine.a -lm
# both compiled with no warning under -Wall -Wextra

cd build_release/r0465_gate4
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
ADF=/home/francesco/Amiga_Floppy/Wb13_1.adf

# 3. §7.2's run, 6,000 PAL frames, status every 250 frames
./ks_disk_run $ROM 6000 $ADF - 250 > ks_host_medium_6000.log 2>&1

# 4. screens and per-line register dumps
./shear_probe $ROM 3500 $ADF gate4  700 3500     # frames 700 and 3,500
./shear_probe $ROM 6000 $ADF gate4b 5000 6000    # frames 5,000 and 6,000
# and the bracketing runs that locate the first Workbench frame:
./shear_probe $ROM 3000 $ADF br1  2000 3000
./shear_probe $ROM 3400 $ADF br2  3200 3400
./shear_probe $ROM 3100 $ADF br3  3050 3100
./shear_probe $ROM 3180 $ADF br4  3120 3180
./shear_probe $ROM 3182 $ADF bs3181 3181 3182
./shear_probe $ROM 3188 $ADF bs3184 3184 3188
./shear_probe $ROM 3186 $ADF p3185  3185 3186
./shear_probe $ROM 3189 $ADF p3187  3187 3189
./shear_probe $ROM 3191 $ADF p3190  3190 3191
./shear_probe $ROM 3196 $ADF bs3192 3192 3196
./shear_probe $ROM 3200 $ADF bs3198 3198 3200
```

**`ks_disk_run` was given `-` as its output prefix, deliberately.** With a prefix
it also writes `<prefix>_medium.adf`, `<prefix>_chipram.bin` and
`<prefix>_slowram.bin` — files that carry the diskette's own bytes and the
guest's memory. This Gate needs none of them, so they were never produced.
`shear_probe` writes no medium copy and no RAM dump by construction.

**The instruments' working files stay outside the repository's tracked content:**
they were written to `build_release/r0465_gate4/`, a gitignored build directory.
Only the files listed in §5 below were copied into this folder, and every one of
them is machine state or a rendered screen — the classes R0462's Gate 4 and this
release's Gate 0 already committed.

**PPM → PNG.** Both instruments write P6 PPM. Conversion was done by a scratch
stdlib-only Python script (`zlib` + the PNG container), producing the same class
as the frozen evidence — 912×312, 8-bit, colour type 2 — with **no scaling, no
crop and no colour transform**. The proof that it is faithful is §3: the
converted frames come out **byte-for-byte identical** to the frozen Gate 0 PNGs
that were produced independently.

## 2. The measured figure — `BPL1PT` advance per line

`shear_probe` snapshots `BPL1PT`/`BPL2PT` at every `on_line`, so the advance is
read out of the **model's own per-line state**, before any display code.

On every sampled frame the screen is the same: **256 window lines**, `vpos`
44..299, `BPLCON0 = $A302` (HIRES, BPU = 2), `DDFSTRT/DDFSTOP = $003C/$00D0`,
`BPL1MOD = BPL2MOD = 0`.

| frame | window lines | `BPL1PT` advance | `BPL2PT` advance | distinct advances | drift |
|---|---|---|---|---|---|
| 700 | 256 | **+80 × 255** | **+80 × 255** | 1 | **0** |
| 3,500 | 256 | **+80 × 255** | **+80 × 255** | 1 | **0** |
| 5,000 | 256 | **+80 × 255** | **+80 × 255** | 1 | **0** |
| 6,000 | 256 | **+80 × 255** | **+80 × 255** | 1 | **0** |

(255 deltas, not 256: the first window line's delta crosses the Copper's
pointer reload at line 43 and is not a line-to-line advance.)

**Against Gate 0's frozen dumps**, re-parsed here rather than quoted:

| frozen dump | advance |
|---|---|
| `docs/evidence/run_lines_f00700.txt` (pre-repair) | **+78 × 255** — the defect |
| `docs/evidence/pat_lines_f00700.txt` (scratch-patched) | +80 × 255 |

**80 bytes is the row.** The prediction in the task and in A1 — +80, drift 0 — is
what the tree now measures.

### The same thing counted in pixels

First non-background hires period per window row, at frame 700, over the 199 rows
that carry content:

| | per-line drift of the first-content column |
|---|---|
| **this run** | **0 on 190 rows**; the other 9 are glyph-shape edges (±2, −4, +6, −10). First-content column stays in 260..270; content ends at 897 |
| frozen `run_f00700.png` (pre-repair) | **+16 on 181 rows** — one hires word per line, the shear; first-content column ranges 260..880 |

## 3. Reproduction of the frozen Gate 0 evidence — exact

| this run | frozen file | result |
|---|---|---|
| `gate4_lines_f00700.txt` | `docs/evidence/pat_lines_f00700.txt` | **byte-identical**, sha256 `98dbda8576a86be8…` |
| `gate4_copper_f00700.txt` | `docs/evidence/run2_copper_f00700.txt` | **identical** (`diff` empty) |
| frame 700 screen | `docs/evidence/pat_f00700.png` | **0 differing pixels** of 284,544 |
| frame 3,500 screen | `docs/evidence/pat_f03500.png` | **0 differing pixels** of 284,544 |
| frame 700 screen | `docs/evidence/run_f00700.png` (pre-repair) | 6,493 differing pixels, rows 44..249 |

The repair that Gate 0 measured on a **scratch patch** is reproduced exactly by
the **committed** implementation in `src/machine/am_chipset.c:4004-4010`.

## 4. The screen, and the frame it is drawn at

Every frame below was inspected as an image, not inferred from a pixel count.

| frame | what is on screen |
|---|---|
| 700 | the AmigaDOS window, **unsheared**: border, title bar, "Copyright ©1987 Commodore-Amiga, Inc.", "All rights reserved.", "Release 1.3" |
| 3,000 / 3,180 / **3,181** | the CLI screen, complete and unsheared — "Amiga Workbench Disk (UK), Release 1.3.2 version 34.28", "Battery Backed up Clock not found", "[CLI 2]" |
| 3,182 – 3,186 | the transition: the CLI screen closes, the Workbench screen opens empty (blue ground, pointer only) |
| 3,187 – 3,189 | Workbench's title bar drawn — "Workbench release. 868624 free memory" — icons not yet |
| **3,190** | **the Workbench screen complete**: title bar, gadgets, RAM DISK and Workbench1.3 icons with their labels. Pixel-identical to frames 3,191 / 3,192 / 3,196 / 3,198 / 3,200 |
| 3,400 → 6,000 | unchanged thereafter and **pixel-identical to Gate 0's `pat_f03500.png`** (the free-memory figure settles from 868,624 to 887,168 between 3,200 and 3,400) |

**The bar is met at frame 3,190 of 6,000**, and the screen is still correct at the
budget's end. Nothing about the raster changes between 3,190 and 6,000: the
per-line advance is +80 with drift 0 at frames 5,000 and 6,000 as at 700.

## 5. Evidence in this folder

| file | what it is |
|---|---|
| `ks_host_medium_6000.log` | the §7.2 run, 6,000 frames, status every 250 — counters and register values only, ASCII, no medium byte |
| `lines_f00700.txt`, `lines_f03500.txt` | per-line register snapshots (the +80 measurement's raw form) |
| `screen_dos_text_f00700.png` | frame 700 — the screen R0462 committed **sheared** as `screen_dos_text_f9000.png`, now correct |
| `screen_cli_f03181.png` | frame 3,181 — the last CLI frame before Workbench opens |
| `screen_workbench_f03190.png` | **frame 3,190 — the bar's own evidence: Workbench drawn** |
| `screen_workbench_f03200.png` | frame 3,200 — settled, still 868,624 free |
| `screen_workbench_f03500.png` | frame 3,500 — pixel-identical to Gate 0's `pat_f03500.png` |
| `screen_workbench_f06000.png` | frame 6,000 — the budget's end, pixel-identical to 3,500 |

## 6. §7.2's own five figures, re-measured at 6,000 frames

The disk side is re-reported because §7.2's run is what was repeated. It is
**unchanged** from R0462's Gate 4, which read the same instrument at 9,000 frames:

| figure | this run (6,000) | R0462 Gate 4 (9,000) |
|---|---|---|
| DSKBLK | **131** | 131 |
| DSKSYN | 0 | 0 |
| INDEX (CIA-B ICR FLAG) | 1 | 1 |
| INDEX (rotation past word 0) | **299** | 300 |
| head cylinder / side | 8 / 0 (max cylinder 71; 2,000 steps) | 8 / 0 (71; 2,000) |
| motor 0→1 edges | 5 | — |
| DSKLEN values | `0000`×1, `4000`×132, `9CBE`×131 | identical |
| `bad_sectors` | **0** | 0 |
| `generation` / writes-quiet | 0 / quiet | 0 / quiet |
| final PC | `$FC0F94` (exec's idle STOP) | `$FC0F94` |

The one difference — 299 index crossings against 300 — is the shorter run, not a
change: the last disk activity still falls where R0462 measured it (DSKBLK
reaches 131 by the frame-3,250 sample; the motor is off by 3,500), which is also
why Workbench opens at 3,182 and not earlier.

**R0462's §7.2 GO, owed since its freeze, is discharged on the host by this run.**
Its board half is not, and is not claimed here.

## 7. Acceptance suite

`tests/machine/test_bitplane_dma.c` — Gate 3's six/seven sites — was rebuilt and
re-run on this tree from `build_verify` (Debug): **ALL TESTS PASSED**. Group 5's
row reads `hires $3C/$D0 = 40 (I-8: …)`, and the `$3C/$D8` guard case
(`ddf_units(1,$3C,$D8) == 40 && ddf_end(...) == $DC`) is present and passing.

## 8. Defects and surprises in this Gate's own work, stated

1. **The host's `/tmp` tmpfs was 100 % full when this Gate started** (7.8 G of
   7.8 G), and three tool invocations lost their output to `ENOSPC` before the
   cause was found. 610 M were freed by deleting two regenerable CMake build
   directories left in a session scratchpad; **nothing in the repository was
   touched**, and every run output of this Gate was placed on the root
   filesystem (`build_release/r0465_gate4/`) rather than on the tmpfs.
2. **Three bracketing comparisons failed on the first attempt because of my own
   file-naming error** — `shear_probe` names its dumps after the run's prefix,
   not after the frame, and I looked for `bs3188_f03188.png` where the run had
   written `bs3184_f03188.png`. Re-run and reported above; no measurement was
   affected, and no figure in this record comes from a failed lookup.
3. **No code, test, header or CMake file was modified**, and no git command that
   writes history was run. `git status --porcelain` on the tree reports exactly
   one entry: this untracked `docs/gate4/` directory.
