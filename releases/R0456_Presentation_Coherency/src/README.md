# R0456 — source contribution

To be written at Gate 3, in `src/hal/rpi4/` (ADR-0052 A1, revision 3):
- in `am_fb_rpi4.c/.h`: the clean inside `am_fb_rpi4_flip`, keyed on its
  `parity` argument, before any early return, with the wait hook every
  1,024 lines; the clear inside `am_fb_rpi4_init`; the `CTR_EL0` stride
  and the alias-bit check; the last-flipped parity;
- in `main.c`: `gov_prime` starting on the other half; the R-PO paced run
  clearing `g_gapo_armed` before it starts (N-6); the paced R-PO audio
  print; and the re-worded D5 rule (capacity ≥ 1.15×, Francesco's bar);
- `tools/check_rpi4_boot_image.sh`: the source-level clause.
