# R0557 Gate 0 — evidence kept beside the findings

Everything here is a tool or a text trace. No ADF-derived pixel, no ROM or ADF byte is committed. Crops and frame dumps are in `/home/francesco/aminds-build/r0557-research/` (outside the repository).

- `trace_patch.py` — the scratch instrumentation (applied to a clone of `main` at `dc3e5c74` in `/home/francesco/aminds-build/r0557-scratch`): blit trace (S/E/W lines) and window-selected PPM frames. The sprite-DMA probes (a per-delivery log, a per-slot state log, `RX_SPRMIN`, `RX_SV8`, `RX_NOSPR`) were added by hand to that clone and are described in `gate0_findings.md` §3; the clone is scratch, not a deliverable.
- `ppm2png.py`, `sheet.py`, `runs.py`, `pdiff.py` — PPM to PNG, contact sheet, black-run lengths per row, pixel-diff count. (No PIL or numpy on this host.)
- `copper_sprite_excerpt.txt` — text excerpt of the Copper's per-line sprite writes and the sprite DMA deliveries (register numbers, values; no demo graphics).
