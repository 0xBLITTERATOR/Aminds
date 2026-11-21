EV_REPO_SWEEP - the repository searches behind findings.md, with their hits
and one-line dispositions. Repository at d87bc84f (origin/main, 2026-11-21).
Content sweeps use LC_ALL=C /bin/grep -a (protocol A-iv-bis); file lists are
bare grep -l (protocol A-iv-quinquies); context was printed separately and is
not reproduced here. The raw output follows the dispositions.

DISPOSITIONS

X1 (mechanism names: VL805, xHCI, PCIe, native USB, USB stack, USB host)
  Manifest v1.2, v1.3, v1.4, v2.0, v2.1, v2.2 ........ used: the 13.2 / ADR-0002
      paragraph on the Pi 5's PCIe southbridge (findings F3.1, F4 A8).
  ANNEX_Latency_Budget_Platform_Output.md ........... used: 4.2, "the USB stack -
      which on bare-metal Pi 4 is also the hardest subsystem to write" (F3.1).
  ANNEX_Reactivity_Mechanisms.md .................... used: A.4, the RP2040 as the
      optional variant, "The USB stack ... moves entirely off the Pi" (F3.1).
  docs/adr/0002 ...................................... used: the PCIe argument
      against the Pi 5 (F3.1).
  docs/adr/0034 ...................................... used: variant B, its
      Alternatives (F3.1, F3.2).
  firmware/rp2040/CMakeLists.txt, include/tusb_config.h, src/main.c .. used: the
      TinyUSB host configuration (one hub tier, CFG_TUH_HUB 1, four HID
      interfaces) and the glue that does not move (F3.3).
  releases/R0123 validation_report_template.md, R0471/R0472/R0473
      validation_plan.md ............................. consulted, irrelevant: "its
      own USB-C PSU" (power wiring), not the USB host.
  releases/R0424 R0424_RP2040_Firmware.md, R0473 pointing_firmware.md ..
      consulted, irrelevant here: "re-entering the USB stack" (TinyUSB
      reentrancy rule on the RP2040); recorded as a lesson for the Pi worker:
      no callback re-enters the stack.
  releases/R0454 bcm2711_4.3-4.6 ..................... consulted: DMA4 engines
      reach 40 address bits; not about PCIe DMA (the VL805 masters its own).
  releases/R0463 bcm2711_sd_alias_resweep.txt, bcm2711_sd_emmc_absence.txt ..
      consulted, irrelevant: ETH_PCIe appears in an interrupt table row.
  releases/R0463 vendor_firmware_tags_and_emmc2_driver.txt .. used: line 76,
      RPI_FIRMWARE_NOTIFY_XHCI_RESET = 0x00030058 (F1.4), a second extract of the
      tag already in the repository.
  releases/R0533 bcm2711_6.1_6.3_interrupt_controllers.txt .. used as a cross-
      check: "ETH_PCIe L2 IRQs" in the GIC routing (F1.1).
  releases/R0534 bcm2711_1.2.1_low_peripherals.txt .. used: "The PCIe address
      range covers 8GB" (F1.1), the same sentence as the datasheet's p.4.

X2 (RP2040: the blast radius of moving the decode)
  docs/adr/0034 (23), packet_contract_rp2040_pi.md (7), 0086 (32), 0068 (7),
      0060 (4), 0063 (2), 0070 (2), release_plan_input.md (7) .. used: the
      amendment list (F4 A8). 0063's two hits are the ADR-0068 annotation of
      "the host-facing half is the RP2040 packet decode": amended with 0068 D4.
      0070's hits: the console/RX split (:23) and the rejected alternative of
      recording packets (:203), which is why the record is transport-blind.
      release_plan_input.md is history (the R-a..R-e plan), not amended.
  Aminds_Strategic_Roadmap_v2.2.md (2) .............. used: the Disk Menu text
      and Platform Input history; v2.3 would add a milestone, not edit these.
  ANNEX_Reactivity_Mechanisms.md (4) ................ used: A.4, an annotation.
  include/aminds/am_input_bridge.h, am_input_port.h, am_kbd_model.h,
      am_packet.h, am_pointing_model.h; src/machine/am_pointing_model.c;
      src/hal/rpi4/kbd_input.c, uart0.h, am_disk_menu.{c,h}, main.c;
      tests/machine/test_input_bridge.c .......... used: every hit is a COMMENT
      naming the RP2040 as the producer or the owner of the keymap/CPI
      conversion; none is behaviour. Wording updates at the release that
      moves the units; src/machine/am_pointing_model.c's comment (:8) is the
      one in machine code and changes no code (Manifest 13.6 holds).
  tools/check_rpi4_driver_syntax.sh (19) ............ used: it already compiles
      eight firmware units freestanding (-ffreestanding -fno-builtin
      -mgeneral-regs-only -Werror, lines 120-135 and following, CC defaulting
      to cc, an AArch64 compiler on this host): am_kbd_state, am_packetizer,
      am_keymap, am_hid_report, am_hid_mount, am_mouse_report,
      am_hid_descriptor, am_pad_report. am_hostmap.c and am_pad_quirk.c are
      not in its list: a gap the move closes.
  CMakeLists.txt (36) ................................ used: the host tests of the
      firmware units (lines 2980-3032).
  Aminds_Development_Manifest_v2.2.md ................ 0 hits: the Manifest does
      not name the RP2040 (F4 A8).

