R0570 GATE 3 - THE BYTE IDENTITY (spec 12.1; ADR-0091 D3.2; acceptance 1), R0566/R0567's differential method by citation

Command, under flock -x /home/francesco/aminds-build/.timing.lock (the evidence chain's first step), TMPDIR=/home/francesco/aminds-build/tmp:
  bash releases/R0570_External_Drives_Profile/tests/host/build_identity_r0570.sh 74e5a65c c856156b <out>
B = 74e5a65c (main, the commit R0570 is built on at Gate 3), R = c856156b (R0570's code commit). The script's output, verbatim:

=== build_identity_r0570.sh: B 74e5a65c84e5, R c856156b62e8; SOURCE_DATE_EPOCH=1795003200; -j2; T=/home/francesco/aminds-build/tmp/r0570-identity/t ===
  toolchain: aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203 (/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin); host cc: cc (Debian 14.2.0-19) 14.2.0
  cmake:     cmake version 3.31.6; objcopy: GNU objcopy (GNU Binutils for Debian) 2.44
  F name r0569-f (from releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh at B), H name r0570-h; ROM and diskette by name only
=== B = 74e5a65c84e582786ec49d049ea61731ae1d6e83 extracted into /home/francesco/aminds-build/tmp/r0570-identity/t ===
  [INFO] B F: built
  [INFO] B H: built
  [INFO] B boot: built
  [INFO] B host: built
=== R = c856156b62e87592464c86baa6c5ac8f90a00dde extracted into /home/francesco/aminds-build/tmp/r0570-identity/t ===
  [INFO] R F: built
  [INFO] R H: built
  [INFO] R boot: built
  [INFO] R host: built
=== P-1: the default images ===
  [PASS] P-1 (a) F kernel8.img cmp-identical at B and R, 955620 B, sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a
  [PASS] P-1 (a) F aminds_rpi4_boot.elf cmp-identical at B and R, 1100528 B, sha256 a84c6bf7c1cd680d71c5646df09233d13352fffd07ba75b9aefd0ab4705287f3
  [PASS] P-1 (a) H kernel8.img cmp-identical at B and R, 964264 B, sha256 90cda71bc30a4905a8e7025031ce0b1125a1e1f63e4a0b2b8bcc1c9fd8e0b52b
  [PASS] P-1 (a) H aminds_rpi4_boot.elf cmp-identical at B and R, 1109096 B, sha256 989e35c66e020f6f233e9e0dcc5dbae44e94471d3435573518b0b445e7a6f175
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
  [PASS] P-2 am_memory.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 da0c2905ebca1e6a...; raw differs)
  [PASS] P-2 am_timing.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 287b87cf63b5a85f...; raw identical)
  [PASS] P-2 am_chipset.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 2430c22770243a46...; raw differs)
  [PASS] P-2 am_denise.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 d6dc2eb3189e3ba7...; raw identical)
  [PASS] P-2 am_paula.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 5bc6f6936968ca06...; raw differs)
  [PASS] P-2 am_cia.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 252a03f694a46f47...; raw identical)
  [PASS] P-2 am_kbd_model.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 27c3dfd57ad73f1d...; raw identical)
  [PASS] P-2 am_pointing_model.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 9606e532949a8ea2...; raw differs)
  [PASS] P-2 am_drive.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 928a63871efa31f6...; raw differs)
  [PASS] P-2 am_bus.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 4a0cac9afbe18454...; raw differs)
  [PASS] P-2 am_machine.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 09500c15b134f17d...; raw differs)
  [PASS] P-2 refexport: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 2cfe0c69ac3b964e...; raw differs)
  [PASS] P-2 refexport_new: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 4405bca7d28d14cf...; raw differs)
  [INFO] P-2 refexport --version at R: refexport id=unknown-dirty (B: refexport id=unknown-dirty)
