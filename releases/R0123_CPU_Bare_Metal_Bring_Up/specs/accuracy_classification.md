# Accuracy Classification — R0123

- **Cycle-accurate:** Not applicable — this Release contains no MC68000
  emulation of any kind. It is host-platform bring-up code only.
- **Functionally accurate:** Yes, with respect to the Raspberry Pi 4
  (BCM2711) itself: the boot entry address, core-parking logic, and
  PL011 UART0 register sequence are derived from the official BCM2711
  peripherals datasheet and independently cross-checked sources (see
  `specs/uart0_pl011_driver.md`), not guessed or copied unverified from
  an earlier Pi generation's own tutorial.
- **Historical (Amiga) fidelity:** Not applicable — this Release
  reconstructs no Amiga hardware behavior whatsoever (Manifest Sec
  14.4, "The HAL must never contain Amiga hardware behavior").
- **Bus-width accurate:** Not applicable to this Release's own scope —
  it does not touch `am_memory_t` or the interim flat Memory model at
  all.
