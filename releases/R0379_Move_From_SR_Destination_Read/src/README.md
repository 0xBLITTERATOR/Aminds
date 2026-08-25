# R0379 — Source Changes

`src/machine/am_cpu.c` only.

- `ea_write` gains `read_destination_first`; both call sites updated.
- The seven `handle_move_sr_dest_*` memory forms perform the
  destination read before the write.

No header change, no dispatch row added or removed, no timing cell
changed — the cells were already right; the handlers were not.
