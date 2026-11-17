#!/usr/bin/env bash
# verify_citations_gate1.sh - R0564 Gate 1: re-greps every file:line the spec (disk_menu.md) cites.
# Run from the repository root (or any worktree of it):  bash releases/R0564_Disk_Menu/specs/verify_citations_gate1.sh
# Each row: file | first line | last line | a fixed string that must occur on a line in that range.
set -u
ROOT="$(git rev-parse --show-toplevel)"; cd "${ROOT}"
pass=0; fail=0
c() {   # path from to string
  local f="$1" a="$2" b="$3" s="$4"
  if [ ! -f "$f" ]; then echo "[FAIL] ${f}: no such file"; fail=$((fail+1)); return; fi
  if awk -v a="$a" -v b="$b" -v s="$s" 'NR>=a && NR<=b && index($0,s) {f=1} END{exit f?0:1}' "$f"; then
    echo "[PASS] ${f}:${a}-${b}  ${s}"; pass=$((pass+1))
  else echo "[FAIL] ${f}:${a}-${b}  ${s}"; fail=$((fail+1)); fi
}
A=docs/adr/0086-disk-menu.md
c $A 30 30 "its name is Gate 1's"
c $A 90 90 "as Gate 1's spec chooses"
c $A 93 93 "Gate 1 may instead keep the signature"
c $A 343 343 "returns the release to Gate 1"
c $A 110 110 "names are Gate 1's"
c $A 113 113 "Names are Gate 1's"
c $A 156 156 "cited from the RKM at Gate 1"
c $A 420 420 "values cited from the RKM at Gate 1"
c $A 171 171 "catalogue n: <name>"
c $A 187 187 "DF0: empty - <name> is being inserted"
c $A 172 172 "Long names"
c releases/R0564_Disk_Menu/R0564_Disk_Menu.md 7 7 "Opus 5.5"
# firmware
F=firmware/rp2040
c $F/src/am_hid_report.c 17 29 "r->have_previous = false"
c $F/src/am_hid_report.c 53 66 "static void emit_usage"
c $F/src/am_hid_report.c 58 60 "usage_is_key(usage)"
c $F/src/am_hid_report.c 62 64 "AM_KEY_NONE"
c $F/src/am_hid_report.c 140 146 "AM_HID_USAGE_ERR_ROLLOVER"
c $F/src/am_hid_report.c 148 155 "emit_usage(keymap, r->keys[i], false"
c $F/src/am_hid_report.c 163 169 "!r->have_previous"
c $F/include/am_hid_report.h 75 78 "void am_hid_report_feed"
c $F/src/am_kbd_state.c 6 14 "static void emit(am_kbd_mcu_t *s"
c $F/src/main.c 2 5 "NOT compiled host-side"
c $F/src/main.c 280 284 "static void hid_key_edge"
c $F/src/main.c 310 310 "am_hid_report_init(&g_hid)"
c $F/src/main.c 353 353 "am_hid_report_init(&g_hid)"
c $F/src/main.c 387 387 "am_hid_report_feed(&g_hid, report, len, g_keymap, hid_key_edge, NULL)"
c $F/src/main.c 496 496 "am_keymap_build"
c $F/src/main.c 497 497 "am_hid_report_init(&g_hid)"
c $F/tests/test_am_keymap.c 175 175 "map[0x45] == AM_KEY_NONE"
c $F/tests/test_am_hid_report.c 47 47 "am_hid_report_feed"
c $F/tests/test_am_hid_report.c 229 229 "am_hid_report_feed"
c $F/tests/test_am_hid_report.c 237 239 "am_hid_report_feed"
c $F/tests/test_rp2040_firmware.c 193 193 "am_hid_report_feed"
c $F/tests/test_rp2040_firmware.c 80 80 "am_input_bridge_init"
c $F/include/am_keymap.h 1 60 "AM_KEY_CAPSLOCK      0x62u"
c $F/src/am_keymap.c 30 34 "{0x28, 0x44},   // Return"
c $F/src/am_keymap.c 30 34 "{0x29, 0x45},   // Esc"
c $F/src/am_keymap.c 85 100 "{0x4F, 0x4E},   // Right"
c $F/src/am_keymap.c 85 100 "{0x50, 0x4F},   // Left"
c $F/src/am_keymap.c 85 100 "{0x51, 0x4D},   // Down"
c $F/src/am_keymap.c 85 100 "{0x52, 0x4C},   // Up"
c /home/francesco/pico/pico-sdk/lib/tinyusb/src/class/hid/hid.h 435 435 "HID_KEY_F12"
c CMakeLists.txt 2979 2979 "add_executable(test_rp2040_firmware"
c CMakeLists.txt 2963 2966 "add_executable(test_input_bridge"
# packet and bridge
c include/aminds/am_packet.h 31 34 "AM_PKT_DEV_STATUS = 0x09"
c include/aminds/am_packet.h 48 49 "AM_PKT_DEV_SWITCH"
c include/aminds/am_packet.h 68 68 "f[2] <= AM_PKT_DEV_STATUS"
c docs/adr/packet_contract_rp2040_pi.md 36 37 "DEV_STATUS"
c docs/adr/packet_contract_rp2040_pi.md 59 62 "DEV_STATUS(a)"
c docs/adr/packet_contract_rp2040_pi.md 82 86 "SEQ"
c docs/adr/packet_contract_rp2040_pi.md 91 98 "What this contract deliberately does NOT carry"
c docs/adr/packet_contract_rp2040_pi.md 109 127 "AM_PKT_DEV_STATUS"
c docs/adr/packet_contract_rp2040_pi.md 134 141 "byte-identical"
c src/hal/am_input_bridge.c 37 45 "emit_pointing"
c src/hal/am_input_bridge.c 90 100 "seq_gaps++"
c src/hal/am_input_bridge.c 145 145 "case AM_PKT_DEV_STATUS"
c include/aminds/am_input_bridge.h 78 78 "uint32_t packets;"
c include/aminds/am_input_bridge.h 86 90 "void am_input_bridge_init"
c tests/machine/test_input_bridge.c 40 40 "am_input_bridge_init"
for l in 57 68 81 92 108 127 140 154; do c tests/machine/test_input_bridge.c $l $l "am_input_bridge_init"; done
c src/hal/rpi4/main.c 4621 4621 "am_input_bridge_init(&g_kbd_bridge"
c src/hal/rpi4/main.c 2482 2492 "kbd_seq_gaps="
c tests/check_input_integration.sh 168 168 "kbd_seq_gaps"
# port
c include/aminds/am_input_port.h 107 114 "down[16]"
c src/hal/am_input_port.c 1 400 "bool am_input_port_push_key"
c tests/check_component_observation.sh 654 660 "%GROUP_PORT"
c tests/check_component_observation.sh 661 666 "%GROUP_DRV"
c tests/check_component_observation.sh 923 923 "g_bridge g_port g_disk_select"
c tests/check_component_observation.sh 2397 2434 "R1 unit extras"
c tests/check_input_boundary.sh 117 129 "sink_pointing:am_input_port_push_pointing"
c tests/check_pointing_integration.sh 122 125 "sink_pointing,"
c tests/check_audio_lazy_structure.sh 290 304 "want_d="
# kbd_input
c src/hal/rpi4/kbd_input.c 54 54 "g_disk_select"
c src/hal/rpi4/kbd_input.c 98 104 "am_input_bridge_init(&g_bridge"
c src/hal/rpi4/kbd_input.c 169 176 "am_input_bridge_byte"
c src/hal/rpi4/kbd_input.c 201 204 "kbd_input_disk_select"
# disk select
c src/hal/rpi4/am_disk_select.h 49 49 "AM_DISK_SELECT_MAX     16u"
c src/hal/rpi4/am_disk_select.c 56 56 "s->count >= AM_DISK_SELECT_MAX"
c src/hal/rpi4/am_disk_select.c 152 170 "int am_disk_select_take"
c releases/R0479_Runtime_Disk_Change/tests/test_disk_select.c 172 178 "AM_DISK_SELECT_MAX"
# main.c driver
M=src/hal/rpi4/main.c
c $M 1851 1875 "static void ks_catalog_entry"
c $M 1679 1679 "AM_KS_DISK_IMAGE"
c $M 2017 2020 "am_storage_list_each"
c $M 2020 2020 "am_disk_io_load(&g_disk_io, AM_KS_DISK_IMAGE"
c $M 2033 2033 "am_disk_select_set_current"
c $M 2046 2055 "am_disk_io_insert"
c $M 2086 2086 "one acquire load of"
c $M 2089 2089 "static void ks_cut"
c $M 2098 2098 "fc0_cut"
c $M 1419 1419 "static void gov_present_gated"
c $M 1453 1453 "fc_cut_publish()"
c $M 2780 2780 "static void ks_disk_swap"
c $M 2797 2798 "am_disk_select_set_current"
c $M 2809 2813 "eject refused"
c $M 2828 2835 "reinsert"
c $M 2837 2852 "load failed"
c $M 2861 2864 "swap interval refused"
c $M 2898 2902 "insert refused"
c $M 2903 2903 "am_disk_select_set_current"
c $M 3022 3037 "am_disk_select_take"
c $M 3033 3033 "ks_disk_swap(&g_machine, want)"
c $M 3049 3049 "am_disk_io_publish"
c $M 3025 3031 "disk change NOT taken"
# fb
B=src/hal/rpi4/am_fb_rpi4
c $B.c 430 430 "expand_12_to_xrgb8888"
c $B.c 846 846 "expand_12_to_xrgb8888"
c $B.c 890 890 "static void fb_on_line"
c $B.c 908 908 "bh_frame_row"
c $B.c 1005 1005 "row = (volatile uint8_t *)fb->base + back_off"
c $B.h 191 192 "fc_on"
c $B.h 191 192 "fc0_t    fc;"
c $B.h 225 225 "geom_wide_nbuf"
c $B.h 243 243 "am_fb_rpi4_pres_cols"
c tests/check_board_hash.sh 253 253 'ks_disk_swap\(am_machine_t'
c tests/check_board_hash.sh 333 362 "frame"
c tools/check_rpi4_boot_image.sh 448 448 "static void ks_disk_swap"
c releases/R0529_Disk_Swap_Amiga_Time/tests/host/extract_swap_driver.sh 16 16 "static void ks_disk_swap"
c releases/R0529_Disk_Swap_Amiga_Time/tests/host/mutate_swap_driver.sh 80 80 "ks_swap_boundary"
c releases/R0529_Disk_Swap_Amiga_Time/tests/host/mutate_swap_observation.sh 141 161 "ks_disk_swap"
c releases/R0529_Disk_Swap_Amiga_Time/tests/host/mutate_swap_observation.sh 161 161 "S29"
c docs/adr/0084-flip-core.md 263 263 "at most 4 fields"
# CMake
C=src/hal/rpi4/CMakeLists.txt
c $C 318 318 "option(AMINDS_CORE0_PROBE"
c $C 423 423 "core0-probe=on"
c $C 760 773 "AMINDS_CORE0_PROBE"
c $C 866 870 "am_disk_select.c"
c CMakeLists.txt 4087 4088 "r0562a_mutants"
c CMakeLists.txt 4861 4871 "R0559"
c CMakeLists.txt 4990 4990 "DEPENDS test_bus_trace"
c releases/R0550_Presented_Area/tests/host/run_presented_area_tests.sh 9 16 "build_driver"
c releases/R0529_Disk_Swap_Amiga_Time/tests/host/extract_swap_driver.sh 1 20 "ks_swap_boundary"
c releases/R0524_Input_Host_Halves/specs/input_halves.md 314 314 "a copy whose hash differs fails"
c releases/R0559_Lazy_Audio/docs/gate5_freeze.md 34 34 "r0559-bench-f"
c releases/R0559_Lazy_Audio/docs/gate5_freeze.md 34 34 "a0c8f9dc"
c /home/francesco/aminds-target-images/SHA256SUMS 1 1 "a0c8f9dcfecd45efef2f8897e772a7d813248c640c07b82bf42b71e52cb23907"
c Aminds_Development_Manifest_v2.2.md 700 710 "Authorized Technical Ground Truth"
c releases/R0564_Disk_Menu/docs/sources/intuition_keyboard_pointer.txt 1 80 "Keyboard Control of the Pointer"
# palette search evidence
c releases/R0462_Drive_And_Medium/docs/gate4/kickstart_host_run.md 100 101 "color0=05A"
c releases/R0540_Cores_Allocation/docs/gate4_board_sitting.md 79 79 'color00=$005A'
# hashes of the T-OLD pins (the base bridge at the ADR's tree a2b1e900)
h() { local want="$1" f="$2" got; got=$(git show a2b1e900:"$f" 2>/dev/null | sha256sum | cut -d' ' -f1); if [ "$got" = "$want" ]; then echo "[PASS] sha256 a2b1e900:$f"; pass=$((pass+1)); else echo "[FAIL] sha256 a2b1e900:$f got $got"; fail=$((fail+1)); fi; }
h 0a8c3ba263f6fbccaa380fd826a115c00136fe555661cf4dd64a1240506df139 src/hal/am_input_bridge.c
h 57b265f722932088e6543a8eddb2a1346e17a4c1a0da52982c7bd57eeddffc0c include/aminds/am_input_bridge.h
h 56823cb3351370ef313f90ab7ee42796233db605ca5f3e0aa6e019b3fffc2367 include/aminds/am_packet.h
# ---- revision 2 (C-1..C-15, N-1..N-14): new citations ----
c src/hal/rpi4/am_disk_select.h 74 97 "int am_disk_select_take"
c src/hal/rpi4/am_disk_select.h 60 63 "uint32_t current;"
c include/aminds/am_disk_swap.h 80 80 "used for prints only"
c $M 1803 1811 "static am_disk_swap_t g_swap;"
c $M 2779 2780 "static void ks_disk_swap"
c $M 1556 1556 "vs_poll()"
c $M 2700 2700 "vs_poll()"
c $M 399 403 "kbd_input_poll()"
c $M 1913 1913 "static void ks_storage_load"
c $M 2057 2062 "insert refused"
c $M 2483 2492 "kbd_input_bridge()"
c src/machine/am_pointing_model.c 304 326 "m->btn     = 0u;"
c src/hal/am_input_bridge.c 109 111 "AM_PKT_BREAK"
c src/hal/rpi4/kbd_input.c 195 197 "28,000"
c releases/R0564_Disk_Menu/docs/gate0/filter_proto.c 130 130 "CAPS"
c docs/adr/packet_contract_rp2040_pi.md 133 133 "AM_PKT_HOST_MENU"
c docs/adr/0084-flip-core.md 311 311 "ks_cut"
c CMakeLists.txt 3030 3035 "test_am_hid_report"
c CMakeLists.txt 2419 2432 "extract_swap_driver.sh"
c CMakeLists.txt 2423 2424 "target_include_directories(test_swap_seq"
c releases/R0529_Disk_Swap_Amiga_Time/tests/host/rom_crossing.c 128 128 "SWAP_DRIVER_INC"
c releases/R0529_Disk_Swap_Amiga_Time/tests/host/test_swap_seq.c 172 172 "SWAP_DRIVER_INC"
c releases/R0529_Disk_Swap_Amiga_Time/tests/host/test_swap_seq.c 191 191 "ks_disk_swap(&g_machine, want)"
c releases/R0529_Disk_Swap_Amiga_Time/tests/host/test_swap_diff.c 299 299 "SWAP_DRIVER_INC"
c releases/R0529_Disk_Swap_Amiga_Time/tests/host/mutate_swap_observation.sh 150 150 "S20"
c releases/R0529_Disk_Swap_Amiga_Time/tests/host/extract_swap_driver.sh 21 22 "g_ks_card"
c tests/check_board_hash.sh 252 254 "ks_disk_swap("
c tests/check_input_boundary.sh 82 82 "fbody()"
c tests/check_input_boundary.sh 121 121 "fbody"
c tests/check_audio_lazy_structure.sh 356 356 "53 rows"
c src/hal/rpi4/CMakeLists.txt 76 77 "-flto"
c releases/R0564_Disk_Menu/docs/gate2_spec_review.txt 1 400 "PASS WITH CONDITIONS"
h2() { local want="$1" f="$2" got; got=$(git show a2b1e900:"$f" 2>/dev/null | sha256sum | cut -d' ' -f1); b=$(git rev-parse a2b1e900:"$f" 2>/dev/null); if [ "$got" = "$want" ]; then echo "[PASS] sha256 a2b1e900:$f blob $b"; pass=$((pass+1)); else echo "[FAIL] sha256 a2b1e900:$f got $got"; fail=$((fail+1)); fi; }
h2 63fff8849b6f7b1c6c6756a5981eb5423f326fa2509724a02b238fb82d56dde8 src/hal/rpi4/am_fb_rpi4.c
h2 c68ebafde9559f877765c8a3de33d3d0f013e3d8aedf99e4539589e620d68fc8 src/hal/rpi4/am_fb_rpi4.h
bl() { local want="$1" f="$2" got; got=$(git rev-parse a2b1e900:"$f"); if [ "$got" = "$want" ]; then echo "[PASS] blob a2b1e900:$f"; pass=$((pass+1)); else echo "[FAIL] blob a2b1e900:$f got $got"; fail=$((fail+1)); fi; }
bl 31c034b4ef3536f8a7d2a22833fc215b97b1b210 src/hal/rpi4/am_fb_rpi4.c
bl e6c9e99b812063957f860a961d0a6b6b4d6866f8 src/hal/rpi4/am_fb_rpi4.h
echo "verify_citations_gate1: ${pass} pass, ${fail} fail"
[ "${fail}" = 0 ]
