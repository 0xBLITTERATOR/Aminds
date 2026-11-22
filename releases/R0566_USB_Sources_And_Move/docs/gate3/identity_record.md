R0566 GATE 3 - THE BYTE-IDENTITY PROOF (spec section 4: P-1, P-2, P-3 (a)-(c), (e)); AT-2, AT-3, AT-4, AT-5, AT-6
=================================================================================================================

Model in force: Opus 5.5 (claude-opus-5-5), gate-new-mechanism-implementation (his Q10 a).
Script: releases/R0566_USB_Sources_And_Move/tests/host/build_identity_r0566.sh (as fixed at 5f063bbd, see below)
Run:    TMPDIR=/home/francesco/aminds-build/tmp nice -n 19 bash build_identity_r0566.sh 4e700201 0e772274 /home/francesco/aminds-build/r0566-identity-out
  B = 4e700201 (r0566-gate0 with main 41351761 merged in at 50b54669, plus the ratified texts; no code)
  R = 0e772274 (B plus R0566's one code commit)
  <T> = /home/francesco/aminds-build/tmp/r0566-identity/t, checked: no .git from <T> up to /; B extracted by git archive, built, its
        outputs copied out, <T> and the build directories removed; then R into the same <T> and the same build directory paths.
  SOURCE_DATE_EPOCH=1795003200; -j2; the toolchains below, the same for B and R.

RESULT: R0566 IDENTITY: PASS (37 [PASS], 0 [FAIL]).

Hashes (sha256), equal at B and R:
  F    kernel8.img            93774960694a920bf92d698a6e2be00469f880597e66bbc9dcbefa050e38a831  957700 B
       aminds_rpi4_boot.elf   3ea1f023e8a80e04ea01cf54a95512a847eea3fdd09f1691e5377181e039cfff  1102344 B
  H    kernel8.img            d367d7be248255850c52b462777e96f0e33e17b7b4e8d6bd5ce582f068295f81  964288 B
       aminds_rpi4_boot.elf   f637aba9aa6d7aa5d4ffed5b700b93c27975f6888e58eb32f05d6ee6829e9f18  1108832 B
  boot kernel8.img            71b42665580ff0b9316f83f55b3d6123bfde6a34e03830ea82e23fad66838294  637556 B
       aminds_rpi4_boot.elf   1c0d047f1cfba0ba677129507b1c23f7448fde46d9332d57b49a2dfe31fd7203  776272 B
  RP2040 aminds_kbd.uf2       d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89  66560 B
         aminds_kbd.bin       0b4c0af4f6ba18ce94f92f7a0936f5c14530319a442b8892895442ada2b3168b  33212 B
A further fact, read (not a spec row): F's kernel8.img equals the shipped image on his card,
  /home/francesco/aminds-target-images/kernel8-r0563-shipped/kernel8-r0563-shipped.img, sha256 93774960...a831 (read only), and
  build_shipped_r0563.sh's GATE3_SHIPPED value. The RP2040 image is cmp-identical to the file on his RP2040 (P-2 (b), below).

Attempt 1 (same B, R, procedure): every image cmp-identical, and three [FAIL] lines that were the SCRIPT's own test-authoring bugs,
fixed in commit 5f063bbd and the proof re-run whole (the run below). Recorded, not silently corrected:
  - P-1 (c): a sanity floor of "more than 100 paths" against a real union of 99 paths with no moved path in it; replaced by four known
    files the union must hold (src/hal/rpi4/main.c, src/hal/am_input_bridge.c, src/machine/am_cpu.c, include/aminds/am_packet.h);
  - P-3 (a): `| sort` bound only the second loop of the expected rename list, so the comparison was against an unsorted list;
  - P-3 (e): the shell pattern *" M1 "*" M2 "* consumed the single space between M1 and M2, so "M1 M2 M4 M7" did not match.
  Attempt 1's log: /home/francesco/aminds-build/r0566-identity-out/identity_run_attempt1.log (outside the repository).

Notes on the rows:
  - P-1 (c): the union of R's Pi dependency files (every *.d and compiler_depend.make of the three build trees, ".." normalised, made
    repository-relative) is 99 paths: src/machine (13 units), src/hal (5), src/hal/rpi4 (51), include/aminds (25), third_party/fatfs (5).
  - P-3 (c): test_rp2040_firmware prints 90 [PASS] lines and "ALL TESTS PASSED" (91 lines containing PASS: R0564 Gate 3's "91").
    test_am_keymap prints "All keymap tests passed." and no [PASS] line. All six exit 0; their standard output is identical at B and R.
  - P-3 (e): at B the check fails M1, M2, M4 and M7 (the folder does not exist; the RP2040 build and the syntax check name the old
    paths); M3, M5 and M6 hold at B (M3 vacuously: no file under src/hal/usbhid/).
  - P-3 (d), the full verify, is docs/gate3/verify_record.md.

The run's own output, verbatim:
-----------------------------------------------------------------------------------------------------------------
=== build_identity_r0566.sh: B 4e7002011614, R 0e772274c179; SOURCE_DATE_EPOCH=1795003200; -j2; T=/home/francesco/aminds-build/tmp/r0566-identity/t ===
  toolchain: aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203 (/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin)
  toolchain: arm-none-eabi-gcc (15:14.2.rel1-1) 14.2.1 20241119
  host cc:   cc (Debian 14.2.0-19) 14.2.0
  cmake:     cmake version 3.31.6; Pico SDK at /home/francesco/pico/pico-sdk (identified by path only, Gate 0 F4)
  F name r0563a3-f (from releases/R0563_Eon_Interrupt_Sampling/tests/target/build_shipped_r0563.sh at B), H name r0566-h; ROM and diskette by name only
=== B = 4e70020116142d6ae7e22c74f6b61d204396e72e extracted into /home/francesco/aminds-build/tmp/r0566-identity/t ===
  [INFO] B F: built
  [INFO] B H: built
  [INFO] B boot: built
  [INFO] B fw: built (0 warning lines)
  [INFO] B host: six targets built and run
=== R = 0e772274c1790faa519234da5b00420e24827eca extracted into /home/francesco/aminds-build/tmp/r0566-identity/t ===
  [INFO] R F: built
  [INFO] R H: built
  [INFO] R boot: built
  [INFO] R fw: built (0 warning lines)
  [PASS] P-2 (d) R: the diagnostic configuration (-DAMINDS_TUSB_LOG=ON) configures and builds
  [INFO] R host: six targets built and run
=== P-1: the Pi images ===
  [PASS] P-1 (a) F kernel8.img cmp-identical at B and R, 957700 B, sha256 93774960694a920bf92d698a6e2be00469f880597e66bbc9dcbefa050e38a831
  [PASS] P-1 (a) F aminds_rpi4_boot.elf cmp-identical at B and R, 1102344 B, sha256 3ea1f023e8a80e04ea01cf54a95512a847eea3fdd09f1691e5377181e039cfff
  [PASS] P-1 (a) H kernel8.img cmp-identical at B and R, 964288 B, sha256 d367d7be248255850c52b462777e96f0e33e17b7b4e8d6bd5ce582f068295f81
  [PASS] P-1 (a) H aminds_rpi4_boot.elf cmp-identical at B and R, 1108832 B, sha256 f637aba9aa6d7aa5d4ffed5b700b93c27975f6888e58eb32f05d6ee6829e9f18
  [PASS] P-1 (a) boot kernel8.img cmp-identical at B and R, 637556 B, sha256 71b42665580ff0b9316f83f55b3d6123bfde6a34e03830ea82e23fad66838294
  [PASS] P-1 (a) boot aminds_rpi4_boot.elf cmp-identical at B and R, 776272 B, sha256 1c0d047f1cfba0ba677129507b1c23f7448fde46d9332d57b49a2dfe31fd7203
  [PASS] P-1 (b) B F's configure log carries 'R0546 flip: ON, cut: ON, cal: OFF', 'R0542 cores: ON', 'R0564 disk menu: ON'
  [PASS] P-1 (b) R F's configure log carries 'R0546 flip: ON, cut: ON, cal: OFF', 'R0542 cores: ON', 'R0564 disk menu: ON'
  [PASS] P-1 B H carries board-hash=on
  [PASS] P-1 B H's build identity reads unknown-dirty (an extract, not a repository)
  [PASS] P-1 R H carries board-hash=on
  [PASS] P-1 R H's build identity reads unknown-dirty (an extract, not a repository)
  [PASS] P-1 (c) the union of R's Pi dependency files (99 paths, main.c, am_input_bridge.c, am_cpu.c and am_packet.h among them) names no path under firmware/, src/hal/usbhid/ or tests/hal/
  [PASS] P-1 (c) git diff B R meets the Pi dependency union in exactly {src/hal/rpi4/am_disk_menu.h}
=== P-2: the RP2040 image ===
  [PASS] P-2 (a) aminds_kbd.uf2 cmp-identical at B and R, 66560 B, sha256 d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89
  [PASS] P-2 (a) aminds_kbd.bin cmp-identical at B and R, 33212 B, sha256 0b4c0af4f6ba18ce94f92f7a0936f5c14530319a442b8892895442ada2b3168b
  [PASS] P-2 (b) precondition: git diff df26962e B -- firmware include/aminds/am_packet.h is empty
  [PASS] P-2 (b) B aminds_kbd.uf2 sha256 is d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89, the firmware on his RP2040
  [PASS] P-2 (b) B aminds_kbd.uf2 cmp-identical to /home/francesco/aminds-target-images/rp2040-firmware/aminds_kbd-r0564.uf2 (read only)
  [PASS] P-2 (b) R aminds_kbd.uf2 sha256 is d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89, the firmware on his RP2040
  [PASS] P-2 (b) R aminds_kbd.uf2 cmp-identical to /home/francesco/aminds-target-images/rp2040-firmware/aminds_kbd-r0564.uf2 (read only)
  [PASS] P-2 (c) aminds_kbd.elf's allocated sections (name, address, size) equal at B and R: .boot2 10000000 000100;.text 10000100 007840;.rodata 10007940 0003a4;.binary_info 10007ce4 000020;.ram_vector_table 20000000 0000c0;.data 200000c0 0004b8;.tdata 20000578 000000;.tbss 20000578 000000;.bss 20000578 001068;.heap 200015e0 000800;.stack_dummy 20041000 000800;
  [INFO] P-2 (c) the ELF differs outside its allocated sections, as expected (debug information and symbols name the units' paths)
=== P-3: the host ===
  [PASS] P-3 (a) 24 renames, 23 at R100, the 24th R098 firmware/rp2040/include/am_hid_report.h src/hal/usbhid/am_hid_report.h
  [PASS] P-3 (a) the renames are exactly the 24 moves of spec 1.1
  [PASS] P-3 (a) am_hid_report.h's diff is exactly spec 1.2's comment line
  [PASS] P-3 (b) the other files git diff B R lists are spec 2.8's: CMakeLists.txt firmware/rp2040/CMakeLists.txt src/hal/rpi4/am_disk_menu.h tests/check_audio_lazy_structure.sh tools/check_rpi4_driver_syntax.sh, and files under releases/R0566_USB_Sources_And_Move/
  [PASS] P-3 (b) src/hal/rpi4/am_disk_menu.h's diff is exactly spec 1.3's comment line
  [PASS] P-3 (c) test_rp2040_firmware: exit 0 at B and R, standard output identical (115 lines, 90 [PASS], 0 [FAIL])
  [PASS] P-3 (c) test_pad_quirk: exit 0 at B and R, standard output identical (11 lines, 9 [PASS], 0 [FAIL])
  [PASS] P-3 (c) test_am_keymap: exit 0 at B and R, standard output identical (2 lines, 0 [PASS], 0 [FAIL])
  [PASS] P-3 (c) test_am_hid_report: exit 0 at B and R, standard output identical (59 lines, 28 [PASS], 0 [FAIL])
  [PASS] P-3 (c) test_am_hid_mount: exit 0 at B and R, standard output identical (47 lines, 26 [PASS], 0 [FAIL])
  [PASS] P-3 (c) test_dm_firmware: exit 0 at B and R, standard output identical (9 lines, 1 [PASS], 0 [FAIL])
  [PASS] P-3 (e) check_usbhid_move.sh FAILS at B (exit 1; failing rows: M1 M2 M4 M7; M1 and M2 among them)
  [PASS] P-3 (e) check_usbhid_move.sh PASSES at R: M1-M7 (and P0)
  [PASS] P-3 (e) --selftest at R: 13 mutants killed, each by its own row
R0566 IDENTITY: PASS
IDENTITY_EXIT=0
