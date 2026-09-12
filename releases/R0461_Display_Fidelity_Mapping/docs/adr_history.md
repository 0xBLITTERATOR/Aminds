# R0461 — ADR-0058's history: proposed, overturned, reviewed, ratified, validated

**What it decides.** 2026-09-12. What Aminds puts on a modern screen, and
in what shape: **D1** only the standard PAL display window (periods
258..897, lines 44..299), no blanking and no invented border; **D2** the
pixel aspect 1 : 1, the value Commodore published for PAL lores; **D3**
the geometry 640 × 512, horizontal 1 : 1 and vertical ×2, the only
integer choice in which the platform layer neither invents nor discards
a pixel inside the window; **D5** no scanline simulation.

## The premise this ADR refuted — its own

Revision 1 proposed a pixel aspect of **1.0667**, on the premise that the
display window fills the 4 : 3 face of the tube. A deep investigation
overturned it using the AHRM's own sentence: *"A starting position of
($81,$2C) centers a normal size display, **leaving a border of eight low
resolution pixels around the display window**."* The window does not fill
the face; a border surrounds it. With that premise gone, 1.0667 had
nothing left holding it up.

Francesco had been offered "the pixels or the proportions" and chose the
proportions. **That was a false dichotomy, and it was stated to him as
such**: for PAL lores the original's declared proportions *are* square,
so the two were never opposites. Told that, he chose square pixels and
640 × 512.

The physical alternative — ≈ 1.040, derived from the 140.97 ns pixel
period against PAL's active area — is recorded and deliberately **not**
chosen: 4 % is smaller than the difference between two television sets,
and the 1084S had a rear Vertical Height pot and no width control at
all. A number a screwdriver changed is not the number to build on.

## Gate 2 — three blind Opus reviews

- **Attempt 1: FAIL.** Wrong units throughout (320 columns where the
  Display Representation counts 640 periods), 1.0667 unsourced, and
  59 : 54 misattributed to ITU-R BT.601 — a misattribution, which under
  Manifest §6.4 is blocking on its own. The per-line cost ratio was also
  presented as a per-field one.
- **Attempt 2: FAIL, two blocking findings, both documentary — the
  decision itself endorsed.** The heavier one, **N-1**, is the reason
  this release touched `main.c` at all: the R-PO measurement stage does
  not draw through the shipped sink but through two **replica sinks**,
  and `+lut+audio` — the very figure ADR-0056 D8.6 binds on — runs
  through one of them. Left unchanged under a 640 × 512 grant they would
  have written periods 0..639 into rows 0..311, drawn the wrong
  rectangle, read about **30 % cheaper**, and passed the bar on a path
  the release does not ship. Gate 0 still asserted 1.0667 in its own
  banner; twelve further conditions were raised and applied.
- **Attempt 3, the verification pass: PASS WITH CONDITIONS** (six, all
  documentary): the stale 1.15× corrected to 1.16×, the one extra boot
  named in the Decisions rather than glossed as "nothing else needs your
  time", the bands stage's changed appearance written down *before*
  Francesco saw it, the replica-sink coupling given a register row with
  an owner and a trigger, and the Gate 5 cleaning promise added.

The reviews are in this folder, `gate2_review_attempt1.md` to
`gate2_review_attempt3.md`; the investigation that overturned revision 1
is `investigation_pixel_aspect.md`, with its sources under `sources/`.

**Gate model** (rule 14, a documented choice). Gate 0 found no new
architecture or CPU state — the mechanism is a crop and a row
duplication inside an existing sink — so Gate 3 ran on the session's own
model, the policy's default, and `gate-new-mechanism-implementation` was
deliberately not invoked. The Gate 2 reviews ran blind on Opus because
the ADR amends ratified Platform Output decisions.

## Ratification

**RATIFIED by Francesco in writing, 2026-09-12 ("ratifico")**, revision
3, after he had first chosen 640 × 480, then 640 × 512 on new evidence,
and finally asked the question that settled it: *"Qual è la scelta più
autentica?"*

## Gate 3, and the defect it repaired in another release

The window's four numbers were authored **once**, on the machine side
(`AM_CHIPSET_PAL_STD_WINDOW_*`), with the AHRM quotation attached, and a
repository check enforces that single spelling — mutation-tested, three
mutations, three caught. A host test re-derives the window from **the
model's own gate** so a correction there fails the test instead of
leaving the platform presenting the old rectangle.

Gate 3 also found that **R0460 had left `verify` failing** since
2026-09-12: `main.c` prints `AMINDS_IMAGE_NAME`, which only the rpi4
CMake scope defines, while the freestanding syntax check compiles
`main.c` outside it. Repaired here, and reported as another release's
defect rather than folded in silently.

## Gate 4 — the board

Boot 3 of the 2026-09-12 sitting. The geometry was granted **exactly**
(640 × 512, pitch 2560). Seven stripes and no red; the two short end
bands — the two the crop actually determines — measured **13.9 %** and
**10.3 %** against 13.7 % and 10.2 % predicted; no border; black side
bands at 5 : 4; no softening, so the firmware's scaler trigger did not
fire.

**Both bars cleared on the unlucky side of R0460's image variance:**
that boot ran R0375 at 3.22× with 0.72 % branch mispredicts, against
3.40× and 0.23 % on the sitting's other images. Capacity **122** ≥ 115;
`+lut+audio` **125**. No cost is attributed to the window — the boots
compared differ in the audio delivery path as well as the geometry, and
D4 asked for a bar, not a delta.

Full reading: `gate4_result.md`; capture
`../tests/target/01-R0461_boot3_window_target.log`.
