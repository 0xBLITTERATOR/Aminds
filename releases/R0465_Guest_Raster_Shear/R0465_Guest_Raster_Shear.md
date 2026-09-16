# R0465 — The guest-drawn raster shears

**OPENED 2026-09-16** under Manifest §28.3, on Francesco's decision of the
same day, out of **R0462's Gate 4 §7.2 NO-GO**. Owner: the **Platform
Output** track, which survives its milestone's closure and already owns rows
in `PLATFORM_INPUT_MILESTONE_STATE.md`.

## The finding

With `Wb13_1.adf` in DF0, Kickstart 1.3 boots AmigaDOS off the diskette and
runs commands for about 3,200 frames. **Workbench's screen is never drawn**,
and the screen that is drawn — an AmigaDOS screen in the Workbench palette,
carrying the boot's text — has a **sheared raster**: each line's pixels
drift diagonally instead of sitting in rows.

Evidence, committed with R0462's Gate 4:
- `releases/R0462_Drive_And_Medium/docs/gate4/screen_dos_text_f9000.png` — the sheared guest screen;
- `releases/R0462_Drive_And_Medium/docs/gate4/screen_hand_nomedium_f500.png` — the ROM's own hand, drawn correctly in the same session, through the same sink;
- `releases/R0462_Drive_And_Medium/docs/gate4/kickstart_host_run.md` — the run and its reasoning.

## Why it is not R0462's

1. **The disk side is demonstrably healthy:** 131 structurally valid track
   reads, `bad_sectors` 0, the medium byte-identical afterwards, and DOS
   loading and running commands off the diskette. Corrupted sector data
   would give garbled glyphs, not a geometrically sheared raster.
2. **The same instrument renders the ROM's screen correctly.** The disk, the
   hand and the sheared text all reach one display sink; only the
   guest-drawn screen shears.
3. The screen that shears is the **first non-ROM screen this project has
   ever drawn**: `BPLCON0` reads `$0302` with LACE set and the Copper
   rewriting it per line — a configuration no earlier release exercised.

§6.5 therefore keeps it out of R0462, which is frozen with §7.2's GO owed.

## What this release owes

- **Gate 0:** what `$0302` with LACE and a per-line Copper rewrite means for
  the fetch and the display window, against the AHRM — including whether the
  model's own fetch or the HAL's sink introduces the drift.
- **The instrument:** the shear is reproducible on the host with
  `releases/R0462_Drive_And_Medium/tests/host/ks_disk_run.c`, so this
  release does not need the board to start.
- **The bar:** §7.2's run repeated, and Workbench's screen drawn within
  6,000 PAL frames — the budget R0462's Gate 4 fixed by measurement.

## Status

**OPEN, Gate 0 not started.** No ADR yet; whether one is needed is Gate 0's
to say.
