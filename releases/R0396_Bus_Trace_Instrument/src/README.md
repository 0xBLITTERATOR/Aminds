# R0396 — Source Changes

- `include/aminds/am_bus.h` — the trace types, the hook field, and
  `attach` / `detach` / `compare`.
- `src/machine/am_bus.c` — the record helper, the wait counter, the
  grant hook, the boundary hook, and the three new functions.
- `include/aminds/am_chipset.h` + `src/machine/am_chipset.c` —
  `AM_SLOT_CPU_ELIGIBLE`, the single definition of the parity rule that
  R0395 promised.

**No function signature changed anywhere**, exactly as R0352's own
comment predicted when it kept `address` and `is_write` in the
parameter list against this day.
