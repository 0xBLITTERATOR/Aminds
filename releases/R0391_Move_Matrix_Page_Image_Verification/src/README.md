# R0391 — Source Changes

`src/machine/am_cpu.c`, three places:

- `k_timing_move_l` row `(d16,PC)`, column `(xxx).L`: `{0,0,0}` becomes
  `{32u, 5u, 2u}`, with the tables' own comment rewritten to record the
  resolution, the page-image provenance, and why the read count stays
  anomalous.
- the dispatch row's `publishes_timing` gate: `0u` to `1u`.
- `handle_move_generic`'s withheld-cell guard: kept, with a comment
  stating plainly that it now never fires and why it stays - it is the
  mechanism, not a patch for one cell.
