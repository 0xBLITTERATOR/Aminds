# R0456 — host checks

- The cross builds, default and profile, with warning sets identical to
  main's.
- `tools/check_rpi4_boot_image.sh`, with a new clause: `gov_present_and_track`
  contains a flush before the flip.
- Host `verify` unchanged: the model does not change.
