# Aminds 1.0

Aminds is a virtual Amiga 500 (PAL, OCS) that runs bare-metal on the Raspberry Pi 4. Aminds 1.0 is the machine accepted when the State of the Art milestone closed on 2026-12-15 (his Q3 "a: l'immagine accettata (Recommended)"). No new image and no board sitting were made for the label: the tag `aminds-1.0` marks the closure commit on `main`.

## What it is

- The machine of `main` at the closure commit. Its `src/` and `reference/` are those of `main` d2d78f5c, the commit R0590's acceptance was read on (no source change since).
- Shipped as `kernel8-r0591-shipped.img`, sha256 `f7a9033483a7ff567269c209548415afa2c49713cf6de6c073783c821d3852ad`, with a `config.txt` carrying `arm_boost=1` (source: `STATE_OF_THE_ART_MILESTONE_STATE.md`, "Where it stands"). Workbench 1.3 is its power-on diskette.
- Measured against the Frozen Reference at tag `frozen-reference-r0591` (the thirteenth correction), exactly, epsilon = 0 (Manifest 17.8).
- Later corrections move the machine: from the first one on it is "Aminds 1.0 plus corrections", and 1.0 stays the tagged state. No correction starts without a fired trigger or his order (`STANDING_REGISTER_STATE.md`).

## How it was accepted

Roadmap v2.4 section 9B asks that State of the Art run on the board fluidly (paced, ratio never below 100, with a stated bound on fields dropped or late), correctly (the Oracle passes on the board's own hash stream), and that the capacity above real time, unpaced, be recorded. The reading is R0590 Gate 4 (`releases/R0590_State_of_the_Art_Acceptance/docs/gate4/reading.txt`), made on images built from the same `src/` as the shipped one.

- **F, fluid: met.** Ratio >= 100 and no throttling in every window from t=5; no field late beyond 5 ms (worst lead +4,568 us over 55 windows). Never shown: 682 of 12,230 fields = 55.76 per 1000 (bound 80); repeated: 710 of 12,230 = 58.05 per 1000 (bound 80); over t=30..270 (ADR-0084 Amendment A-5). His eye and ear: "fatto, nessuno scatto, fluida".
- **C, correct: met on State of the Art.** The board's own hash stream equals the Frozen Reference's over 13,512 fields (floor 3,100), the whole demo (coverage full at 12,770 fields).
- **K, capacity above real time, unpaced: recorded, no bar.** State of the Art median 1.95x real time (minimum 1.75x); Capricorn One median 1.97x (minimum 1.56x); Workbench 1.3 median 1.55x (minimum 1.52x); CPU clock median 1.80 GHz in all three.

## The acceptance set

*State of the Art*, *Capricorn One* and *Workbench 1.3* (Manifest 24.2). On the PC all three hold epsilon = 0 on the final machine (R0591's goldens unchanged; R0590's verify: 40,000 PASS, no line starting FAIL; `releases/R0590_State_of_the_Art_Acceptance/docs/gate3/verify_record.txt`).

## The board

Raspberry Pi 4 Model B Rev. 1.5, `arm_boost=1`, the CPU at 1.8 GHz. Real time on the board is proven only there: on a Pi 4 whose CPU stays at 1.5 GHz, R0586's first sitting failed (rows R-ARM-BOOST-REV, R-ARM-BOOST-THERM).

## Limits

- **R-PRES-DROPS.** About 6 fields in 100 of State of the Art are never shown and about 6 are shown twice; the machine itself is never late. The cause is written (the 49.92 Hz machine against the 50 Hz HDMI, the five buffers, the title's long steps); the point stays open in `STANDING_REGISTER_STATE.md`.
- **Capricorn One and Workbench 1.3 on the board.** Their board Oracle predates the last machine changes (Capricorn One's is R0563's, 11,769 fields; Workbench 1.3's is R0584's, 13,109 fields). Clause C on the board is State of the Art alone; the other two are proven on the PC.
- **The shipped file itself was not run on the board.** The board ran F, H and U images built from the same source; the shipped kernel was rebuilt identical to Gate 3's and has the structure of the F image that was run.
- **K is a floor,** from three single runs, of the unpaced binary (R-UNP-LAYOUT), not a speedup against the Frozen Reference (R-UNP-REFARM).
- Conventions taken from two pinned emulators under the Manifest 6.4 waiver (hypothesis-grade evidence) are open rows in `STANDING_REGISTER_STATE.md`, for example R-CUST-MIRROR-HW.

## Kickstart, diskettes and the licence

Kickstart and diskettes are the user's own and are never distributed (Manifest 1.9). The shipped image of Aminds 1.0 (`kernel8-r0591-shipped.img`) contains the Kickstart 1.3 ROM and is therefore not handed out. From R0592 (2026-12-16) the shipped image no longer contains the ROM: it reads `/aminds/ROM/Kickstart_A500.ROM` from the SD card (`kernel8-r0592-shipped.img`, ADR-0097); 1.0 itself is unchanged and is the rollback. The Workbench diskette is on the SD card, not in the image. Whoever has only the sources supplies their own Kickstart and diskettes.

Aminds' own sources and documents are released under the GNU General Public License, version 3 only (GPL-3.0-only), Copyright (C) 2026 0xBLITTERATOR; see `LICENSE` and `NOTICE` (decided 2026-12-15, Manifest 1.9.1, ADR-0096). The licence covers the sources, not the image: Aminds 1.0's image contains the Kickstart ROM and is still never handed out (R0592's image holds no ROM; whether it is handed out is his alone, R-KS-HANDOUT).

## Build from source

The notes that exist are cited, not repeated here:

- host build and the `verify` gate: `README.md` and `docs/guides/build-and-verify.md`;
- the bare-metal Raspberry Pi 4 image: a separate cross-compiled build, `src/hal/rpi4/CMakeLists.txt` (header comments give the configure and build commands with the toolchain file `tools/rpi4-baremetal.toolchain.cmake`; the user's Kickstart ROM is a configure input, `AMINDS_KICKSTART_ROM`);
- the shipped image's own build, the script and its record: `releases/R0591_Custom_Mirror/tests/target/build_r0591_images.sh` (image kind S, "the shipped image"; usage in its header: `bash build_r0591_images.sh <commit> <out-dir>`), `releases/R0591_Custom_Mirror/docs/gate3_record.txt` section 7, and `src/hal/rpi4/config.txt` (the `config.txt`, with `arm_boost=1`).

The script is R0591's, written for the maintainer's own layout (paths under `/home/francesco/`); this page does not invent a generic recipe.
