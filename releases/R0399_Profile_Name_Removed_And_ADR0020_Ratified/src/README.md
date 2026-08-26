# R0399 — Source Changes

- `include/aminds/am_machine.h` — the `name` member and its comment
  block removed; the type's own comment now records why the rule has no
  exception and what answers Manifest §15.3 instead.
- `src/machine/am_machine.c` — two initialisers reduced to one member
  each.

No API change: `am_machine_profile_t` remains public, both externs
remain, both entry points are untouched.
