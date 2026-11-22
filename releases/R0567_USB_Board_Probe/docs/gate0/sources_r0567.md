R0567 SOURCES - every source this Gate 0 consulted, its pin, its grade, its use;
and the repository sweeps with their dispositions (protocol A-i, A-ii)
================================================================================

Grades are ADR-0088's (RATIFIED 2026-11-22), not proposed here. Retrieval
2026-11-23 unless stated. Local copies are OUTSIDE the repository; only the short
extracts of ev_extracts.txt are committed.

A. NEWLY PINNED AT THIS GATE 0
------------------------------

S-MBOX (VENDOR, ADR-0088 S3; its pin was owed at P2's Gate 0)
  Repository: https://github.com/raspberrypi/firmware.wiki.git (git clone,
  2026-11-23) -> /home/francesco/aminds-build/ref-notes-usb/r0567-sources/fw-wiki.
  HEAD at retrieval: c9e615a74d377a7e94ac2140336d1352941ef9a2 (2025-02-14 12:30:42
  +0530, "Updated Accessing mailboxes (markdown)").
  Mailbox-property-interface.md: last changed by 73641bb3cdd40d918927ebc83f5cf4892ea993b8
  (2023-12-07 09:16:51 -0800); blob 5b80b6a8099124f364655e7620f3c9d9733f3b89; 1,115
  lines; sha256 1197d7f52ae2ce6b731bb1ea8e1fce93df4395983629994069e71d498160dd8b.
  The SAME sha256 as releases/R0440_Display_DMA_Line_Copy/docs/sources/
  firmware_mailbox_property_interface.md (R0440's verbatim copy, from
  https://raw.githubusercontent.com/wiki/raspberrypi/firmware/Mailbox-property-interface.md):
  unchanged since R0440.
  Accessing-mailboxes.md at c9e615a7: sha256
  bdbd0a5535e67103a82bc5f65c058180aa93672ff26f9e09b30c235d8af629ac (consulted for the
  property channel's physical-address rule, :25).
  Cite as: "the mailbox wiki at 73641bb3 (blob 5b80b6a8)", file:line.
  Used for: the tag format's request word (E1), "unknown tags are ignored" (E2),
  get board revision (E3); its silence on the notify (X5).

B. ALREADY PINNED, USED HERE (pins unchanged)
---------------------------------------------

S-XHCI  (PRIMARY, ADR-0088 S1) Intel 868295 rev 1.2c, sha256 0b063180...15835190
        (re-verified 2026-11-23 on /home/francesco/aminds-build/ref-notes-usb/web/
        specs/868295); text layer spectxt/868295.txt. Pages cited in the record.
S-BCM   (PRIMARY, Manifest 4.3.1) BCM2711 ARM Peripherals rel. 4, sha256
        d6e16ea0...dc49dcdc78 (re-verified); §1.2.2-1.2.4.
S-DDI0487 (PRIMARY, Manifest 4.3.1; ADR-0073 S5) DDI 0487 M.d,
        /home/francesco/aminds-sources/ddi0487/DDI0487M_d_a-profile_architecture_
        reference_manual.pdf, sha256 80d589a4645feba6bdb9d77edfaf04d4394d5d5444a4c41f97cf4fdd20eee3d5
        (re-verified); D24.2.117 ISR_EL1 (PDF pages 9415-9416; E21).
S-LINUX (HYP, ADR-0088 S2) Linux v6.12 adc218676eef25575469234709c2d87185ca223a,
        /home/francesco/aminds-build/ref-linux (sparse; blobs re-verified 2026-11-23,
        equal to the research's list):
          drivers/pci/controller/pcie-brcmstb.c       9321280f (GPL-2.0+)
          drivers/firmware/raspberrypi.c              18cc3498
          include/soc/bcm2835/raspberrypi-firmware.h  73cac8d0
          drivers/reset/reset-raspberrypi.c           fa23db55
          drivers/usb/host/xhci-pci.c                 cb07cee9
          drivers/usb/host/pci-quirks.c               1f9c1b14
          include/linux/pci-ecam.h                    3a4860bd
          arch/arm/boot/dts/broadcom/bcm2711.dtsi     e4e42af2
          arch/arm/boot/dts/broadcom/bcm2711-rpi-4-b.dts 353bb50c
        Not in the sparse clone, not read at the pin: include/linux/pci_ids.h (the
        value of PCI_VENDOR_ID_VIA), include/uapi/linux/pci_regs.h (the PCIe
        capability's internal offsets).
S-LINRPI (HYP) raspberrypi/linux rpi-6.12.y dcc3a57b713fe33c33a9eba7e0704bc87aed6698:
          drivers/usb/host/xhci-pci.c                 0757c969 (:30, :43, :257-265,
          :464-473)
S-UBOOT (HYP) U-Boot v2026.10 5508406582f6f7120dce0c4b3059819a41788db2,
        /home/francesco/aminds-build/ref-uboot (sparse):
          drivers/pci/pcie_brcmstb.c                  1b03b0a7
          arch/arm/mach-bcm283x/msg.c                 05e1a02e
          arch/arm/mach-bcm283x/include/mach/mbox.h   35d4e2f0
        Not in the clone: the header defining PCIE_MSI_INTR2_MASK_SET and friends;
        drivers/reset/reset-raspberrypi.c (U-Boot's caller of the notify).
S-CIRCLE (HYP, consult-only, "decisione b") Circle Step51.1.1
        7a81e1b480fe7d19fc1fc695b89bff0a0848f44b, /home/francesco/aminds-build/ref-circle:
          lib/bcmpciehostbridge.cpp                   49013d91
          lib/usb/xhcidevice.cpp                      764cb74d
          include/circle/usb/xhciconfig.h             c35edfaa
          include/circle/bcmpropertytags.h            (:48 the tag)
S-RPDOC (VENDOR) raspberrypi/documentation 97485d97: usb-bus-on-raspberry-pi.adoc:34,
        boot-eeprom.adoc:315-316, revision-codes.adoc:130-371 (the bit layout),
        pcie.adoc (Pi 5 only, irrelevant), bootflow-eeprom.adoc (no statement on the
        PCIe state the bootloader leaves after an SD boot: U10 stays the board's).
S-RPEEP (VENDOR) rpi-eeprom 439fc2e9: rpi-eeprom-update:743-747; release notes
        (VL805 0x138C0).
R0566's records (branch r0566-gate0 at 4e878305): ADR-0088 (S1-S7), ADR-0034 A2.4,
        docs/gate0/ev_pci_header.md (W1 xHCI §5.2; W2 Intel 615212-003).

C. THE ORDER OF AUTHORITY USED (protocol B-ii)
----------------------------------------------
- Register layout of the xHC: S-XHCI alone (primary).
- The VL805's values: S-CIRCLE / S-LINRPI hypotheses, the board decides.
- The BCM2711's address map: S-BCM (primary) over the DT where both speak; the DT
  (S-LINUX) for the PCIe block's offset and size, which S-BCM does not give.
- The RC's registers and sequence: the S2 lineage, ONE witness; the board decides.
- The mailbox message format: S-MBOX (vendor) over the implementations' practice
  for the meaning of a field; the board decides which notify form works.
- The CPU's exception state: S-DDI0487 (primary) with R0534's board observation.

D. REPOSITORY SWEEPS AT 3e8e0856 (LC_ALL=C /bin/grep -a; file lists with -l over
   git ls-files; context printed separately; docs/research/usb_native/ and
   releases/R0566_* excluded from the lists as already dispositioned by the
   research and R0566)
-------------------------------------------------------------------------------

X1 "VL805": 12 files. Roadmap v2.3, CLAUDE.md, NATIVE_USB_INPUT and SIMD_PATHS
   state files, docs/roadmap_v2_3_covering_note.md: used (the milestone's own
   texts). Nothing in src/, tests/, tools/: no driver exists (consulted, confirms
   "new HAL device").
   "xHCI|XHCI|xhci": 12 files, the same set plus R0463's
   vendor_firmware_tags_and_emmc2_driver.txt: used (the tag, :76).
   "PCIe|PCIE|pcie": 23 files. Manifests v1.2-v2.2 and ADR-0002: used in the
   research (the Pi 5 argument, F3.1), consulted, nothing new for P2. R0454's DMA4
   extract, R0463's two SD extracts, R0533's interrupt-controller extract, R0534's
   low-peripherals extract: consulted; R0534's is used (E10's neighbour).
X2 "0x00030058|NOTIFY_XHCI": 7 files; outside the research and R0566 only the
   Roadmap and R0463's extract: used.
X3 "MMU_DEVICE_BASE": 25 files. src/hal/rpi4/mmu.c, mmu.h: used (the boundary).
   src/hal/rpi4/am_sd_rpi4.h:86-87: used (every driver addresses 0xFE......).
   tests/den_worker_scan.py:35: used (hard-codes 0xFE000000; the reason the boundary
   is not moved). ADR-0059, ADR-0068, ADR-0081 and their release records, R0374's
   spec, R0440/R0454/R0463/R0525/R0532/R0534/R0542/R0546 records: consulted; each
   cites the boundary as 0xFE000000 for its own driver or worker; none depends on
   0xFD40_0000 or 0x6_0000_0000. ADR-0081 rev 2 N7 explicitly calls 0xFC000000
   "unsourced" for its window: consulted; R0567 sources it (E10) but keeps the
   boundary (Smallest Correct Change).
X4 "0xFD5|0xfd5|FD50_0000|0x7d500000|0x7D50": 2 files; outside the research only
   third_party/fatfs/ffunicode.c (a Unicode table constant): consulted, irrelevant.
   "0x600000000|0x6_0000_0000": the Roadmap only: used.
   "0xFC000000|0xFC00_0000|0x0_FC00": 7 files: ADR-0081 and R0542 (above);
   R0440's bcm2711_1.2.3 extract: used (E12's section); R0535's test_smp_rpi4.c and
   R0564's tid_identity.py: consulted, an unrelated constant in a test harness.
X5 the mailbox wiki (every .md page at c9e615a7) for "xhci|0x0003005|notify|vl805|
   pcie": no match. What the property page does list: its section headings
   (:49-1105): VideoCore, Hardware, Config, Shared resource management, Power,
   Clocks, LED, Voltage, temperature, memory, Execute Code, Dispmanx, EDID, Frame
   Buffer, Cursor, Gamma. (A-v.)
X6 "g_level1|g_level2_top": 37 files. src/hal/rpi4/mmu.c: used. tests/
   check_smp_release.sh: used (R8 :680-704 pins mmu.c to a base; R26 :1170-1194
   parses mmu.c). ADR-0052, ADR-0074, ADR-0078 and the SMP/flip release records:
   consulted; ADR-0074 D4.5 is used (R-SMP-MAPCOUPLE); the nm evidence files of
   R0460/R0546: consulted, symbol listings, irrelevant.
   "daifclr|msr daif": 9 files, all checks or records asserting that NOTHING
   unmasks (ADR-0078, R0536, R0539, R0540, R0546, tests/flip_worker_scan.py): used
   (the probe keeps that true; it reads ISR_EL1 instead).
   "ISR_EL1|isr_el1": 0 files: the repository has never read it; DDI 0487 E21 is
   the new source.
X7 mailbox callers: am_fb_rpi4_query_*, am_fb_rpi4_init(, mbox_call across
   src/hal/rpi4/*.c outside am_fb_rpi4.c: main.c (16 lines) and
   smp_flip_worker_main.c (8, its own transport, ADR-0084 D3.1): used. The check
   that closes this world: tests/check_flip_mbox.sh (M1, M2, M3-M8): used (amended
   at Gate 3, research record 1.2).

E. NOT READ / NOT OBTAINED (stated, not assumed absent)
-------------------------------------------------------
- The PCI-SIG texts (ADR-0088 S4): not obtained; the 100 ms after PERST# reaches
  the record through Linux's citation only.
- include/linux/pci_ids.h at the pin (VIA = 0x1106): not in the sparse clone; the
  value is the Roadmap's and the research's, HYPOTHESIS, read on the board (L8).
- The PCIe capability structure's internal layout (Link Status at +12h): PCI-SIG's;
  read only as a raw half-word on the board (L6), nothing built on it at P2.
- VIA Labs' VL805 datasheet: none public (S-VL805), as the research found.
No on-topic source located for P2 is left unread.
