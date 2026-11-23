R0566 FREEZE VERIFY RECORD (AT-7, AT-8; spec P-3 (d)), 2026-11-23
=================================================================

Commit: 4e87830589729fba19f05c334cddf78ec26a97f0 (the freeze commit), a fresh clean clone at /home/francesco/aminds-build/r0566-freeze-verify-c1
Script: /home/francesco/aminds-build/r0566-freeze-verify.sh (waits until no other verify runs; clone; cmake -DCMAKE_BUILD_TYPE=Release;
        flock -x /home/francesco/aminds-build/.timing.lock nice -n 19 cmake --build build-verify -j3 --target verify)

Times and load:
  START1 2026-11-23 00:10:10
   00:10:10 up 20 days,  9:48,  6 users,  load average: 0,90, 0,78, 1,00
  4e87830589729fba19f05c334cddf78ec26a97f0
  END1 2026-11-23 01:13:14
  ATTEMPT1=0

Result: VERIFY_EXIT=0 at attempt 1. 34525 lines containing [PASS]; 50418 lines; 0 lines beginning [FAIL]; 2 [SKIP] (by design).
Log: /home/francesco/aminds-build/r0566-freeze-verify.a1.log (outside the repository), sha256 44c515f4e3260255ef2d57e8122cdfb6990bba849331ca05d5ccdb710eee69c2
Count: 34,495 (R0565's freeze) + 23 (spec 2.5's four commands) + 7 (check_cck_structure lines [DIFFERS] -> [PASS] against the moved base) = 34,525.

Extracts, verbatim (line numbers of the log):
--- 46730,46740
  freestanding syntax check: src/hal/usbhid/am_kbd_state.c
  freestanding syntax check: src/hal/usbhid/am_packetizer.c
  freestanding syntax check: src/hal/usbhid/am_keymap.c
  freestanding syntax check: src/hal/usbhid/am_hid_report.c
  freestanding syntax check: src/hal/usbhid/am_hid_mount.c
  freestanding syntax check: src/hal/usbhid/am_mouse_report.c
  freestanding syntax check: src/hal/usbhid/am_hid_descriptor.c
  freestanding syntax check: src/hal/usbhid/am_pad_report.c
  freestanding syntax check: src/hal/usbhid/am_hostmap.c
  freestanding syntax check: src/hal/usbhid/am_pad_quirk.c
  [PASS] the input driver and RP2040 firmware logic compile freestanding
