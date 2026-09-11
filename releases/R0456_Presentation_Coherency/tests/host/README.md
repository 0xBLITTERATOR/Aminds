# R0456 — host checks

- The cross builds, default and profile, with warning sets identical to
  main's.
- `tools/check_rpi4_boot_image.sh`, with a new **source-level** clause:
  `am_fb_rpi4_flip`'s body cleans before its single-buffer early return and
  before it posts. A mutation pair must each FAIL the clause: the clean
  removed, and the clean placed after the post or after the return
  (ADR-0052 A1.5).
- Host `verify`: its content is unchanged (the model does not change). It
  recompiles `am_fb_rpi4.c` (`test_colour_lut`, `-Werror`), so that file
  stays clean.
