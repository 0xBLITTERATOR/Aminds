# R0382 — Source Changes

`src/machine/am_cpu.c` only.

- `data_read32_low_word_first` and `data_write32_low_word_first` — new,
  carrying the measured rule in their own comment block.
- `handle_addx_l_pd`, `handle_subx_l_pd` — six accesses redirected.
- `ea_write` — the long write at mode 4 only.

No header change, no dispatch row, no timing cell changed.
