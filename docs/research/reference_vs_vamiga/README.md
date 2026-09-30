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
