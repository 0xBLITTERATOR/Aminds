# R0384 — Source Changes

`src/machine/am_cpu.c` only.

- `program_access_function_code`, `data_read16_program`,
  `data_read32_program` — new, carrying the convention and its
  falsifying trigger in their own comment block.
- 49 read sites in the `_pcdi` / `_pcix` handlers.
- `ea_read`, for mode 7 registers 2 and 3.
- `movem_[wl]_er_transfer` gains a `program_space` flag; the four
  PC-relative MOVEM forms pass it.

No header change, no dispatch row, no timing cell changed.
