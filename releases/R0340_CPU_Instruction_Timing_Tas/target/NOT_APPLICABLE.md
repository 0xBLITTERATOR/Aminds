# R0340 — Bare-Metal Target Validation: Not Applicable

R0340 attaches timing data to CPU dispatch rows only. It touches no HAL
boundary (`src/hal/**` at zero diff), no Machine layer (zero diff on
`am_machine.*`), and is reachable only from host-side test code —
nothing is wired into `am_machine_step`, and the published values have
no effect on the machine's observable execution timeline until the
future bus-wiring Release (ADR-0015) charges them — including the
locked-bus-cycle atomicity S-2 names as that Release's own future
obligation.

There is nothing to validate on physical Raspberry Pi 4 hardware for
this Release.

This folder exists only to keep the Standard Release Directory Structure
(Manifest Sec 30.2) consistent across every Release.
