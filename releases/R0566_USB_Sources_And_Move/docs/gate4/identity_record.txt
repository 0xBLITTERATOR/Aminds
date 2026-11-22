R0566 GATE 4 - THE BYTE-IDENTITY PROOF RE-RUN ON THE NEW BASE (spec section 4: P-1, P-2, P-3 (a)-(c), (e)); AT-2..AT-6
=====================================================================================================================

Date: 2026-11-23. Model in force: Opus 5.5 (claude-opus-5-5), a subagent of the coordinating session.
Why re-run: main moved after Gate 3 (R0565 FROZEN, main 3e8e0856), so the differential proof is repeated with the new base
(spec 4, "Why differential"; Gate 3 record section 7).

The two commits (spec 4, Definitions; the coordinator's brief: "B as main-with-R0566's-docs and R as main-with-R0566's-code"):
  B = 3cfdefacb4730b85d477c0361ca85408f14e305f  = R0566's ratified texts (4e700201, no code) with main 3e8e0856 merged in.
      git diff 3e8e0856 B -- src include firmware tools tests third_party reference CMakeLists.txt is EMPTY: B builds as main.
  R = de56f329ccccd3dbd05abd9b00ff118ad996bd83  = B plus R0566's code commit 0e772274, cherry-picked (-x), applied cleanly.
      git diff R bf0404ea -- src include firmware tools tests third_party reference CMakeLists.txt is EMPTY: R's build inputs
      are the release branch's after main was merged in (bf0404ea), i.e. the code that freezes.
  Both are local commits made for this proof, on no branch and not pushed; the record
  carries their trees' relation to main and to bf0404ea instead, which any reader can re-check.

The script, adapted the declared way (recorded, not silently corrected):
  build_identity_r0566.sh refused, as written, because B carries R0565's shipped recipe
  (releases/R0565_Games_Corrections/tests/target/build_shipped_r0565.sh): "the F name must be re-read from it". Spec 4.1 names
  the F image's name as "the current shipped recipe's name at B ... R0565's recipe if R0565 has frozen into B". The selection
  block now accepts R0565's recipe as the current one and reads its name (r0565-f); a recipe later than R0565's still refuses.
  A dated note in the script says so. No other line of the script changed. The H recipe needed no change: R0565's board-hash
  recipe (build_r0565_images.sh himg) types the same options as R0564's (-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF
  -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON).

Run: TMPDIR=/home/francesco/aminds-build/tmp nice -n 19 bash build_identity_r0566.sh 3cfdefac de56f329 /home/francesco/aminds-build/r0566-identity-out-g4
     <T> = /home/francesco/aminds-build/tmp/r0566-identity/t (no .git up to /); SOURCE_DATE_EPOCH=1795003200; -j2.

RESULT: R0566 IDENTITY: PASS, IDENTITY_EXIT=0 (37 [PASS], 0 [FAIL]).

The three facts the brief asks for:
  1. F (the shipped configuration, name r0565-f, Wb13_1.adf): kernel8.img sha256 84efe43b040ef9fc4627933c229d4105a8854e501bd39f94c3ee4a0d2c97596d,
     955,612 bytes, EQUAL to R0565's shipped image kernel8-r0565-shipped.img, and cmp-identical to the delivered file
     /home/francesco/aminds-target-images/kernel8-r0565-shipped/kernel8-r0565-shipped.img (read only). Its ELF
     7e767ea2299135066057992d26862445317eb0bbbb1027ed4bdfa863162cd8a5 is R0565's shipped ELF (R0565 gate5_freeze.md section 2).
     No difference to explain.
  2. The RP2040 aminds_kbd.uf2: sha256 d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89 at B and R, cmp-identical
     to aminds_kbd-r0564.uf2, the file on his RP2040 (read only). The precondition holds: git diff df26962e B -- firmware
     include/aminds/am_packet.h is empty (R0565 touched neither).
  3. Every image is cmp-identical at B and R: F, H and bootstrap kernel8.img and aminds_rpi4_boot.elf; aminds_kbd.uf2 and .bin.

Hashes (sha256), equal at B and R:
  F    kernel8.img          84efe43b040ef9fc4627933c229d4105a8854e501bd39f94c3ee4a0d2c97596d   955612 B  (= kernel8-r0565-shipped.img)
       aminds_rpi4_boot.elf 7e767ea2299135066057992d26862445317eb0bbbb1027ed4bdfa863162cd8a5  1100520 B
  H    kernel8.img          ae02884dbed0cda2611ebbe44cad1ff9bfb49407dc52addae888ca9490397514   962208 B
       aminds_rpi4_boot.elf 464acb3c42ce96031cc6d6b0d7268dd388545163d4eb26af6df101a8bca4267f  1107040 B
  boot kernel8.img          046301c10dbd67003d0aad60e851448c2ae494b3cf1dd016ae38cf52dab46347   641620 B
       aminds_rpi4_boot.elf f31116ac062db2b1845706fb22e60392738cb1739b0860dd67f6b0ae52f24ce0   781360 B
  RP2040 aminds_kbd.uf2     d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89    66560 B  (= aminds_kbd-r0564.uf2)
         aminds_kbd.bin     0b4c0af4f6ba18ce94f92f7a0936f5c14530319a442b8892895442ada2b3168b    33212 B
  (The H and bootstrap hashes differ from Gate 3's because R0565 changed the machine; they are equal at B and R, which is the
  proof. Gate 3's F equalled kernel8-r0563-shipped.img; this F equals kernel8-r0565-shipped.img, the shipped image now.)

The run's own output, verbatim ([INFO] build lines included):
-----------------------------------------------------------------------------------------------------------------
=== build_identity_r0566.sh: B 3cfdefacb473, R de56f329cccc; SOURCE_DATE_EPOCH=1795003200; -j2; T=/home/francesco/aminds-build/tmp/r0566-identity/t ===
  toolchain: aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203 (/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin)
  toolchain: arm-none-eabi-gcc (15:14.2.rel1-1) 14.2.1 20241119
  host cc:   cc (Debian 14.2.0-19) 14.2.0
  cmake:     cmake version 3.31.6; Pico SDK at /home/francesco/pico/pico-sdk (identified by path only, Gate 0 F4)
  F name r0565-f (from releases/R0565_Games_Corrections/tests/target/build_shipped_r0565.sh at B), H name r0566-h; ROM and diskette by name only
=== B = 3cfdefacb4730b85d477c0361ca85408f14e305f extracted into /home/francesco/aminds-build/tmp/r0566-identity/t ===
  [INFO] B F: built
  [INFO] B H: built
  [INFO] B boot: built
  [INFO] B fw: built (0 warning lines)
  [INFO] B host: six targets built and run
=== R = de56f329ccccd3dbd05abd9b00ff118ad996bd83 extracted into /home/francesco/aminds-build/tmp/r0566-identity/t ===
  [INFO] R F: built
  [INFO] R H: built
  [INFO] R boot: built
  [INFO] R fw: built (0 warning lines)
  [PASS] P-2 (d) R: the diagnostic configuration (-DAMINDS_TUSB_LOG=ON) configures and builds
  [INFO] R host: six targets built and run
=== P-1: the Pi images ===
  [PASS] P-1 (a) F kernel8.img cmp-identical at B and R, 955612 B, sha256 84efe43b040ef9fc4627933c229d4105a8854e501bd39f94c3ee4a0d2c97596d
  [PASS] P-1 (a) F aminds_rpi4_boot.elf cmp-identical at B and R, 1100520 B, sha256 7e767ea2299135066057992d26862445317eb0bbbb1027ed4bdfa863162cd8a5
  [PASS] P-1 (a) H kernel8.img cmp-identical at B and R, 962208 B, sha256 ae02884dbed0cda2611ebbe44cad1ff9bfb49407dc52addae888ca9490397514
  [PASS] P-1 (a) H aminds_rpi4_boot.elf cmp-identical at B and R, 1107040 B, sha256 464acb3c42ce96031cc6d6b0d7268dd388545163d4eb26af6df101a8bca4267f
  [PASS] P-1 (a) boot kernel8.img cmp-identical at B and R, 641620 B, sha256 046301c10dbd67003d0aad60e851448c2ae494b3cf1dd016ae38cf52dab46347
  [PASS] P-1 (a) boot aminds_rpi4_boot.elf cmp-identical at B and R, 781360 B, sha256 f31116ac062db2b1845706fb22e60392738cb1739b0860dd67f6b0ae52f24ce0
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
