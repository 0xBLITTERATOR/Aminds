# R0360 — Source Changes

- include/aminds/am_cpu.h — 11 opcode mask/match pairs with their
  derivation and the registration note pointing at Release Document
  Sec 5.
- src/machine/am_cpu.c — 11 timing cells (UM Tables 8-2/8-3/8-4), 11
  handlers (established idioms with operand roles recombined), 11
  dispatch rows appended; the table grows 1,165 → 1,176 with the
  all-attached invariant intact.
- Test files per tests/README.md.

Zero-diff: am_memory.*, am_bus.*, am_timing.*, am_chipset.*,
am_machine.*, am_status.h, CMakeLists.txt, src/hal/**,
src/bootstrap/**, every other suite and release folder.
