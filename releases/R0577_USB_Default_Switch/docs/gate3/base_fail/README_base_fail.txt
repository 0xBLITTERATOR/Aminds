R0577 Gate 3 - THE TESTS FIRST, RUN ON THE BASE (2026-12-02). The base tree: a clone of 4483727e (main 68bfb0a5's src/, plus R0577's Gate 0-2 documents) with the Gate 3 tests, the amended
checks, the declared patches, the frozen-view layer and the root CMakeLists registration OVERLAID, and src/ the base's (the two src files R0577 edits NOT overlaid). Script: run_base.sh below.
HONEST ORDER: the CMake and main.c edits were drafted in the working tree alongside the tests (uncommitted); the tests are committed first and these runs are on the base's src.

t_default: rc=1 [PASS] 27 [FAIL] 18
t_hu_refusals: rc=1 [PASS] 7 [FAIL] 5
t_rp_cfg: rc=0 [PASS] 1 [FAIL] 0
t_rp_full: rc=0 [PASS] 5 [FAIL] 0
t_hu_elf: configure rc=1 (T-HU-ELF has no image to read on the base: [FAIL] the H+U image does not configure)
t_id_base: rc=1 [PASS] 8 [FAIL] 8
cd1_cd7: rc=1 [PASS] 1 [FAIL] 1
xd_default: rc=1 [PASS] 1 [FAIL] 2
usbh_refusals: rc=1 [PASS] 16 [FAIL] 1
cores_options: rc=1 [PASS] 46 [FAIL] 2
smp_barrier: rc=1 [PASS] 18 [FAIL] 1
smp_flip: rc=1 [PASS] 9 [FAIL] 1
usbh_structure: rc=1 [PASS] 5 [FAIL] 1
usbp_structure: rc=1 [PASS] 6 [FAIL] 1
default_flip_mutants: rc=2 [PASS] 5 [FAIL] 0
usbhid_move: rc=0 [PASS] 8 [FAIL] 0

READING: every R0577 test that tests the switch FAILS on the base (T-DEFAULT 18 rows, T-HU-REFUSALS 5 rows, T-HU-ELF has no image, T-ID's changed set); every re-pinned check of spec section 7 that the edit moves FAILS on the base (CD1, DF1/DF2, I4K, the F and default rows of check_cores_options, B11, F3, check_usbh_structure (a), check_usbp_structure (a), R0543's runner's unmutated copy); the rows re-spelled to keep their meaning (T0-T3, R7, I7-I9 of check_usbh_refusals) pass on both, as intended.
PASS ON THE BASE BY DESIGN (identity guards of frozen bytes, not tests of the switch): T-RP (a) and (b)-(e) - the RP2040 image IS the base's F; T-WIRE-H and T-HU-CAP (frozen code, wire_h_and_hu_cap.txt shows their mutant red runs); check_usbhid_move.sh M5 (it reads only the root CMakeLists, overlaid).

---- run_base.sh
#!/usr/bin/env bash
# R0577 Gate 3: the tests and the re-pinned checks run on the BASE (4483727e = main 68bfb0a5's src/ plus R0577's Gate 0-2 documents) with the Gate 3 tests and amended checks overlaid (src/ is the base's)
set -u
export TMPDIR=/home/francesco/aminds-build/tmp PATH="$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH"
B=/home/francesco/aminds-build/r0577-basefail; T=$B/t; O=$B/out; mkdir -p $O; cd $T
R=releases/R0577_USB_Default_Switch/tests/host
x() { local n="$1"; shift; "$@" > $O/$n.txt 2>&1; echo "rc=$?" >> $O/$n.txt; echo "$n: $(tail -1 $O/$n.txt) [PASS] $(grep -c '\[PASS\]' $O/$n.txt) [FAIL] $(grep -c '\[FAIL\]' $O/$n.txt)"; }
x t_default bash $R/check_default_switch.sh
x t_hu_refusals bash $R/check_hu_refusals.sh $T
x t_rp_cfg bash $R/check_rp_identity.sh --cfg
x t_rp_full bash $R/check_rp_identity.sh
# T-HU-ELF: the H+U image cannot be configured on the base
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
rm -rf $B/hu; cmake -B $B/hu -S $T/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=$T/tools/rpi4-baremetal.toolchain.cmake -DAMINDS_IMAGE_NAME=r0577-h -DAMINDS_KICKSTART_ROM=$ROM -DAMINDS_DISK_IMAGE=Wb13_Shell_R0573.adf -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON > $O/t_hu_elf.txt 2>&1; echo "configure rc=$? (T-HU-ELF has no image to read on the base: [FAIL] the H+U image does not configure)" >> $O/t_hu_elf.txt; echo "t_hu_elf: $(tail -1 $O/t_hu_elf.txt)"
x t_id_base bash $R/build_identity_r0577.sh 4483727e 4483727e $B/tid --only "F xdoff menuoff HU rp"
x cd1_cd7 env CD_ROOT=$T CD_RULES="CD1 CD7" bash tests/check_cores_default.sh
x xd_default env XD_ROOT=$T bash releases/R0572_External_Drives_Menu/tests/host/check_ext_drives_default.sh
x usbh_refusals bash releases/R0568_USB_Enumeration/tests/host/check_usbh_refusals.sh $T
x cores_options bash releases/R0542_Denise_Core1_Board/tests/host/check_cores_options.sh
x smp_barrier env BAR_ROOT=$T bash tests/check_smp_barrier.sh
x smp_flip bash tests/check_smp_flip.sh
x usbh_structure bash releases/R0568_USB_Enumeration/tests/host/check_usbh_structure.sh --root $T
x usbp_structure bash releases/R0567_USB_Board_Probe/tests/host/check_usbp_structure.sh --root $T
x default_flip_mutants bash releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh
x usbhid_move bash releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh
