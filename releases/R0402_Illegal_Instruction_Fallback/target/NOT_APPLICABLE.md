# R0402 — Bare-Metal Target Validation: Not Applicable

CPU dispatch and host instruments. `src/hal/rpi4/main.c` carries a
status-name string for `AM_ERROR_OPCODE_NOT_IMPLEMENTED`, which remains
correct - the enum still exists.

**Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
performed by Francesco alone.**
