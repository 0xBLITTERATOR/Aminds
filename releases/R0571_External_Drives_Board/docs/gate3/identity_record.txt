R0571 Gate 3 - the identity proof (spec 13.1; build_identity_r0571.sh f7e2a83e 6dd584f1; build trees and images kept outside the repository)
=== build_identity_r0571.sh: B f7e2a83e3246, R 6dd584f1dc23; SOURCE_DATE_EPOCH=1795003200; -j2; T=/home/francesco/aminds-build/tmp/r0571-identity/t ===
  toolchain: aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203 (/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin); host cc: cc (Debian 14.2.0-19) 14.2.0
  cmake:     cmake version 3.31.6; objcopy: GNU objcopy (GNU Binutils for Debian) 2.44
  F name r0569-f (from releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh at B), H name r0571-h; ROM and diskette by name only
=== B = f7e2a83e3246127720004efad1a32e283d684d41 extracted into /home/francesco/aminds-build/tmp/r0571-identity/t ===
  [INFO] B F: built
  [INFO] B H: built
  [INFO] B boot: built
  [INFO] B host: built
  [INFO] B F: check_rpi4_boot_image.sh exit 0
=== R = 6dd584f1dc23141e469e8d803925f79a0a917870 extracted into /home/francesco/aminds-build/tmp/r0571-identity/t ===
  [INFO] R F: built
  [INFO] R H: built
  [INFO] R boot: built
  [INFO] R host: built
  [INFO] R F: check_rpi4_boot_image.sh exit 0
=== P-1: the default images ===
  [PASS] P-1 (a) F kernel8.img cmp-identical at B and R, 955620 B, sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a
  [PASS] P-1 (a) F aminds_rpi4_boot.elf cmp-identical at B and R, 1100528 B, sha256 a84c6bf7c1cd680d71c5646df09233d13352fffd07ba75b9aefd0ab4705287f3
  [PASS] P-1 (a) H kernel8.img cmp-identical at B and R, 964264 B, sha256 1778238a1a560bd58000aa6d840cb4d9a8f64b705b9a70e9c7a8750bba76c60e
  [PASS] P-1 (a) H aminds_rpi4_boot.elf cmp-identical at B and R, 1109096 B, sha256 6abbaba0c72806f9670682e14831805e9b916374812713ab49dbe91642b6e1cc
  [PASS] P-1 (a) boot kernel8.img cmp-identical at B and R, 641620 B, sha256 046301c10dbd67003d0aad60e851448c2ae494b3cf1dd016ae38cf52dab46347
  [PASS] P-1 (a) boot aminds_rpi4_boot.elf cmp-identical at B and R, 781360 B, sha256 f31116ac062db2b1845706fb22e60392738cb1739b0860dd67f6b0ae52f24ce0
  [PASS] P-1 (b) B F's configure log carries 'R0546 flip: ON, cut: ON, cal: OFF', 'R0542 cores: ON', 'R0564 disk menu: ON'
  [PASS] P-1 B H carries board-hash=on
  [PASS] P-1 B H's build identity reads unknown-dirty (an extract, not a repository)
  [PASS] P-1 (b) R F's configure log carries 'R0546 flip: ON, cut: ON, cal: OFF', 'R0542 cores: ON', 'R0564 disk menu: ON'
  [PASS] P-1 R H carries board-hash=on
  [PASS] P-1 R H's build identity reads unknown-dirty (an extract, not a repository)
=== P-2: the host, default build ===
  [PASS] P-2 am_cpu.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 07421391e569839d...; raw identical)
  [PASS] P-2 am_memory.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 da0c2905ebca1e6a...; raw identical)
  [PASS] P-2 am_timing.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 287b87cf63b5a85f...; raw identical)
  [PASS] P-2 am_chipset.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 2430c22770243a46...; raw identical)
  [PASS] P-2 am_denise.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 d6dc2eb3189e3ba7...; raw identical)
  [PASS] P-2 am_paula.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 5bc6f6936968ca06...; raw identical)
  [PASS] P-2 am_cia.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 252a03f694a46f47...; raw identical)
  [PASS] P-2 am_kbd_model.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 27c3dfd57ad73f1d...; raw identical)
  [PASS] P-2 am_pointing_model.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 9606e532949a8ea2...; raw identical)
  [PASS] P-2 am_drive.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 928a63871efa31f6...; raw identical)
  [PASS] P-2 am_bus.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 4a0cac9afbe18454...; raw identical)
  [PASS] P-2 am_machine.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 09500c15b134f17d...; raw identical)
  [PASS] P-2 refexport: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 2cfe0c69ac3b964e...; raw differs)
  [PASS] P-2 refexport_new: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 4405bca7d28d14cf...; raw differs)
  [INFO] P-2 refexport --version at R: refexport id=unknown-dirty (B: refexport id=unknown-dirty)
=== P-3: check_rpi4_boot_image.sh's output on F ===
  [PASS] P-3 check_rpi4_boot_image.sh's output on F is identical at B and R (57 lines, 41 PASS, 0 FAIL)
=== R0571's rows ===
  [PASS] I1 F's kernel8.img at R has the shipped image's sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a (kernel8-r0569-shipped.img)
  [INFO] I1 the delivery directory is not read (R0571's Gate 3 instruction: never touch /home/francesco/aminds-target-images/); the sha256 stands alone
R0571 IDENTITY: PASS
IDENTITY-DONE rc=0
