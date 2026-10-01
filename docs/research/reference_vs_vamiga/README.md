# The Reference against vAmiga headless — research notes (Roadmap §6)

**2026-09-30.** vAmiga (`7ae95310`, built headless in the session's scratchpad
from the pinned commit, driven only through its public API by a small
frame-dump driver; nothing of it enters this tree) is used as a
**hypothesis-grade** frame-by-frame cross-check of the Reference, on the
same ROM and ADFs read in place. It found R0505 (the Copper SKIP's instant)
and R0506 (the 68000's slot parity) on *State of the Art*.

- `capricorn_one_frames_*.png` — *Capricorn One*, left the Reference, right
  vAmiga, every 1000 frames from 500: the scenes match (title, picture,
  logo, ribbon, Karla Gilbert, the tunnel, the end); the two timelines differ
  by a few hundred frames in both directions, to be re-measured once R0506
  is decided, since the 68000's slot rule moves every timing.
- vAmiga's texture is 912 × 313 ABGR with its own horizontal cut-out; the
  Reference's line is 912 units; the sheets scale both by 2:1 horizontally.

## 2026-10-01 — *State of the Art*, the first frames of the first dancer scene (R0506 engine)

Francesco placed the "fingers" artefact in the very first frames of the
first dancer scene (*"le Dita sono proprio quelle dei primi frame"*,
2026-09-30). Examined on the host with the R0506 arbiter in force, against
vAmiga `7ae95310` headless dumped **without warp** over the scene's opening
(warp mode updates vAmiga's texture only every ≈ 17 frames, so warp-mode
dumps cannot be aligned frame by frame).

- **Alignment.** Both machines go black between the Spaceballs dragon and
  the dancer: the Reference from frame 2222 to 2388 (166 frames), vAmiga
  for the same length within the instrument's resolution. The dancer's
  first frame is Reference **2388** ↔ vAmiga texture **2314**; the black
  fraction of the next five frames matches pairwise at that offset of 74
  (0.93, 0.92/0.91, 0.89, 0.87, 0.85). The offset is boot and disk time
  (the text screens appear ≈ 100 frames apart, the dragon ≈ 116).
- **What the scene's opening is.** A zoom-out: the silhouette starts as a
  close-up filling the display (a rounded top edge, the ring pattern in a
  strip above it and at the right) and pulls back to the full figure over
  ≈ 60 frames while the palette fades in
  (`sota_first_dancer_frames_reference_*.png`,
  `sota_first_dancer_zoomout_reference_2424_2448.png`). **No fingers and no
  finger gaps occur in the Reference's first 60 frames**; the silhouette's
  edges are smooth at full resolution
  (`sota_first_dancer_topband_*.png`, top two rows).
- **vAmiga draws this opening differently** (`sota_first_dancer_frames_vamiga_*.png`):
  two black shapes with a vertical strip of pattern between them, the
  pattern alternating bright and dim on successive frames, and the
  geometry offset from ours by ≈ 70 lores pixels beyond its texture origin.
  This is the same scene in which the 2026-09-30 sheets found vAmiga the
  odd one out against Amiberry's screenshot of the whole figure, so vAmiga
  does not arbitrate here.
- **What is needed:** a photograph of the board, or an Amiberry capture,
  of the first two or three seconds of this scene (`NEXT_BENCH_SITTING.md`
  item 3). If the board shows fingers where the host shows a torso
  close-up, the difference is in the machine and the host frames above are
  the reference to diff against; if it shows the same close-up with
  streaks, the streaks are the target.

Method note: the vAmiga dumper gained a range mode (`lo-hi`) that turns
warp off 40 frames before the range and writes every distinct texture by
its own number; it is a scratchpad instrument, not repository code.

### Correction, 2026-10-01 07:30

The section above is superseded in two points. The fingers Francesco meant
are in the demo's **opening hands scene** (frames ≈ 440–1290), not in the
first dancer scene; and Amiberry's clean captures of that scene were taken
with a faster CPU setting — **in cycle-exact 1× Amiberry draws the same comb
of hand outlines the Reference draws**. The mechanism and the measurements
are in `releases/R0507_Blitter_Idle_Cycles/`, closed at Gate 0 with no
change. vAmiga, which never drops a step there, is the odd one out.

## 2026-10-01 — *Capricorn One* re-measured on the R0506 engine

Promised above ("to be re-measured once R0506 is decided"). Both machines
sampled every 100 frames to 12,000 (the Reference's own frame count;
vAmiga's texture number, which runs ≈ 22 behind its Agnus frame), scenes
classified by colour signature:

| scene change | Reference | vAmiga (texture) |
|---|---|---|
| title → dark | 300 | 200 |
| dark → picture | 1000 | — (vAmiga's border is not black; same class) |
| light scene starts | 2200 | 2100 |
| light scene ends | 3500 | 3500 |
| first red scene | 9000–9200 | 9000–9100 |
| second red scene | 11400–11900 | 11300–11800 |

Every boundary agrees within the 100-frame grid; the "few hundred frames
in both directions" of 2026-09-30 is gone with the parity rule. *Capricorn
One* is therefore in step with vAmiga over its whole run, as *State of the
Art* is at its end frame.
