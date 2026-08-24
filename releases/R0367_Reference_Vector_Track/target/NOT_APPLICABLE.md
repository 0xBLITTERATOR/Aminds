# R0367 — Bare-Metal Target Validation: Not Applicable

Permanently, not pending.

This release is host-side development infrastructure. It requires a
16 MiB flat host array standing in for the machine's address map, and
an external ~138 MB corpus read from the host filesystem. Neither
exists on the target, and neither should: the point of the harness is
to compare the CPU model against an independent implementation, which
is a development activity, not a runtime one.

Nothing in this release reaches `src/hal/rpi4/` or changes any
behavior that runs on hardware.

**Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
performed by Francesco alone.** This release does not request it,
because there is nothing here for it to validate.
