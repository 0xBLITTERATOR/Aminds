# R0509 — *State of the Art*: the artefacts that remain after R0506

**OPENED 2026-10-01 at Gate 0.** Francesco, with Amiberry in cycle-exact 1×
beside the board: *"presenta come unico inconveniente il pettine alle mani,
per il resto gira perfettamente senza nessuno dei molteplici e purtroppo
onnipresenti artefatti di Aminds. La musica finisce qualche istante prima
dell'ultima videata bianca."* The music-to-end-page order agrees with the
board (R0506) and with the real-hardware video (R0507). This record is the
investigation of the artefacts on the host, scene by scene, as far as it
could go without his Amiberry captures of the scenes themselves.

## What was examined

A fresh dump of every 25th field of the demo (`refexport --frames`), the
five scenes at full resolution, and one scene — the **blue/white dancer
with the five-plane trail over a noise texture, t ≈ 2:03–2:35, frames
6140–7760, part `$040000`, six planes with Extra-Half-Brite** — taken
apart: its planes, its blits, its line registers as the demo programmed
them, and the same scene on vAmiga `7ae95310` dumped without warp.

- **First dancer scene (frame 2500):** the silhouette's plane is a clean,
  smooth figure (`f2500_plane1_first_scene_clean.png`). The stripes inside
  the figure are the ring pattern's holes showing through — the demo's own
  composition, as Amiberry's screenshot of 2026-09-30 showed too.
- **Blue/white dancer scene (frame 6750):** every silhouette plane has
  **sawtooth edges** (`f6750_plane1_teeth_zoom_reference.png`). The teeth
  are the exclusive fill running over edges that are **not a closed
  outline**: before the fill, plane 4 holds short slanted strokes, not a
  polygon (`f6750_plane4_before_and_after_fill_reference.png`).

## What was verified about the machine

1. **The line rasteriser equals the AHRM's own programme** (node0128:
   octant code, `BLTAPT = 4dy−2dx`, `AMOD = 4(dy−dx)`, `BMOD = 4dy`, SIGN,
   one dot per row with SING) **pixel for pixel over 400 random segments in
   both directions** (`line_probe.c`); and the 55 line blits of frame 6750,
   re-executed by that programme in software from the registers the demo
   wrote, give **the same 746 pixels** our blitter wrote (0 differ).
2. **The exclusive fill equals a reference fill byte for byte** over the
   whole plane of frame 6750 (`fill_probe.c`: carry toggles on each set
   bit, right to left, per row).
3. So the strokes are **what the demo's registers describe**. The demo's
   line routine (`$040D26`) is byte-identical to the first scene's
   (`$050AEA`) except for a preamble: `cmpi.l #$44874,$40E48 ; bne ; exg
   d1,d3` — **for the animation sequences whose data base is `$44874`
   (36 of the part's 71 table entries) the demo swaps the two y
   coordinates before drawing**. With that swap the end point of each edge
   takes its y from the previous vertex and its x from the next: exactly
   the strokes observed (`f6750_line_registers_as_programmed.txt`; the
   re-execution with the swap reproduces the recorded registers where
   without it none match). The base `$44874` is one of the two bases the
   part's sequence table alternates between; it is the demo's own data,
   not a value of our machine's making.
4. **vAmiga draws the same sawtooth figures in the same scene**
   (`vamiga_f6700_6730_6760_6790_same_scene.png`, its frames 6730 and
   6760), with the same noise texture. The sequences that do not carry the
   swap are clean on the Reference (`f6800_f7000_reference_clean_sequence.png`).

## What this leaves

Two readings remain, and only a capture decides between them:

- **(a)** the sawtooth is the demo's own look in this scene — a 1992
  "shattered" effect made by the deliberate swap — and Amiberry draws it
  too; then this scene is not a defect of the Reference.
- **(b)** Amiberry draws a clean figure here; then the difference is
  upstream of the blitter (the vertex data the demo streams and decodes,
  or a CPU result), because the blitter has been shown to execute the
  registers exactly.

**Asked of Francesco:** an Amiberry cycle-exact screenshot of this scene
(t ≈ 2:10–2:30, the dancer with the blue trail over the dark noise) — and,
for each other scene he counts among the artefacts, one screenshot with
its time, so that each can be taken apart the same way. The record stays
at Gate 0 until then.
