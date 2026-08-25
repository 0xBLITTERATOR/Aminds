# R0393 — Source Changes

`src/machine/am_cpu.c`:

- `div_publish_zero_divide_entry`, new and shared, with the derivation
  and the two Table 8-4 basic values as named constants.
- `divu_w_finish` and `divs_w_finish`: one call each, on the
  zero-divisor path after `am_cpu_raise_exception` succeeds.

Nothing else. The flag logic was measured correct against the PRM and
left alone (Sec 6.5).
