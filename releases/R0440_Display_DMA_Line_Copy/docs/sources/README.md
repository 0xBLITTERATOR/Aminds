# R0440 — platform sources (fetched 2026-09-06)

- **BCM2711 ARM Peripherals** — https://datasheets.raspberrypi.com/bcm2711/bcm2711-peripherals.pdf
  (1,329,416 bytes, sha256 `d6e16ea089a1716e80621f99a26e130a2379f0a81d945dc22e4f80dc49dcdc78`). Not stored; the two text
  extractions below were produced from it by FlateDecode stream
  decompression (no PDF tool on the host), text operators only, page
  markers kept; ligatures/apostrophes may appear as `Ã`. Quotations in
  the Gate 0 record and ADR-0048 are from these files.
  - `bcm2711_ch4_dma_controller.txt` — chapter 4, DMA Controller
    (4.1 Overview through 4.3 AXI Bursts), lines broken at table markers.
  - `bcm2711_1.2.4_legacy_master_addresses.txt` — §1.2.4 and the start
    of §1.3.
- **Mailbox property interface** — the `raspberrypi/firmware` wiki,
  https://raw.githubusercontent.com/wiki/raspberrypi/firmware/Mailbox-property-interface.md
  (29,399 bytes), stored verbatim as `firmware_mailbox_property_interface.md`.
  - `bcm2711_1.2.3_arm_physical_addresses.txt` — §1.2.3 (added at Gate 2
    attempt 2: it carries the datasheet's one "uncached" sentence about
    the RAM bus window — "the uncached bus address range on the VideoCore
    starting at 0x0_0000_0000" — which the record now quotes; the
    0xC000_0000 window is called "the 1G uncached range" in chapter 4).
