# R0352 — Bare-Metal Target Validation: Not Applicable

R0352 wires the CPU's memory accesses to the machine's colour clock. It
is entirely host-side machine-model work: `src/hal/**` and
`src/bootstrap/**` are at zero diff, no HAL boundary is crossed, no
platform service is used, and nothing in the new bus module depends on
any property of the host or of the eventual target beyond C17 itself.
`src/machine/` remains free of dynamic allocation and of function
pointers, so nothing here changes what the freestanding target can
build.

There is nothing to validate on physical Raspberry Pi 4 hardware for
this Release.

**What this Release does hand forward to eventual target work**, so it
is recorded rather than assumed away: the machine now consumes real
machine time per instruction, which is the quantity a future platform
pacer will have to align with a host tick. That pacer is platform-layer
by ADR-0013's own Consequences, does not exist, and is not this
Release's business.

This folder exists only to keep the Standard Release Directory Structure
(Manifest Sec 30.2) consistent across every Release.
