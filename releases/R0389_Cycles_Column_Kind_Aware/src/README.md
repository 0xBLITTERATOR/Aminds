# R0389 — Source Changes

- `tests/vectors/am68k_vectors.c` — the cycles comparison switches on
  KIND and reports six counts; `cyc_ok` becomes "not contradicted".
- `src/machine/am_cpu.c`, `divs_w_finish` — one missing
  `timing_publish_cell` on the general overflow exit. The comment at
  the site names the two sibling paths that already published and
  DIVU's equivalent, so the omission cannot read as a decision.