X3 (the firmware's includes)
  every src/*.c except main.c and every include/*.h except tusb_config.h ..
      used: standard freestanding headers and aminds/am_packet.h only (F3.3).
  src/main.c ......................................... used: pico/stdlib.h,
      tusb.h, host/usbh_pvt.h: the glue that does not move.

X4 (checks reading the drain)
  tests/check_component_observation.sh, check_input_integration.sh,
      check_uart_overrun.sh .......................... consulted for the
      amendment list (F4 A8); their rows are amended by the release that adds
      the virtual wire, not read line by line here (owed at its Gate 0).

RAW OUTPUT
X1. Mechanism names across the repository at d87bc84f (file list: bare grep -l; build trees and third_party excluded).
    command: LC_ALL=C /bin/grep -rl -a -i -E 'vl805|xhci|pcie|native usb|usb stack|own usb|usb host' --include=*.md --include=*.txt --include=*.c --include=*.h --include=*.S --include=*.ld .
    ./AMinds_Development_Manifest_v1.2.md
    ./Aminds_Development_Manifest_v1.3.md
    ./Aminds_Development_Manifest_v1.4.md
    ./Aminds_Development_Manifest_v2.0.md
    ./Aminds_Development_Manifest_v2.1.md
    ./Aminds_Development_Manifest_v2.2.md
    ./ANNEX_Latency_Budget_Platform_Output.md
    ./ANNEX_Reactivity_Mechanisms.md
    ./docs/adr/0002-reference-target-platform-change.md
    ./docs/adr/0034-keyboard-serial-input-and-external-input-offload.md
    ./firmware/rp2040/CMakeLists.txt
    ./firmware/rp2040/include/tusb_config.h
    ./firmware/rp2040/src/main.c
    ./releases/R0123_CPU_Bare_Metal_Bring_Up/target/validation_report_template.md
    ./releases/R0424_RP2040_Firmware/R0424_RP2040_Firmware.md
    ./releases/R0454_Audio_DMA_Delivery/docs/sources/bcm2711_4.3-4.6_bursts_lite_dma4_pp63-64.txt
    ./releases/R0463_SD_Storage_Path/docs/sources/bcm2711_sd_alias_resweep.txt
    ./releases/R0463_SD_Storage_Path/docs/sources/bcm2711_sd_emmc_absence.txt
    ./releases/R0463_SD_Storage_Path/docs/sources/vendor_firmware_tags_and_emmc2_driver.txt
    ./releases/R0471_Mouse_Delivery_Path/host/validation_plan.md
    ./releases/R0472_Joystick_Delivery_Path/host/validation_plan.md
    ./releases/R0473_Pointing_Firmware/host/validation_plan.md
    ./releases/R0473_Pointing_Firmware/specs/pointing_firmware.md
    ./releases/R0533_SMP_Substrate_Gate0/docs/sources/bcm2711_6.1_6.3_interrupt_controllers.txt
    ./releases/R0534_Substrate_Probe/docs/sources/bcm2711_1.2.1_low_peripherals.txt

X2. RP2040 across the normative and design texts and the code (count per file).
    command: LC_ALL=C /bin/grep -rl -a -i rp2040 <dir> | xargs grep -c
    2 docs/adr/0070-board-hash-against-host-run.md
    7 docs/adr/0068-hal-models-at-the-barrier.md
    2 docs/adr/0063-scanline-barrier-and-merge.md
    7 docs/adr/release_plan_input.md
    4 docs/adr/0060-platform-input-sources-and-third-party-code.md
    23 docs/adr/0034-keyboard-serial-input-and-external-input-offload.md
    7 docs/adr/packet_contract_rp2040_pi.md
    32 docs/adr/0086-disk-menu.md
    2 Aminds_Strategic_Roadmap_v2.2.md
    4 ANNEX_Reactivity_Mechanisms.md
    1 include/aminds/am_input_port.h
    1 include/aminds/am_input_bridge.h
    4 include/aminds/am_packet.h
    3 include/aminds/am_kbd_model.h
    1 include/aminds/am_pointing_model.h
    1 src/machine/am_pointing_model.c
    4 src/hal/rpi4/main.c
    1 src/hal/rpi4/am_disk_menu.c
    1 src/hal/rpi4/uart0.h
    3 src/hal/rpi4/kbd_input.c
    2 src/hal/rpi4/am_disk_menu.h
    1 tests/machine/test_input_bridge.c
    19 tools/check_rpi4_driver_syntax.sh
    36 CMakeLists.txt
    Aminds_Development_Manifest_v2.2.md: 0 hits

X3. The RP2040 firmware's include lines (what is portable).
    firmware/rp2040/src/am_hid_descriptor.c:8:#include "am_hid_descriptor.h"
    firmware/rp2040/src/am_hid_mount.c:7:#include "am_hid_mount.h"
    firmware/rp2040/src/am_hid_report.c:9:#include "am_hid_report.h"
    firmware/rp2040/src/am_hid_report.c:10:#include "am_keymap.h"
    firmware/rp2040/src/am_hostmap.c:5:#include "am_hostmap.h"
    firmware/rp2040/src/am_hostmap.c:6:#include "am_hid_report.h"   /* AM_HOST_NONE */
    firmware/rp2040/src/am_kbd_state.c:4:#include "am_kbd_state.h"
    firmware/rp2040/src/am_keymap.c:10:#include <string.h>
    firmware/rp2040/src/am_keymap.c:11:#include "am_keymap.h"
    firmware/rp2040/src/am_mouse_report.c:8:#include "am_mouse_report.h"
    firmware/rp2040/src/am_packetizer.c:4:#include "am_packetizer.h"
    firmware/rp2040/src/am_pad_quirk.c:6:#include "am_pad_quirk.h"
    firmware/rp2040/src/am_pad_report.c:5:#include "am_pad_report.h"
    firmware/rp2040/src/main.c:24:#include "pico/stdlib.h"
    firmware/rp2040/src/main.c:25:#include "tusb.h"
    firmware/rp2040/src/main.c:26:#include "am_kbd_state.h"
    firmware/rp2040/src/main.c:27:#include "am_packetizer.h"
    firmware/rp2040/src/main.c:28:#include "am_keymap.h"
    firmware/rp2040/src/main.c:29:#include "am_hid_report.h"
    firmware/rp2040/src/main.c:30:#include "am_hostmap.h"      /* R0564: usage -> host function (F12 -> MENU) */
    firmware/rp2040/src/main.c:31:#include "am_hid_mount.h"
    firmware/rp2040/src/main.c:32:#include "am_mouse_report.h"
    firmware/rp2040/src/main.c:33:#include "am_hid_descriptor.h"
    firmware/rp2040/src/main.c:34:#include "am_pad_report.h"
    firmware/rp2040/src/main.c:35:#include "am_pad_quirk.h"
    firmware/rp2040/src/main.c:36:#include "host/usbh_pvt.h"   /* R0472 C-PAD3: the application-driver hook */
    firmware/rp2040/include/am_hid_descriptor.h:42:#include <stdint.h>
    firmware/rp2040/include/am_hid_descriptor.h:43:#include <stdbool.h>
    firmware/rp2040/include/am_hid_mount.h:26:#include <stdint.h>
    firmware/rp2040/include/am_hid_mount.h:27:#include <stdbool.h>
    firmware/rp2040/include/am_hid_report.h:25:#include <stdint.h>
    firmware/rp2040/include/am_hid_report.h:26:#include <stdbool.h>
    firmware/rp2040/include/am_hostmap.h:16:#include <stdint.h>
    firmware/rp2040/include/am_hostmap.h:17:#include "aminds/am_packet.h"            /* AM_PKT_HOST_MENU (only am_hostmap.c and the targets that link it need the shared include path) */
    firmware/rp2040/include/am_kbd_state.h:17:#include "aminds/am_packet.h"
    firmware/rp2040/include/am_kbd_state.h:18:#include "am_keymap.h"     /* single source of truth for the Amiga raw codes */
    firmware/rp2040/include/am_kbd_state.h:19:#include <stddef.h>
    firmware/rp2040/include/am_kbd_state.h:20:#include <stdint.h>
    firmware/rp2040/include/am_kbd_state.h:21:#include <stdbool.h>
    firmware/rp2040/include/am_keymap.h:27:#include <stdint.h>
    firmware/rp2040/include/am_keymap.h:28:#include <stdbool.h>
    firmware/rp2040/include/am_mouse_report.h:31:#include "aminds/am_packet.h"
    firmware/rp2040/include/am_mouse_report.h:32:#include <stdint.h>
    firmware/rp2040/include/am_mouse_report.h:33:#include <stdbool.h>
    firmware/rp2040/include/am_packetizer.h:13:#include "aminds/am_packet.h"
    firmware/rp2040/include/am_packetizer.h:14:#include "am_kbd_state.h"
    firmware/rp2040/include/am_packetizer.h:15:#include <stddef.h>
    firmware/rp2040/include/am_packetizer.h:16:#include <stdint.h>
    firmware/rp2040/include/am_pad_quirk.h:24:#include <stdbool.h>
    firmware/rp2040/include/am_pad_quirk.h:25:#include <stdint.h>
    firmware/rp2040/include/am_pad_report.h:27:#include "am_hid_descriptor.h"
    firmware/rp2040/include/am_pad_report.h:28:#include <stdint.h>
    firmware/rp2040/include/am_pad_report.h:29:#include <stdbool.h>

X4. Checks and tools that read the drain or the UART input path.
    command: LC_ALL=C /bin/grep -rl -a -E 'uart0_getc_nb|kbd_input_poll' tests tools
    tests/check_component_observation.sh
    tests/check_input_integration.sh
    tests/check_uart_overrun.sh
