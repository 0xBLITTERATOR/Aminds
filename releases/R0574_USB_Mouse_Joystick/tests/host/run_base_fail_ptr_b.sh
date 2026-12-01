#!/bin/bash
# R0574 Gate 3, T-PTR (set B): the FAILING RUN ON THE BASE. Usage: run_base_fail_ptr_b.sh <source dir> [scratch dir] [out dir]
# (1) the genuine base tree (git archive of the commit under test WITHOUT usb_ptr.c): the test does not build (the spec's names are absent: ptt, stat.pt, pk, usbh_ptr_*, usbh_pub_t); recorded as t_ptr_base_build.txt.
# (2) THE SHIM RUN, so that the failures are read and not only the build error: a scratch copy of src/ and include/ (never committed) whose usb_cells.h and usb_host.h gain ONLY the declarations the
#     spec names (stat.pt[29], USBH_WHY_PTR, pipe.pk, the glue's state S.ptr, usbh_pub_t and the two helper declarations) and whose usb_kbd.c has the base publisher renamed; no glue code at all. The test
#     BUILDS and RUNS: every scenario must FAIL for the reason the glue is absent, and none may PASS (a scenario that passes on the base would test nothing). Output: t_ptr_base_shim_run.txt.
SRC=${1:-.}; SCR=${2:-/home/francesco/aminds-build/r0574-scratch-b}; OUT=${3:-$SRC/releases/R0574_USB_Mouse_Joystick/docs/gate3/base_fail}
H=$SRC/releases/R0574_USB_Mouse_Joystick/tests/host
UN="src/hal/rpi4/usb_worker.c src/hal/rpi4/usb_xhci.c src/hal/rpi4/usb_enum.c src/hal/rpi4/usb_hub.c src/hal/rpi4/usb_kbd.c src/hal/usbhid/am_hid_report.c src/hal/usbhid/am_kbd_state.c src/hal/usbhid/am_packetizer.c src/hal/usbhid/am_hid_mount.c src/hal/usbhid/am_keymap.c src/hal/usbhid/am_hostmap.c src/hal/usbhid/am_hid_descriptor.c src/hal/usbhid/am_pad_quirk.c src/hal/usbhid/am_mouse_report.c src/hal/usbhid/am_pad_report.c src/hal/am_input_bridge.c src/machine/am_pointing_model.c"
mkdir -p "$SCR" "$OUT"; rm -rf "$SCR/tree"; mkdir -p "$SCR/tree"
cp -r "$SRC/src" "$SRC/include" "$SCR/tree/"
build() {   # $1 tree, $2 output binary
    ( cd "$1" && gcc -O1 -g -w -DUSBH_HOST_FAKE=1 -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 -Isrc/hal/rpi4 -Iinclude -Isrc/hal/usbhid -I"$H" -o "$2" \
        "$H/test_usbp_glue.c" "$H/usbp_chipset_stubs.c" "$H/fake_xhc_p.c" "$H/fake_hub_p.c" "$H/fake_dev_p.c" $EXTRA_SRC $UN )
}
echo "== (1) the genuine base: does the test build? ==" > "$OUT/t_ptr_base_build.txt"
build "$SCR/tree" "$SCR/t_genuine" > "$SCR/genuine.out" 2>&1; echo "gcc exit $?" >> "$OUT/t_ptr_base_build.txt"; echo "errors: $(grep -c "error:" "$SCR/genuine.out") (first 120 lines of the compiler output follow)" >> "$OUT/t_ptr_base_build.txt"; head -120 "$SCR/genuine.out" >> "$OUT/t_ptr_base_build.txt"
# the shim
python3 - "$SCR/tree/src/hal/rpi4" <<'PY'
import sys,re
d=sys.argv[1]
s=open(d+'/usb_cells.h').read()
i=s.index("    uint32_t kb[21];"); j=s.index("\n",i)
s=s[:j+1]+"#ifdef AM_CORES_USB_PTR\n    uint32_t pt[29];\n#endif\n"+s[j+1:]
s=s.replace("    USBH_WHY_KBD,","    USBH_WHY_KBD,\n#ifdef AM_CORES_USB_PTR\n    USBH_WHY_PTR,\n#endif",1)
s=re.sub(r'^_Static_assert.*$','',s,flags=re.M)
open(d+'/usb_cells.h','w').write(s)
h=open(d+'/usb_host.h').read()
h=h.replace("    uint8_t  kbd, held; ","    uint8_t  pk;\n    uint8_t  kbd, held; ",1)
h=h.replace("    usbh_kbd_t kb;                      /* R0573 (KB-4.7) */\n#endif","    usbh_kbd_t kb;\n#endif\n#ifdef AM_CORES_USB_PTR\n    struct { uint32_t pt[29]; uint8_t pend_len; uint64_t next_floor, next_stat; } ptr;\n#endif",1)
h=h.replace("uint32_t usbh_kbd_led_byte(void);","typedef struct { uint32_t published, dropped; } usbh_pub_t;\nusbh_pub_t usbh_kbd_publish(void);\nuint32_t usbh_kbd_free(void);\nuint32_t usbh_kbd_stage_guard(void);\nuint32_t usbh_kbd_led_byte(void);",1)
open(d+'/usb_host.h','w').write(h)
k=open(d+'/usb_kbd.c').read().replace('usbh_kbd_publish','usbh_kbd_publish_base')
open(d+'/usb_kbd.c','w').write(k)
PY
cat > "$SCR/stubs.c" <<'EOS'
#include "usb_host.h"
usbh_pub_t usbh_kbd_publish(void) { usbh_pub_t p = {0,0}; return p; }
uint32_t usbh_kbd_free(void) { return 0; }
uint32_t usbh_kbd_stage_guard(void) { return 0; }
EOS
EXTRA_SRC="$SCR/stubs.c"
build "$SCR/tree" "$SCR/t_shim" > "$OUT/t_ptr_base_shim_build.txt" 2>&1
{ echo "== (2) base + the spec's declarations, no glue: every scenario must FAIL =="; timeout 900 "$SCR/t_shim"; echo "exit $?"; } > "$OUT/t_ptr_base_shim_run.txt" 2>&1
grep -c '^\[FAIL\]' "$OUT/t_ptr_base_shim_run.txt"; grep '^\[PASS\]' "$OUT/t_ptr_base_shim_run.txt" && echo "A SCENARIO PASSED ON THE BASE: it tests nothing" ; tail -2 "$OUT/t_ptr_base_shim_run.txt"
