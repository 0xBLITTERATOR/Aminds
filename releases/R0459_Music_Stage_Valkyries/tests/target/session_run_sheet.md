# R0459 — target run sheet (prepared 2026-09-11)

The images are in `~/aminds-target-images/`, never pushed. They carry
`main` (R0449, R0456, R0458, with polled audio: R0454 does not ship) and
R0459's music stage, which plays after the scale.

| boot | file | size | sha256 |
|---|---|---|---|
| 1 | `kernel8-r0459-ks.img` (the music, then Kickstart) | 795,620 B | `3598faa0e6fe1259…` |
| 2 (optional) | `kernel8-r0459-rpo.img` (the music, then R-PO) | 538,364 B | `1f1c231ba953a788…` |

One boot is enough for the music. The R-PO image only repeats the stage
before the measurements.

**What to listen for,** after the scale, at the line `[R0459 MUSIC]
LISTEN NOW (30 s)`:
- **The Valkyrie theme**, recognisable, in tune and in time, for 30 s,
  fading out at the end.
- **Stereo:**
  - LEFT: the theme (bright) and the fast "whirl" of repeated notes (soft);
  - RIGHT: the theme an octave lower and the bass on the three beats of
    each bar.
- **No clicks, no gaps.**

**Paste the log** through the `[R0459 MUSIC]` counters line (want
`fifo_empty_drains=0` and `paced ratio=100`) and the health line after
it.
