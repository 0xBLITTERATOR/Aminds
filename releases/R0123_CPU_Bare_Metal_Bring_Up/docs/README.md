# Docs — R0123

## New ADR

**Yes** — [ADR-0008](../../../docs/adr/0008-bare-metal-bootstrap-hal-boundary.md),
the first new ADR since ADR-0007 (R0007) and the first architectural
decision of any kind since R0006 (117 consecutive Releases, R0006
through R0122, all reasoned "no new ADR needed"). This is deliberate,
not a lapse in that streak's own discipline: R0123 is the first Release
to introduce platform-specific code at all, which is exactly the kind
of new architectural boundary the Manifest's own authority hierarchy
requires a recorded decision for, not a mechanical extension of an
already-proven mechanism the way every one of those 117 prior Releases
was.

ADR-0008 records two decisions:

1. All Raspberry Pi 4 platform-specific code is confined to
   `src/hal/rpi4/` from this Release forward — establishing, for the
   first time, the HAL boundary the Manifest (Sec 14.4) has always
   required in principle.
2. The full abstract HAL *interface* (host-side mock + target-side real
   implementation duality) is deliberately deferred, since no component
   of the emulation core has a real reason to call one yet — mirroring
   ADR-0004's own reasoning for deferring the Machine Bus abstraction
   until a subsystem genuinely needed to communicate with another.

## Build system

The bare-metal build is a fully independent CMake project rooted at
`src/hal/rpi4/CMakeLists.txt`, configured via
`tools/rpi4-baremetal.toolchain.cmake` as a completely separate build
directory (`build-rpi4/`) from the host-side native build (`build/`).
The root `CMakeLists.txt` has zero diff from this Release — the
existing 8073-check host-side `verify` pipeline (every prior Release,
R0001-R0122) is completely unaffected.

The one exception is `tests/check_no_dynamic_allocation.sh`, extended
to also scan `src/hal/` (a freestanding target has no heap at all, so
the "no dynamic allocation" rule applies there even more strictly than
in the host-side emulation core) — a small, well-scoped extension of an
existing architectural check, not a new rule.
