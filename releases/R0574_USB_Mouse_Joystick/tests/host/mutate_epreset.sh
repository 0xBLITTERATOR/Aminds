#!/bin/bash
# mutate_epreset.sh [<tree>] - R0574 N-4: the mutants of the pipe-index fix (R-USB-EPRESET-IDX). Each mutant is usb_enum.c with ONE change, built with T-EPRESET (test_ptr_epreset.c) the
# way ctest builds it (the gcc line of this script lists the same sources); the run must FAIL (KILLED). The unmutated file must PASS. Exit 0 when the control passes and every mutant is killed
# (the equivalent ones are listed in EQUIV below with their argument and must PASS unchanged: "ARGUED").
set -u
tree="${1:-$(cd "$(dirname "$0")/../../../.." && pwd)}"
T="$tree/releases/R0574_USB_Mouse_Joystick/tests/host"; E="$tree/src/hal/rpi4/usb_enum.c"
tmp="$(mktemp -d "${TMPDIR:-/tmp}/mut_epreset.XXXXXX")"; trap 'rm -rf "$tmp"' EXIT
build() {   # $1 = the usb_enum.c to test, $2 = the binary
  nice -n 19 gcc -O1 -w -DUSBH_HOST_FAKE=1 -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 -I"$tree/src/hal/rpi4" -I"$tree/include" -I"$tree/src/hal/usbhid" -I"$T" \
    "$T/test_ptr_epreset.c" "$T/usbp_chipset_stubs.c" "$T/fake_xhc_p.c" "$T/fake_hub_p.c" "$T/fake_dev_p.c" \
    "$tree/src/hal/rpi4/usb_worker.c" "$tree/src/hal/rpi4/usb_xhci.c" "$1" "$tree/src/hal/rpi4/usb_hub.c" "$tree/src/hal/rpi4/usb_kbd.c" "$tree/src/hal/rpi4/usb_ptr.c" \
    "$tree"/src/hal/usbhid/{am_hid_report,am_kbd_state,am_packetizer,am_hid_mount,am_keymap,am_hostmap,am_hid_descriptor,am_pad_quirk,am_pad_report,am_mouse_report}.c \
    "$tree/src/hal/am_input_bridge.c" "$tree/src/machine/am_pointing_model.c" -lpthread -o "$2"
}
mut() {     # name, sed script (applied to the first match of the pattern only where it names one line)
  python3 -I - "$E" "$tmp/m.c" "$2" "$3" <<'PY'
import sys
src, dst, old, new = sys.argv[1:5]
s = open(src).read()
if s.count(old) != 1:
    print("MUTANT PATTERN NOT UNIQUE:", repr(old), s.count(old)); sys.exit(2)
open(dst, "w").write(s.replace(old, new))
PY
}
fail=0; n=0; killed=0; argued=0
build "$E" "$tmp/ctl" || { echo "control does not build"; exit 1; }
if "$tmp/ctl" > "$tmp/ctl.out" 2>&1; then echo "  [PASS] control: the unmutated usb_enum.c passes ($(tail -n 1 "$tmp/ctl.out"))"; else echo "  [FAIL] control fails"; tail -n 5 "$tmp/ctl.out"; exit 1; fi
run_mut() {  # name, old, new, expect (kill|argued)
  local name="$1" old="$2" new="$3" want="$4"; n=$((n+1))
  mut "$name" "$old" "$new" || { echo "  [FAIL] $name: pattern"; fail=1; return; }
  if ! build "$tmp/m.c" "$tmp/mb" 2> "$tmp/mb.err"; then echo "  [FAIL] $name: does not build (vacuous)"; fail=1; return; fi
  if "$tmp/mb" > "$tmp/mb.out" 2>&1; then
    if [ "$want" = argued ]; then argued=$((argued+1)); echo "  [ARGUED] $name: passes unchanged (equivalent, see the header of this script)"; else echo "  [FAIL] $name: SURVIVED"; fail=1; fi
  else
    if [ "$want" = argued ]; then echo "  [FAIL] $name: argued as equivalent but killed (update the argument)"; fail=1; else killed=$((killed+1)); echo "  [KILLED] $name ($(grep -c '^  \[FAIL\]' "$tmp/mb.out") failed checks)"; fi
  fi
}
n=0
run_mut "M1 the pipe pointer p = &d->p[C.pref & 1u]"        "p = &d->p[C.pref];"                         "p = &d->p[C.pref & 1u];"                       kill
run_mut "M2 usbh_kbd_unmount(ws, C.pref & 1u)"              "usbh_kbd_unmount(ws, C.pref);"              "usbh_kbd_unmount(ws, C.pref & 1u);"            kill
run_mut "M3 usbh_ptr_unmount(ws, C.pref & 1u)"              "usbh_ptr_unmount(ws, C.pref);"              "usbh_ptr_unmount(ws, C.pref & 1u);"            kill
run_mut "M4 usbh_kbd_arm_ok(ws, C.pref & 1u)"               "usbh_kbd_arm_ok(ws, C.pref);"               "usbh_kbd_arm_ok(ws, C.pref & 1u);"             kill
run_mut "M5 usbh_ptr_arm_ok(ws, C.pref & 1u)"               "usbh_ptr_arm_ok(ws, C.pref);"               "usbh_ptr_arm_ok(ws, C.pref & 1u);"             kill
run_mut "M6 usbh_pipe_arm(ws, C.pref & 1u)"                 "usbh_pipe_arm(ws, C.pref);
        return;
    }
}"                                                                                                       "usbh_pipe_arm(ws, C.pref & 1u);
        return;
    }
}"                                                                                                                                                   kill
run_mut "M7 the bound guard removed"                        "if (C.pref >= USBH_PIPES) {"                "if (0) {"                                      kill
run_mut "M8 the bound guard off by one (> for >=)"          "if (C.pref >= USBH_PIPES) {"                "if (C.pref > USBH_PIPES) {"                    kill
run_mut "M9 the bound guard one too tight (>= USBH_PIPES - 1)" "if (C.pref >= USBH_PIPES) {"             "if (C.pref >= USBH_PIPES - 1u) {"              kill
run_mut "M10 the guard ends no job (return without usbh_job_end)" "usbh_job_end();
        return;
    }
    p = &d->p[C.pref];"                                                                                  "return;
    }
    p = &d->p[C.pref];"                                                                                                                                   kill
run_mut "M11 the guard against the wrong constant (>= 2)"   "if (C.pref >= USBH_PIPES) {"                "if (C.pref >= 2u) {"                           kill
echo "N-4 mutants: $n run, $killed killed, $argued argued, failure=$fail"
exit $fail
