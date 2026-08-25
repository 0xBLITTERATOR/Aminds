# Specification — Machine Profiles

## S-1 — A profile describes a machine that existed

Read-only, `const`, no setters. It is not a settings object, and no API
lets a caller assemble a machine that never shipped.

## S-2 — A profile carries exactly what it controls

A field that describes without controlling is a second source of truth.
Memory geometry is compile-time by construction (static storage, no
dynamic allocation), so it is **not** a profile field until the memory
system takes geometry at run time.

**This rule is what keeps the mechanism from drifting into a wish
list.** Adding a field requires showing what it controls.

## S-3 — A machine records its profile by pointer, never by copy

A copy could be mutated after init; a pointer cannot make the machine
disagree with the profile it names. Components ask the machine.

## S-4 — No profile is not a default

`am_machine_init_with_profile(m, NULL)` returns
`AM_ERROR_INVALID_ARGUMENT`. A machine with no profile would have no
answer when a component asks what it is, and silently defaulting to PAL
would make that failure invisible.

`am_machine_init` remains the one place that names the reference
machine.

## S-5 — Normative: `const` is a language guarantee, not a placement one

A `const` object containing a pointer carries a relocation and lands in
writable `.data`. For data that is conceptually ROM on a bare-metal
target, prefer in-struct arrays over pointers, and **verify placement
with `nm` rather than assuming it** — measured here, and cross-checked
against `k_opcode_table` (`d`, function pointers) versus the timing
cells (`r`, pure integers).
