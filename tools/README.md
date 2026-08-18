# tools/

Developer tooling (scripts, generators, future cross-compilation
toolchain files) will be added here starting with R0002. Empty in R0001
by design — see the Release Document, Section 4 ("Excluded").

- `rpi4-baremetal.toolchain.cmake` (R0123) — CMake toolchain file for
  cross-compiling `src/hal/rpi4/` for the Raspberry Pi 4 reference
  platform. See that directory's own `CMakeLists.txt` for usage.
- `check_rpi4_boot_image.sh` (R0123) — Host-Side Automated Validation
  for the bare-metal bring-up build (static ELF/objdump checks), since
  a freestanding target has no C library to run the usual test harness.
