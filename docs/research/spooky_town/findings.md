# Spooky Town on Aminds: research record (Roadmap §6), 2026-11-07

This record was written by the session (Opus 5.5). It is research: there are no Gates and no freeze, and it may be discarded. No `src/` change was made.

Francesco proposed the demo (his words: "1.Si, 2 una versione fixata suppongo, 3. su A500 OCS"). The diskette is `/home/francesco/Amiga_Floppy/spooky_town_fixed.adf` (sha256 `df13516d7e994d8d…`). It is read in place, never copied into the tree, and no ADF-derived pixels are committed. The loading screen calls it a "one disk trackmo for Amiga 500, OCS 512+512". It is not in the acceptance set, and adding it would be a Roadmap decision.

## What was run

**On the host**, the shipped machine at `55e43ec8` / `3a4ab5b2`, identical in every build input:

- **Machine against the Frozen Reference.** `refexport` (the Frozen Reference) and `refexport_new` (the machine, serial schedule) ran 15,000 fields each. `oracle frames` gave **VERDICT PASS, 15,000 exact**. `oracle audio` gave **VERDICT PASS, 16,599,375 samples, 0 differing**. The cores schedule is held equal to the serial one by `verify`.
- **Where the demo ends.** A run of 24,000 fields shows the end picture ("The end of Spooky Town") at about field 18,500, t ≈ 370 s, still after that.
- **Speed on the host.** About 2.8 times real time: 105 s for 15,000 fields.

**On the board**, run by Francesco, two images from `3a4ab5b2`, the shipped configuration with this diskette:

- **S1** (`spooky-town-f`, flip core on, the shipped presentation), capture `logs/spooky_f.log`:
  - no `FATAL` or `WARNING`;
  - `throttled` 0 throughout;
  - presentation counters 0 (`fskip fmis fstall mix`);
  - 672 x 512 presented.
- **S2** (`spooky-town-h`, board hash), capture `logs/spooky_h.log`. The board Oracle (`tools/board_compare_exit.sh` with an exporter built at `3a4ab5b2`) gave **PASS over 17,612 fields**, up to about t = 352 (`s2_board_compare.out`). **The board computes exactly what the host computes, and the host what the Frozen Reference computes.**

Capture hashes are in `captures.sha256`. His words are recorded verbatim in `logs/r0551_visita_statement_words_verbatim.txt`, which is git-ignored:

- **After S1:** "Ci sono molti problemi su questa demo: si la muisca rallentava e accelerava, crepitii fastidiosissimi, l'immagine presentava artefatti (es. linee nnere verticali nella forsta iniziale, a volte le immagini scomparivano o erano pieni di artefatti da essere indistinguibili. I titoli di coda non credo avessero strisce. esempio a t=100 non si vede nulla sino t=115 circa anche a t=200 sino a T=215, quando comparalo scheletro che poi corre il finale non si vede bene".
- **During S2:** "sto rivedendo adesso i titoili di coda nel backgound presentano aree in nero con flicker".

## Findings

**F1: three black stretches; BPLCON0 = `$7A00` (BPU = 7, HOMOD, COLOR), a fidelity question shared with the Reference.**

- **Where.** S1's status lines read `bplcon0=$7A00` in three stretches, and only there: t = 100-110, t = 155-165 and t = 200-210.
- **What the host shows.** The host frames at those times are black, apart from a narrow strip at about t = 160. His t=100-115 and t=200-215 are the first and third.
- **Why.** The machine and the Reference render BPU = 7 as background only:
  - **CC-14** (`src/machine/am_chipset.c:4069`): "BPU=111 is 'Value not used' (F-BP4) - CONVENTION CC-14 renders the second like the first";
  - **C-DN3** (`CUSTOM_CHIPSET_MILESTONE_STATE.md:656`).
- **The trigger has fired.** The trigger of both conventions is "hardware result for … BPU = 7". A trackmo made for the OCS A500 that writes BPU = 7 where it shows pictures is that program. Its authors' intent is evidence that the hardware displays something; it does not say what.
- **What is not known.** What the hardware does with BPU = 7 is not in the Authorized Ground Truth as far as this record has read. The community account (4 planes fetched, 6 displayed, the last two from BPL5DAT and BPL6DAT, "HAM7") is unverified here and hypothesis-grade (WinUAE and vAmiga, pinned, are to be read before anything is claimed).
- **What a fix would be.** Any change is a Reference correction (ADR-0023 A1) and an amendment of CC-14 and C-DN3. That is Francesco's decision, as R0551 was.

**F2: the board does not keep real time in several scenes (performance, not fidelity).**

- **The reading.** S1's `ratio` (machine time produced over wall time, x100) reads 84-99 for long stretches: t = 30-100, 145-150, 170-200, 225-240, and 300 to the end at 88-90. It then reads 102-140 in the light scenes, as the governor catches up.
- **The sound.** In the slow stretches the audio ring falls to `fill_min` ≈ 210-250, against about 2,200 when in time, and `aw: late` counts about 250 per 5 s window: every field. This is what he heard: "la musica rallentava e accelerava, crepitii fastidiosissimi".
- **Where it stands.** The three acceptance titles never showed it, and the tripwire and the speedup reading were taken on them. This is the work the Roadmap gives to the next milestone, **SIMD Paths** (Denise's planar-to-pixel and palette, Paula's mix and filter). Which components dominate in these scenes has not been profiled.

**F3: black areas that flicker on the credits' background (cause not known, shared with the Reference).**

- **What was seen.** On the host the credits (t ≈ 300-350, `bplcon0=$4200`, 4 planes, not BPU = 7) show irregular vertical black strips on the chequered background, differing from frame to frame. He saw "aree in nero con flicker" there on S2's screen.
- **What it means.** The board equals the host, so the strips are in the computation. They are either the demo's own or a fidelity difference shared with the Reference, for example blitter or Copper timing. R-BL-IDLE's rule 2 (fill mode with D and without C) is one held candidate, not tested.

**F4: "linee nere verticali nella foresta iniziale" and "il finale non si vede bene" (not yet read).**

- **The forest (t ≈ 30-40).** It uses dual playfield (`$4600`). The host frames at 100-field steps show the trees and a ragged right edge on the parallax layers; no line was isolated yet.
- **The end picture.** It fades in through a dither in the host frames.
- **What the board comparison says.** The board equals the host, so whatever he saw is in the computation, or in the speed (a slow stretch lengthens nothing in a frame).

## What the record does not do

It changes no code and no convention. F1 and F3 need sources and, for F1, a decision. F2 needs a profile. The register rows are in `COMPONENTS_ON_CORES_MILESTONE_STATE.md`, so the closure audit places them.
