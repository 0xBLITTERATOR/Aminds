# R0368 — Bare-Metal Target Validation: Not Applicable

This release adds two instruction forms to the CPU model. It touches no
HAL, no `src/hal/rpi4/`, and nothing platform-specific; the machine
model is platform-independent by construction and validated host-side.

**Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
performed by Francesco alone.** This release does not request it.
