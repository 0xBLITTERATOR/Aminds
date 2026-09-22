# R0488 — Gate 2 blind review of ADR-0058 Amendment A2

Independent reviewer (Opus, read-only, adversarial), on revision 1 of the
amendment; every finding re-verified by the session at the source before
being applied.

## Attempt 1 — verdict FAIL (26 citations checked; the host measurement independently rebuilt and reproduced)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | A2.D3 ("write to both buffers") makes every laced field write the half on screen — **ADR-0052 A1.1 (RATIFIED): "during a paced run NOTHING WRITES THE HALF ON SCREEN"**; the rejection of alternative (i) for tearing was self-contradictory; the flip becomes ceremonial; a zero-copy alternative that keeps A1.1 — flip once per field pair — was absent | `0052` A1.1; `main.c:1026–1033`; `am_fb_rpi4.c:729–751` | A2.D3 rewritten as **two options, both exact, Francesco's choice**, (b) recommended; the Amends list names A1.1 under (a) only |
| B-2 | node0045 cited as "(BPLCON0)" and quoted without "in BPLCON0" — it is the VPOSR/VPOSW summary; LOF is VPOSR's bit, the auto-toggle control is BPLCON0's LACE | `ahrm_full/node0045.html` | corrected; node0022 named as BPLCON0's row |

### Conditions, all applied

C-1 node02CD is hires, `BPL1MOD = 80`; $50 is one hires line — corrected.
C-2 no Gate 0 record and an incomplete sweep — `gate0_research.md` written
with every hit dispositioned; node005C, node0069, node015F, node004D added.
C-3 F-IP1 decomposed: leg 1 SOURCED (node0074/005C/0069), leg 2 INFERRED
from node02CD with its premise stated (the VPOSR read names the field about
to be drawn); **the reviewer's host discriminator reproduced by the session**
— the first run inverted it by latching `lof` at `on_frame` (after the wrap
toggles the flop), the corrected instrument reads 76,608 vs 116,790, ratio
1.52, F-IP1's weave the smoother. C-4 A2.D2's guarantee restated (the
44-line margin, the flop read after the wrap) and ADR-0044 D1's named
`on_frame` extension declined explicitly. C-5 the Amends list built from a
sweep (D3, D5, D6.3; ADR-0044 D1/D5; ADR-0052 D6 C4; A1.1 under (a); the two
in-place comments). C-6 D6.3 and D6 C4 close at the freeze, not now.
C-7 C-IP1 and F-IP1 given owners; R-VID1 updated. C-8 the capture committed
(`host_capture_frames_2236_2247.txt`).

### Minors, all applied

M-1 the dumper's "two back" line printed 0 before it had two frames — now
says so. M-2 the LACE 0→1 transition stated per half. M-3 D6.3's wording
("takes one field") recorded as corrected, not as standing. M-4 the state
file's D6.3 quote trimmed to the ADR's words. M-5 the short-grant guard
specified (`top + parity < height` under LACE).
