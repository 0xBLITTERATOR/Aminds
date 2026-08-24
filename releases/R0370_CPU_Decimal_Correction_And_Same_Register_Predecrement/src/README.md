# R0370 — Source Changes

`src/machine/am_cpu.c` only.

- `bcd_floor_div16`, `bcd_add`, `bcd_sub` — three new file-local
  functions carrying the derivation, the validation and the disclosed
  asymmetry in their own comment block.
- Twelve inline decimal-correction blocks replaced by calls to them
  (`handle_abcd`, `handle_abcd_pd`, `handle_sbcd`, `handle_sbcd_pd`, and
  the eight `handle_nbcd*`).
- Eight `-(Ay),-(Ax)` handlers corrected for the same-register case
  (`abcd_pd`, `sbcd_pd`, `addx_b/w/l_pd`, `subx_b/w/l_pd`).

No header change. No dispatch row added or removed. `am_memory.*`,
`am_machine.*` and `am_status.h` show empty diffs.
