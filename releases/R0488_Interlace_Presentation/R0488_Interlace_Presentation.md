# R0488 — Interlaced fields woven into the 512 rows (ADR-0058 Amendment A2)

**OPENED 2026-09-22** under Manifest §28.3 (a validated machine behaviour's
*presentation* changes; a Platform Output convention is amended) on
Francesco's report the same day: the demo's opening pictures *"ballano"* on
Aminds and stand still on Amiberry. Owner: Platform Output. Register:
**R-VID1**.

## Gate 0 — what was found

Reproduced on the host before any explanation was written: with the display
sink attached and every published line hashed (`tools/run_frames.c`),
Capricorn One at frames 2240–2247 (`bplcon0=$C004`, LACE set) shows **every
field identical to the field two back and 122 lines different from the
field one back** — an interlaced picture, correctly produced. The board's
sink draws every field at rows `2·(vpos−44)` and `+1` (`fb_on_line`,
progressive by D3), so the two fields overwrite each other at 50 Hz.
**ADR-0058 D6.3's trigger — "interlaced software in scope" — has fired.**

## Gate 1 — the decision

`docs/adr/0058-display-fidelity-mapping.md`, **Amendment A2**: under LACE a
line goes to one row, `2·(vpos−44) + parity`, parity 0 for the long field
(`lof = 1`, the odd field, the picture's line 1 — AHRM node0074 + node02CD,
F-IP1) and 1 for the short; the parity reaches the sink once per field from
the timing's flop; each line is written to both of the flip's buffers so
both stay woven; LACE clear keeps today's doubling. **PROPOSED, awaiting
Francesco's ratification (§6.3).**

## Gate 2 — blind review

`docs/gate2_blind_review.md`.

## Gates 3–5 — after ratification

`am_fb_rpi4.c`: `am_fb_rpi4_set_field`, the parity row and the two-buffer
store under LACE; `main.c`: the per-field read of `timing.lace/lof` at the
governor boundary. Host test in this release's `tests/host/`: the row
mapping over both LACE states and both parities, the transitions, and the
frame dumper's field-to-field stability through the sink's mapping. Board:
Francesco's one boot — the pictures stand still.

## Status

ADR-0058 A2 drafted; Gate 2 in progress.
