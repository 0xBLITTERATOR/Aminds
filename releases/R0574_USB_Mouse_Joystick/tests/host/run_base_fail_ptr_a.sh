#!/bin/bash
# run_base_fail_ptr_a.sh <base-tree> <out-dir> - R0574 Gate 3 (tests first), set A: each host test of this directory compiled against the BASE tree
# (git archive <base> | tar -x -C <base-tree>: src/ without any R0574 code) and the compiler's output saved to <out-dir>/<test>.txt.
# A test that does not build because the interface is absent IS the failing run. T-PADREP and T-MOUSE test UNEDITED units: they BUILD AND PASS on the base (said honestly in their files);
# their "failing run" is the vector mutant (-DT_MUTANT_VECTOR flips one typed expectation: the run must FAIL). Exit 0 when every test of the other four fails to build or fails,
# T-PADREP and T-MOUSE pass unmutated and fail mutated; 1 otherwise.
set -u
base="$1"; out="$2"
here="$(cd "$(dirname "$0")" && pwd)"
T8="$base/releases/R0568_USB_Enumeration/tests/host"; T7="$base/releases/R0567_USB_Board_Probe/tests/host"; T3="$base/releases/R0573_USB_Keyboard/tests/host"
UN="$base/src/hal/rpi4/usb_worker.c $base/src/hal/rpi4/usb_xhci.c $base/src/hal/rpi4/usb_enum.c $base/src/hal/rpi4/usb_hub.c"
HID="$base/src/hal/usbhid/am_hid_report.c $base/src/hal/usbhid/am_hid_mount.c $base/src/hal/usbhid/am_kbd_state.c $base/src/hal/usbhid/am_packetizer.c $base/src/hal/usbhid/am_keymap.c $base/src/hal/usbhid/am_hostmap.c"
PU="$base/src/hal/usbhid/am_mouse_report.c $base/src/hal/usbhid/am_pad_report.c $base/src/hal/usbhid/am_hid_descriptor.c $base/src/hal/usbhid/am_pad_quirk.c"
IN="$base/src/hal/am_input_bridge.c $base/src/hal/am_input_port.c $base/src/hal/am_input_record.c $base/src/hal/rpi4/am_disk_select.c $base/src/hal/rpi4/am_disk_menu.c"
INC="-I$base/src/hal/rpi4 -I$base/include -I$base/src/hal/usbhid -I$here -I$T3 -I$T8 -I$T7"
CC="nice -n 19 gcc -std=c17 -Wall -Wextra -Werror"
mkdir -p "$out"; tmp="$(mktemp -d)"; bad=0
expect_fail() {   # name, command... : must not build, or build and fail
    local n="$1"; shift
    { echo "# base tree: $base"; echo "# command: $*"; } > "$out/$n.txt"
    if "$@" >> "$out/$n.txt" 2>&1; then
        if "$tmp/$n" >> "$out/$n.txt" 2>&1; then echo "# RESULT: PASSES ON THE BASE (unexpected)" >> "$out/$n.txt"; bad=1
        else echo "# RESULT: built, run FAILED (expected: the test judges code the base does not have)" >> "$out/$n.txt"; fi
    else echo "# RESULT: DOES NOT BUILD on the base (the interface under test is absent): the failing run" >> "$out/$n.txt"; fi
    tail -n 1 "$out/$n.txt"
}
expect_pass_then_mutant() {   # name, sources...: builds and passes; with -DT_MUTANT_VECTOR builds and FAILS
    local n="$1"; shift
    { echo "# base tree: $base (the unit under test is UNEDITED by R0574: this test builds and passes on the base; its power is the typed vectors)"; } > "$out/$n.txt"
    if $CC $INC "$here/test_ptr_$n.c" "$@" -o "$tmp/$n" >> "$out/$n.txt" 2>&1 && "$tmp/$n" >> "$out/$n.txt" 2>&1; then echo "# RESULT 1: builds and PASSES on the base (as declared)" >> "$out/$n.txt"
    else echo "# RESULT 1: DID NOT PASS on the base (unexpected)" >> "$out/$n.txt"; bad=1; fi
    echo "# --- the vector mutant: -DT_MUTANT_VECTOR flips ONE typed expectation ---" >> "$out/$n.txt"
    if $CC -DT_MUTANT_VECTOR $INC "$here/test_ptr_$n.c" "$@" -o "$tmp/${n}_mut" >> "$out/$n.txt" 2>&1 && ! "$tmp/${n}_mut" >> "$out/$n.txt" 2>&1; then echo "# RESULT 2: the mutant is KILLED (the run FAILED, as it must)" >> "$out/$n.txt"
    else echo "# RESULT 2: the mutant SURVIVED (a defect of the test)" >> "$out/$n.txt"; bad=1; fi
    grep -h "RESULT" "$out/$n.txt"
}
D="-DUSBH_HOST_FAKE=1 -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1"
expect_pass_then_mutant padrep $base/src/hal/usbhid/am_hid_descriptor.c $base/src/hal/usbhid/am_pad_quirk.c $base/src/hal/usbhid/am_pad_report.c
expect_pass_then_mutant mouse $base/src/hal/usbhid/am_mouse_report.c
expect_fail test_ptr_ptt $CC $D -DUSBP_HOST_FAKE=1 -Wno-unused-function $INC -pthread "$here/test_ptr_ptt.c" "$base/src/hal/rpi4/pcie_rpi4.c" $UN $HID $PU -o "$tmp/test_ptr_ptt"
expect_fail test_ptr_named $CC $D -Wno-unused-function $INC "$here/test_ptr_named.c" $base/src/hal/rpi4/usb_worker.c $base/src/hal/rpi4/usb_xhci.c $base/src/hal/rpi4/usb_hub.c $HID $PU -o "$tmp/test_ptr_named"
expect_fail test_ptr_wire $CC $D -DAMINDS_DISK_MENU=1 -Wno-unused-function $INC "$here/test_ptr_wire.c" $UN $HID $PU $IN -o "$tmp/test_ptr_wire"
expect_fail test_ptr_cells $CC $D -DAMINDS_DISK_MENU=1 -Wno-unused-function $INC "$here/test_ptr_cells.c" $UN $HID $PU $IN -o "$tmp/test_ptr_cells"
rm -rf "$tmp"
exit $bad
