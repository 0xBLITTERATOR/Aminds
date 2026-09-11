# R0449 — source contribution

*Added 2026-09-11 by R0455 (Documentary Consistency) to complete this folder's Manifest §30.2 structure.*

On branch `release/r0449-kickstart-cold-start` (not merged until its Gate 5):
- `src/hal/rpi4/CMakeLists.txt`: the `AMINDS_KICKSTART_ROM` path with its fail-closed refusals and sha check;
- `src/hal/rpi4/guest.c/.h`: `guest_run_kickstart`;
- `src/hal/rpi4/main.c`: the Kickstart stage.

The per-file account is `docs/gate3_notes.md` on that branch.
