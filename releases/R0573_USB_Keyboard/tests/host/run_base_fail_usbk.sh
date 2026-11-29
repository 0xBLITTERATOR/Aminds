#!/bin/bash
# run_base_fail_usbk.sh <base-tree> <out-dir> - R0573 Gate 3 (tests first): each host test of this directory compiled against the BASE tree
# (git archive c9242d33 | tar -x -C <base-tree>: src/ without any R0573 code) and the compiler's output saved to <out-dir>/<test>.txt.
# A test that does not build because the interface is absent IS the failing run (the contract was written before the code). Exit 0 when every
# test fails to build (or fails), 1 if one passes on the base.
set -u
base="$1"; out="$2"
here="$(cd "$(dirname "$0")" && pwd)"
T8="$base/releases/R0568_USB_Enumeration/tests/host"; T7="$base/releases/R0567_USB_Board_Probe/tests/host"
UN="$base/src/hal/rpi4/usb_worker.c $base/src/hal/rpi4/usb_xhci.c $base/src/hal/rpi4/usb_enum.c $base/src/hal/rpi4/usb_hub.c"
HID="$base/src/hal/usbhid/am_hid_report.c $base/src/hal/usbhid/am_hid_mount.c $base/src/hal/usbhid/am_kbd_state.c $base/src/hal/usbhid/am_packetizer.c $base/src/hal/usbhid/am_keymap.c $base/src/hal/usbhid/am_hostmap.c"
INC="-I$base/src/hal/rpi4 -I$base/include -I$base/src/hal/usbhid -I$here"
CC="nice -n 19 gcc -std=c17 -Wall -Wextra -Werror"
mkdir -p "$out"; tmp="$(mktemp -d)"; bad=0
try() {   # name, command...
    local n="$1"; shift
    { echo "# base tree: $base"; echo "# command: $*"; } > "$out/$n.txt"
    if "$@" >> "$out/$n.txt" 2>&1; then
        if "$tmp/$n" >> "$out/$n.txt" 2>&1; then echo "# RESULT: PASSES ON THE BASE (unexpected)" >> "$out/$n.txt"; bad=1
        else echo "# RESULT: built, run FAILED (expected: the test judges code the base does not have)" >> "$out/$n.txt"; fi
    else echo "# RESULT: DOES NOT BUILD on the base (the interface under test is absent): the failing run" >> "$out/$n.txt"; fi
    tail -n 1 "$out/$n.txt"
}
D="-DUSBH_HOST_FAKE=1 -DAM_CORES_USB_KBD=1"
try test_usbk_encode $CC $D $INC -I$T8 "$here/test_usbk_encode.c" $T8/fake_xhc_u.c $T8/fake_hub_u.c $T8/fake_dev_u.c $UN $HID -o "$tmp/test_usbk_encode"
try test_usbk_cells $CC $D $INC -pthread "$here/test_usbk_cells.c" $UN $HID "$base/src/hal/am_input_bridge.c" "$base/src/hal/am_input_port.c" "$base/src/hal/rpi4/am_disk_select.c" -o "$tmp/test_usbk_cells"
try test_usbk_boot $CC $D -DUSBP_HOST_FAKE=1 -Wno-unused-function $INC -I$T8 -I$T7 -pthread "$here/test_usbk_boot.c" "$base/src/hal/rpi4/pcie_rpi4.c" $HID $UN -o "$tmp/test_usbk_boot"
try test_usbk_wire $CC $D -DAMINDS_DISK_MENU=1 $INC -pthread "$here/test_usbk_wire.c" $HID "$base/src/hal/am_input_bridge.c" "$base/src/hal/am_input_port.c" "$base/src/hal/rpi4/am_disk_select.c" "$base/src/hal/rpi4/am_disk_menu.c" "$base/src/hal/am_input_record.c" $UN -o "$tmp/test_usbk_wire"
bash "$here/gen_usbk_filter.sh" "$base/releases/R0564_Disk_Menu/tests/host/test_dm_filter.c" "$tmp/wire_filter.inc" > "$tmp/gen.log" 2>&1
try test_usbk_filter $CC -DAM_CORES_USB_KBD=1 -DAMINDS_DISK_MENU=1 "-DWF_INC=\"$tmp/wire_filter.inc\"" $INC -I$base/releases/R0564_Disk_Menu/tests/host "$here/test_usbk_filter.c" "$base/src/hal/am_input_bridge.c" "$base/src/hal/am_input_port.c" "$base/src/hal/rpi4/am_disk_select.c" "$base/src/hal/rpi4/am_disk_menu.c" "$base/src/hal/am_input_record.c" -o "$tmp/test_usbk_filter"
exit $bad