--- 46741,46765
Checking R0566 - the portable usbhid units: where they live, what they include, who builds them...
check_usbhid_move.sh over /home/francesco/aminds-build/r0566-freeze-verify-c1
  [PASS] P0 the include parser and the CMake readers give the known answers on known lines
  [PASS] M1 firmware/rp2040/ keeps only src/main.c and include/tusb_config.h; firmware/rp2040/tests/ is gone
  [PASS] M2 src/hal/usbhid/ holds exactly the ten units and their ten headers; tests/hal/usbhid/ exactly the four tests
  [PASS] M3 every #include in src/hal/usbhid/ parses and names <stdint.h>, <stdbool.h>, <stddef.h>, <string.h>, "aminds/am_packet.h" or a header of the folder
  [PASS] M4 the RP2040 build names src/main.c and the ten units as ${AMINDS_USBHID}/am_<unit>.c, AMINDS_USBHID is src/hal/usbhid, its includes are include, ${AMINDS_USBHID}, ../../include
  [PASS] M5 HAL-only: no unit header or usbhid path included under src/machine/, include/, reference/; src/hal/usbhid in the root CMakeLists.txt only in the six unit-test targets
  [PASS] M6 no Pi image links a unit: src/hal/rpi4/CMakeLists.txt names none and no usbhid; no src/hal/rpi4/*.{c,h,S} or src/hal/*.{c,h} includes a unit header or a usbhid path
  [PASS] M7 the freestanding syntax check reads src/hal/usbhid and compiles each of the ten units from it
Checking R0566 - the mutants of check_usbhid_move.sh each fail it...
  [PASS] the unmutated copy passes every row
  [PASS] MU1 killed by M1 (src/hal/usbhid/am_keymap.c copied into firmware/rp2040/src/; failing rows: M1)
  [PASS] MU2a killed by M2 (src/hal/usbhid/am_pad_quirk.h removed; failing rows: M2)
  [PASS] MU2b killed by M2 (src/hal/usbhid/am_extra.c added; failing rows: M2)
  [PASS] MU3a killed by M3 (#include "tusb.h" appended to am_keymap.c; failing rows: M3)
  [PASS] MU3b killed by M3 (#include <stdio.h> appended to am_hid_mount.c; failing rows: M3)
  [PASS] MU3c killed by M3 (#include AM_EXTRA_HEADER appended to am_packetizer.c; failing rows: M3)
  [PASS] MU4 killed by M4 (am_keymap.c's line of the RP2040 build rewritten to src/am_keymap.c; failing rows: M4)
  [PASS] MU5a killed by M5 (#include "am_keymap.h" appended to src/machine/am_bus.c; failing rows: M5)
  [PASS] MU5b killed by M5 (${CMAKE_SOURCE_DIR}/src/hal/usbhid added to target_include_directories(aminds_machine PUBLIC include); failing rows: M5)
  [PASS] MU6a killed by M6 (${CMAKE_CURRENT_SOURCE_DIR}/../usbhid/am_keymap.c added to the first add_executable of src/hal/rpi4/CMakeLists.txt; failing rows: M6)
  [PASS] MU6b killed by M6 (#include "am_keymap.h" appended to src/hal/rpi4/kbd_input.c; failing rows: M6)
  [PASS] MU6c killed by M6 (#include "usbhid/am_hid_report.h" appended to src/hal/am_input_bridge.c; failing rows: M6)
  [PASS] MU7 killed by M7 (am_keymap.c's compile line removed from the syntax check; failing rows: M7)
--- 48436,48440
  real                 p50      84 ns  p90     333 ns
  ldar-arms-nothing    p50     791 ns  p90    1333 ns
  other-word           p50     792 ns  p90    1333 ns
  armed-after-compare  p50     292 ns  p90     833 ns
  [PASS] real: p90 333 ns below 550 ns
--- 49094,49094
  [PASS] (d) every memcmp/memcpy/fwrite/memset in src/ and tools/ is listed by file and function with its disposition (59 rows since R0566 (the usbhid keymap's fill (O) and its validation's clear (Z), moved from firmware/, which the sweep did not read); a new hit fails)
--- 49137,49163
=== R0563 check_cck_structure --verify (REPORT-ONLY, D-A3.8 (A3.3) item 4): tree /home/francesco/aminds-build/r0566-freeze-verify-c1; base 836a7801fa16 (sat 8d83b2106298d5de...) ===
  [PASS] the compiler is the pinned one: aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203
  [PASS] the base (836a7801fa16, name r0565-f, spooky_town_fixed.adf) rebuilds to the pinned bytes: kernel8.img 8d83b2106298d5de... (R0565's sat c3 F Spooky image), ELF cf3d89b70b4c2451...
  [info] the candidate (name r0563a3-f, spooky_town_fixed.adf): kernel8.img a35006e508b0b7ae57fe2520014e3cf104d43eca5ccc39f51fee279c4c892f6f, ELF 93fc68d1e2937f1cc4375edb26a12e78be71ea57115d309ce32d1ba87499fc73
  [PASS] SC1 enter_one_cck.part.0: SAME STRUCTURE; 2800 instructions, the same masked sequence, all 539 internal branch targets equal
  [PASS] SC2 enter_one_cck.lto_priv.0: SAME STRUCTURE; 64 instructions, the same masked sequence, all 12 internal branch targets equal
  [PASS] SC2 enter_one_cck.constprop.0: SAME STRUCTURE; 72 instructions, the same masked sequence, all 13 internal branch targets equal
  [PASS] SC2 am_bus_present: SAME STRUCTURE; 340 instructions, the same masked sequence, all 61 internal branch targets equal
  [PASS] SC2 am_bus_settle.constprop.0: SAME STRUCTURE; 100 instructions, the same masked sequence, all 19 internal branch targets equal
  [PASS] SC2 am_bus_instruction_boundary.constprop.0: SAME STRUCTURE; 144 instructions, the same masked sequence, all 27 internal branch targets equal
  [PASS] SC2 am_bus_deliver_rows: SAME STRUCTURE; 260 instructions, the same masked sequence, all 39 internal branch targets equal
  [PASS] SC2 cores_spin.lto_priv.0: SAME STRUCTURE; 208 instructions, the same masked sequence, all 35 internal branch targets equal
  [PASS] SC2 bus_den_hand_over.lto_priv.0: SAME STRUCTURE; 228 instructions, the same masked sequence, all 16 internal branch targets equal
  [PASS] SC2 am_memory_read16: SAME STRUCTURE; 140 instructions, the same masked sequence, all 37 internal branch targets equal
  [PASS] SC2 am_memory_write16: SAME STRUCTURE; 128 instructions, the same masked sequence, all 34 internal branch targets equal
  [info] SC3 guest_run_kickstart.constprop.0: same structure; 1988 instructions, the same masked sequence, all 351 internal branch targets equal
  [info] SC3 am_bus_cpu_cycle: same structure; 220 instructions, the same masked sequence, all 37 internal branch targets equal
  [info] SC3 ks_field.lto_priv.0: same structure; 1796 instructions, the same masked sequence, all 297 internal branch targets equal
check_cck_structure: PASS (report-only mode: the candidate's per-colour-clock function and SC2's functions have the base's structure)
=== R0563 check_cck_structure --selftest: (1) the comparator on synthetic listings; (2) the mutant, A3's wrapper back in derive_ipl ===
  [PASS] selftest: equal but immediates, offsets and external targets -> SAME (5 instructions, the same masked sequence, all 1 internal branch targets equal)
  [PASS] selftest: one instruction inserted -> DIFFERS (5 -> 6 instructions, 1 in changed regions)
  [PASS] selftest: one register changed -> DIFFERS (5 -> 5 instructions, 1 in changed regions)
  [PASS] selftest: an internal branch retargeted -> DIFFERS (5 instructions, the same masked sequence but 1 of 1 internal branches go elsewhere)
  [PASS] selftest: the function absent -> ABSENT (ABSENT from the candidate ELF)
  [PASS] selftest (2): the mutant (A3's wrapper in derive_ipl) reads DIFFERS at SC1, exit 0: [DIFFERS] SC1 enter_one_cck.part.0: STRUCTURE DIFFERS; 2800 -> 2800 instructions, 365 in changed regions
check_cck_structure selftest: PASS
--- the last lines
[100%] Built target verify
VERIFY_EXIT=0
