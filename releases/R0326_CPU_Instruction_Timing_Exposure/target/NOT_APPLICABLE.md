# R0326 — Bare-Metal Target Validation: Not Applicable

R0326 adds documented-timing exposure state to the CPU subsystem and
touches nothing else. `src/hal/rpi4/main.c` (R0123) has, by its own
header comment, no connection of any kind to the emulation core, and
nothing under `src/hal/` is modified (zero diff, to be verified at
Gate 4). The machine remains unwired (ADR-0006 posture); no real-time
or platform behavior exists to validate.

There is therefore nothing to validate on physical Raspberry Pi 4
hardware for this Release. The first Machine Timing-related Release
with Target-Side-applicable validation remains the one that connects
`am_machine_t` to the board and paces it against a HAL hardware tick —
and that step is Francesco's alone to perform.

This folder exists only to keep the Standard Release Directory
Structure (Manifest Sec 30.2) consistent across every Release.
