# R0564 host observation: Workbench 1.3's four colours and Intuition 1.3's keyboard pointer

Decided by Francesco 2026-11-17 ("A"): an observation on the host model, with the real Kickstart 1.3 ROM
(Rev 34.005, A500) and the Workbench 1.3 disk, is the source for these two facts. ROM and disk were read in
place; no byte of either, and no pixel or frame, is committed. Frames were looked at privately and are
described in words.

## Tool, tree, command (re-runnable)

- Tree: `main` at `debbe2be7efaba8087c252722dcb277c61a5a549` (branch `r0564-observe` adds only the files under
  `releases/R0564_Disk_Menu/docs/gate3/observe/` and this file). `src/`, `reference/`, `tools/` are NOT modified.
- Tool: the existing exporter `tools/refexport/` built on the **Reference** machine (`reference/src/machine/*.c`,
  the Frozen Reference, host model; no cores, no HAL), from a SCRATCH COPY of the tree to which
  `observe/build_observe.sh` adds, at build time only, a write log in `am_chipset_custom_write` (COLOR00..COLOR03,
  SPR0POS, SPR0CTL, with the field number) and, at every field end, one line with `den_color[0..3]`.
  The exporter's own `--script` gives the key events (`FIELD key make|break HEXCODE`, applied by the exporter at the field's start).
- Build: `observe/build_observe.sh /home/francesco/aminds-build/r0564-observe-wt /home/francesco/aminds-build/r0564-observe-build`
  (plain `gcc -O2`, no CMake).
- Run: `observe/run.sh BUILD_DIR SCRIPT FIELDS TAG`, e.g.
  `sh observe/run.sh /home/francesco/aminds-build/r0564-observe-build observe/keys_idle.script 1000 idl`
  (this is `refexport_obs --rom Kickstart_v1.3_Rev_34.005_A500.rom --adf Wb13_1.adf --fields N --script S`, with
  `OBS_LOG=BUILD_DIR/TAG.log`). Lines of the log: `C FIELD c0 c1 c2 c3` (den_color at the end of the field, 12-bit hex),
  `W FIELD REG NAME VALUE` (a register write, FIELD = the field in which it happened).
- Pointer decoding: `python3 -I observe/decode_sprite0.py LOG FIRST LAST`. Sprite 0 is Intuition's pointer.
  hstart = (SPR0POS low byte) x 2 + SPR0CTL bit 0 (in LOW-RES pixel units = sprite position units, one unit = 2 hi-res
  screen pixels); vstart = SPR0POS high byte | SPR0CTL bit 2 << 8 (in lines). Unchanged values are not repeated.
  The sprite is re-written each field by sprite DMA from Intuition's sprite data (SPR0POS $2B3F / SPR0CTL $3B01 at idle),
  so this is the pointer as Intuition draws it, not a register Intuition itself exposes.

## 1. Workbench 1.3's four colours

Boot from the disk, no input at all (`observe/keys_idle.script`, empty), 6,000 fields (a 6,000-field run read the same).

| Register | Value | |
|---|---|---|
| COLOR00 | `$005A` | blue (background) |
| COLOR01 | `$0FFF` | white |
| COLOR02 | `$0002` | near-black (dark blue) |
| COLOR03 | `$0F80` | orange |

- Read from field **524**, when the Copper's colour writes first carry these four; `den_color[0..3]` at the end of every
  field from 524 to 5999 (5,476 fields) is `05A FFF 002 F80`, with **no deviation in any field**; 0 differing fields.
  Every COLOR00..03 write logged in that range carries exactly these values (COLOR00 twice per field, `$005A`).
  Hence they are stable far beyond 50 fields.
- Course of the boot (den_color[0..3]): fields 0-15 `000 000 000 000`; 16 `444 ...`; 57 `888 ...`; 105 `FFF FFF 000 000`
  (the Kickstart insert-disk screen); 523 `05A F00 0F0 FF0` (one field, the first screen of the AmigaDOS startup); **524 on
  `05A FFF 002 F80`**.
- In words: from 524 the screen is blue with the AmigaDOS (CLI) window of the startup-sequence (text "Release 1.3",
  "Amiga Workbench Disk (UK). Release 1.3.2 version 34.28"); the picture last changes at field **3274**, after which it
  is static: the Workbench screen with its white title bar "Workbench release. 887200 free memory", the
  "RAM DISK" and "Workbench1.3" disk icons at the top right of the blue background, and the red-white arrow pointer at the top left.
  The four colours are the same before the icons are drawn (from 524) and after (field 3274 on).
- Matches the earlier records: `color0=05A`, `color1=FFF` (R0462 `kickstart_host_run.md:100-101`).

## 2. Intuition 1.3's keyboard control of the pointer

Raw codes (verified against `firmware/rp2040/include/am_keymap.h` and `src/am_keymap.c`): Left Shift `$60`,
Left Alt `$64`, Right Alt `$65`, Left Amiga `$66`, Right Amiga `$67`, cursor Up `$4C`, Down `$4D`, Right `$4E`, Left `$4F`.
All tests: idle Workbench (from field 3274, tests at fields 4000+), no mouse input, keys by `--script` only.

**Verdict: YES, Kickstart/Workbench 1.3 does it, the way the 2.0-era manual says (hold an Amiga key + a cursor key
moves the pointer; Left Alt + Amiga key = left button; Right Alt + Amiga key = right button), with the details below.**

