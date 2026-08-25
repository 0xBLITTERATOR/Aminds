# R0394 — Source Changes

- `include/aminds/am_machine.h` — `am_machine_profile_t`, the two
  extern profiles, `am_machine_init_with_profile`, and one pointer
  field on `am_machine_t`. `AM_MACHINE_VIDEO_STANDARD` removed.
- `src/machine/am_machine.c` — the two profile definitions;
  `am_machine_init` delegates; the standard comes from the profile.

The `name` member is a fixed array rather than a pointer, so a profile
lands in `.rodata` instead of writable `.data` - see docs/ R-4.