=== R0570's rows ===
  [PASS] I1 F's kernel8.img at R has the shipped image's sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a (kernel8-r0569-shipped.img)
  [PASS] I1 F's kernel8.img is cmp-identical to /home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img (read only)
  [PASS] I2 no __LINE__, __FILE__ or assert( in src/machine, include/aminds, tools/refexport at R (comments stripped; ADR-0091 D3.2's re-grep)
R0570 IDENTITY: PASS

READING: every default image (F, H, boot) and its ELF is cmp-identical at B and R; F equals kernel8-r0569-shipped.img (sha256 daf1645b...);
the host's twelve machine objects and refexport / refexport_new are identical after objcopy --strip-debug -R .note.gnu.build-id. RAW, the
objects of the units whose text (or an included header's) gained comments differ: their DWARF line tables move; the binaries differ raw by
the same debug information and their .note.gnu.build-id - ADR-0091 D3.2's [INF] ("the build-id is very likely computed over the DWARF")
is settled by this pair: it is, and stripping both makes them identical.

======================================================================================================================
THE SAME PROOF AGAIN WITH R = a2fecd8c (the commit the final full verify ran on; it differs from c856156b in test runners,
records and three verify echo strings of CMakeLists.txt, nothing under src, include or tools), under the lock. Output, verbatim:

=== build_identity_r0570.sh: B 74e5a65c84e5, R a2fecd8c0b45; SOURCE_DATE_EPOCH=1795003200; -j2; T=/home/francesco/aminds-build/tmp/r0570-identity/t ===
  toolchain: aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203 (/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin); host cc: cc (Debian 14.2.0-19) 14.2.0
  cmake:     cmake version 3.31.6; objcopy: GNU objcopy (GNU Binutils for Debian) 2.44
  F name r0569-f (from releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh at B), H name r0570-h; ROM and diskette by name only
=== B = 74e5a65c84e582786ec49d049ea61731ae1d6e83 extracted into /home/francesco/aminds-build/tmp/r0570-identity/t ===
  [INFO] B F: built
  [INFO] B H: built
  [INFO] B boot: built
  [INFO] B host: built
=== R = a2fecd8c0b457a48ea45634fd739cebba9dd09f1 extracted into /home/francesco/aminds-build/tmp/r0570-identity/t ===
  [INFO] R F: built
  [INFO] R H: built
  [INFO] R boot: built
  [INFO] R host: built
=== P-1: the default images ===
  [PASS] P-1 (a) F kernel8.img cmp-identical at B and R, 955620 B, sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a
  [PASS] P-1 (a) F aminds_rpi4_boot.elf cmp-identical at B and R, 1100528 B, sha256 a84c6bf7c1cd680d71c5646df09233d13352fffd07ba75b9aefd0ab4705287f3
  [PASS] P-1 (a) H kernel8.img cmp-identical at B and R, 964264 B, sha256 90cda71bc30a4905a8e7025031ce0b1125a1e1f63e4a0b2b8bcc1c9fd8e0b52b
  [PASS] P-1 (a) H aminds_rpi4_boot.elf cmp-identical at B and R, 1109096 B, sha256 989e35c66e020f6f233e9e0dcc5dbae44e94471d3435573518b0b445e7a6f175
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
  [PASS] P-2 am_memory.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 da0c2905ebca1e6a...; raw differs)
  [PASS] P-2 am_timing.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 287b87cf63b5a85f...; raw identical)
  [PASS] P-2 am_chipset.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 2430c22770243a46...; raw differs)
  [PASS] P-2 am_denise.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 d6dc2eb3189e3ba7...; raw identical)
  [PASS] P-2 am_paula.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 5bc6f6936968ca06...; raw differs)
  [PASS] P-2 am_cia.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 252a03f694a46f47...; raw identical)
  [PASS] P-2 am_kbd_model.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 27c3dfd57ad73f1d...; raw identical)
  [PASS] P-2 am_pointing_model.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 9606e532949a8ea2...; raw differs)
  [PASS] P-2 am_drive.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 928a63871efa31f6...; raw differs)
  [PASS] P-2 am_bus.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 4a0cac9afbe18454...; raw differs)
  [PASS] P-2 am_machine.c.o: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 09500c15b134f17d...; raw differs)
  [PASS] P-2 refexport: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 2cfe0c69ac3b964e...; raw differs)
  [PASS] P-2 refexport_new: identical at B and R after objcopy --strip-debug -R .note.gnu.build-id (sha256 4405bca7d28d14cf...; raw differs)
  [INFO] P-2 refexport --version at R: refexport id=unknown-dirty (B: refexport id=unknown-dirty)
=== R0570's rows ===
  [PASS] I1 F's kernel8.img at R has the shipped image's sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a (kernel8-r0569-shipped.img)
  [PASS] I1 F's kernel8.img is cmp-identical to /home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img (read only)
  [PASS] I2 no __LINE__, __FILE__ or assert( in src/machine, include/aminds, tools/refexport at R (comments stripped; ADR-0091 D3.2's re-grep)
R0570 IDENTITY: PASS
