# R0351 — Bare-Metal Target Validation: Not Applicable

R0351 attaches timing data to CPU dispatch rows only. It touches no HAL
boundary, no Machine layer, and is reachable only from host-side test
code — nothing is wired into `am_machine_step`, and the published values
have no effect on the machine's observable execution timeline until the
bus-wiring Release (ADR-0015) charges them.

There is nothing to validate on physical Raspberry Pi 4 hardware for
this Release. This folder exists only to keep the Standard Release
Directory Structure (Manifest Sec 30.2) consistent.
