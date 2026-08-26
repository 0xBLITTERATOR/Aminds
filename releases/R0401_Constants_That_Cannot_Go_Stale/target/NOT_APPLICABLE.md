# R0401 — Bare-Metal Target Validation: Not Applicable

No HAL file changed - checked, per spec S-11 (R0398).

One HAL-adjacent note, recorded because this release touched
`amcheck`: configuring the ROOT CMake project with the bare-metal
toolchain fails to link `amcheck`, which needs libc. That is
**pre-existing and by ADR-0008's design** - the HAL has its own build
directory, and that is what produces `kernel8.img`. R0401 did not cause
it; verified against the prior state.

**Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
performed by Francesco alone.**
