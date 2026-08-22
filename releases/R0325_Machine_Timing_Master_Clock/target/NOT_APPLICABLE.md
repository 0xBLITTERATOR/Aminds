# R0325 — Bare-Metal Target Validation: Not Applicable

R0325 changes the timing subsystem and the machine coordinator only.
`src/hal/rpi4/main.c` (R0123) has, by its own header comment, "No
connection of any kind to aminds_machine / the emulation core" — verified
by reading it during this Release's Gate 0 — and nothing under `src/hal/`
is modified (zero diff, verified at Gate 4).

There is therefore nothing to validate on physical Raspberry Pi 4
hardware for this Release. The first Machine Timing-related Release with
a Target-Side-applicable validation will be the one that connects
`am_machine_t` to the board and paces it against a HAL hardware tick
(`docs/machine_timing_architecture.md`, Sec 11) — and that step is
Francesco's alone to perform.

This folder exists only to keep the Standard Release Directory Structure
(Manifest Sec 30.2) consistent across every Release.