### Movement (Left Amiga held; `observe/keys_steps.script`, `keys_move.script`, `keys_tap.script`)

- Cursor keys WITHOUT an Amiga key (Right alone 40 fields; Shift+Right 22 fields): the pointer does not move (0 change).
- The cursor key's MAKE alone does not move the pointer (unshifted): the first step arrives with the keyboard
  auto-repeat, **21 fields after the make** (field 4001 -> 4022; 4005 -> 4026), then **every 2 fields** while held
  (the repeat rate). A tap released within 15 fields moved nothing (Right 5 fields; Down 5; Left and Up 15 fields:
  the latter two at the screen's left/top edge, so inconclusive there).
- The steps accelerate. Unshifted Right held 60 fields (`keys_move.script`), per step in sprite units (low-res px; x2 = hi-res
  screen px): **4, 6, 10, 12, 16, 18, 22, 24, 28, 30, 34, 36, 40, then 39** (arrival at the right edge,
  hstart 131 .. 446; further steps clamped). I.e. the step grows by 2 and then 4 alternately (4, 6, 10, 12, ...).
  Unshifted Down (lines): **3, 4, 7, 8, 11, 12, 15, 16, 19, 20, 23, 24, 27, 28, 31, then 7** (bottom edge, vstart 298).
  Left: **-4, -6** (two steps seen); Up: **-1 (on the make), -2, -5** (not repeated pattern; see Limits).
  The pointer stopped moving within 1-2 fields of the break (a step arrived at field 4024, after the key break at 4023, one
  field later).
- With **Left Shift** also held (Amiga + Shift + cursor): the step is large and IMMEDIATE (on the make, 1 field after) and
  then again on each repeat: Right **+50, +50, +50** sprite units (= 100 hi-res px; at fields 4103, 4123, 4125); Down
  **+38, +37, +38** lines (fields 4303, 4323, 4325; also +37 at 4042 and +37/+38 in the other runs).
- Right Amiga (`$67`) + Right: also moves (first step +4 at the repeat, 21 fields after the make).
- Left Amiga + cursor with all of it released: the pointer stays where it is (no drift, no return).
- Pointer clamping: to the screen edges seen as hstart 446 (right), vstart 298 (bottom), start/left 127 hstart, top 43 vstart.
  Start position of the pointer at idle: hstart 127, vstart 43 (top left of the screen, on the title bar).

### Buttons

- **Left Alt (`$64`) + Left Amiga (`$66`) = left (select) button: YES** (`keys_button_drag.script`): held while the pointer
  sits on the screen title bar, then Left Shift + Down moved the pointer +37 lines at once: the whole Workbench screen was
  **dragged down about 37 lines** (title bar from line ~47 to ~85 of the presented picture; the icons moved with it). The control
  (`keys_button_control.script`: the same keys without Left Alt) moved the pointer by the same +37 lines and the screen did
  NOT move. So the button was pressed by Alt+Amiga.
- **Right Alt (`$65`) + Left Amiga = right (menu) button: YES** (`keys_rbutton.script`): at field 4040 (button held from
  4001) the screen's title bar showed the menu strip "Workbench   Disk   Special" instead of the title text.
- Left Alt + Right Amiga and Right Alt + Right Amiga were not tried.

## Limits

- Host model only (the Frozen Reference on the host), with this one ROM and this one disk. No board. Not an observation of
  the shipped bare-metal machine or of the keyboard path through the RP2040 (the key events are injected as raw codes at
  the keyboard model's port, `key make/break`; the HID -> raw mapping is not exercised).
- The pointer is read as sprite 0's position as the Copper/sprite DMA delivers it (SPR0POS/SPR0CTL), in sprite units
  (one hstart unit = one low-res pixel = 2 hi-res pixels; vstart in lines). Intuition's own pointer coordinates
  (screen/hot-spot) were NOT read, so the hot-spot offset and the exact hi-res step in Intuition's units are not stated;
  steps are as drawn. The Workbench screen is hi-res non-interlaced here; the screen's own origin is not subtracted.
- Step sizes at the edges are clamped (the last step of each series is partial); the acceleration is a function of repeat
  count and key-repeat timing in this model (21 fields delay, 2 fields rate: the keyboard model's repeat, the Kickstart 1.3
  default), so another repeat setting (Preferences) would change timing. The first unshifted step's size was only seen
  with a long hold (4, 6, ...); the very first step is 4 (Right/Left) or 3 (Down) per the 22-field holds. The Up key
  showed -1 at the make and -2, -5 later: an asymmetry I did not resolve (not repeated as a longer series).
- Not tried: Shift on its own as pointer-speed modifier combined with Alt, a held button with horizontal drags, a double click
  or an icon select/open with the keyboard button, the keys on a screen that is not Workbench (e.g. a game's own screen),
  Intuition's behaviour with a mouse also moving (the sources are summed? not shown), and any other Workbench version.
- The colours are what the Workbench 1.3 *screen* shows by default for this disk; a Preferences colour change would
  change them (not tried). The four values are those of the chipset's colour registers (`den_color`), the 12-bit register
  contents `$0RGB`, not any presented pixel.
- No figures from the 2.0-era manual are asserted here; this file records what Kickstart 1.3 did on the host model.
