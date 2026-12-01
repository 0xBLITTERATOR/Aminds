#!/usr/bin/env bash
set -u; export LC_ALL=C SOURCE_DATE_EPOCH=1795003200 TMPDIR=/home/francesco/aminds-build/tmp
W=/home/francesco/aminds-build/r0577-probe/p6; REPO=/home/francesco/aminds-build/r0577-gate0-wt
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
TC=$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin
export PATH="$TC:$PATH"
H="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON"
echo "== banner of the hash+USB image"; strings -a $W/b_hu/kernel8.img | grep -m1 "layout=default"
strings -a $W/b_default/kernel8.img | grep -m1 "layout=default"
echo "== flip symbols in the hash+USB ELF"; nm $W/b_hu/aminds_rpi4_boot.elf | grep -ci "flip" ; nm $W/b_hu/aminds_rpi4_boot.elf | grep -i "usbh_worker_step\|smp_usb_worker\|g_usb_cells\|usb0_status_field\|usb0_after_status" | head
echo "== check_usb_worker on the hash+USB image"
bash $W/t/tests/check_usb_worker.sh --objs $W/b_hu/CMakeFiles/aminds_rpi4_boot.dir $W/b_hu/aminds_rpi4_boot.elf 2>&1 | tail -26 | cut -c1-200
echo "== check_rpi4_boot_image on the hash+USB image"
bash $W/t/tools/check_rpi4_boot_image.sh $W/b_hu/aminds_rpi4_boot.elf $W/b_hu/kernel8.img > $W/bi_hu.txt 2>&1; echo rc=$? PASS=$(grep -c '\[PASS\]' $W/bi_hu.txt) FAIL=$(grep -c '\[FAIL\]' $W/bi_hu.txt); grep '\[FAIL\]' $W/bi_hu.txt | head -3
echo "== den and flip scans, cores board structure on the hash+USB ELF"
for s in den_worker_scan.py flip_worker_scan.py; do ls $W/t/tests/$s >/dev/null 2>&1 && echo "$s present"; done
ls $W/t/tests | grep -i "worker\|board_structure" | head
echo "== H plain: scratch tree vs unmodified tree"
rm -rf $W/t0 $W/h_new $W/h_old; mkdir -p $W/t0; git -C $REPO archive 7fe68a71 | tar -x -C $W/t0
for k in h_new:t h_old:t0; do n=${k%%:*}; t=${k##*:}; d=$W/$n
 cmake -B $d -S $W/$t/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=$W/$t/tools/rpi4-baremetal.toolchain.cmake -DAMINDS_IMAGE_NAME=r0575-h -DAMINDS_KICKSTART_ROM=$ROM -DAMINDS_DISK_IMAGE=Wb13_1.adf $H > $d.cfg.log 2>&1 || echo cfgfail $n
 flock -x /home/francesco/aminds-build/.timing.lock nice -n 19 cmake --build $d -j3 > $d.build.log 2>&1 || echo buildfail $n; done
cmp $W/h_new/kernel8.img $W/h_old/kernel8.img && echo "H (hash, no USB) built from the scratch tree == H from the unmodified tree" ; cmp $W/h_new/aminds_rpi4_boot.elf $W/h_old/aminds_rpi4_boot.elf && echo "ELF identical too"
echo "== core 0 structure: H vs H+USB (check_cck_structure strict)"
bash $W/t/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh --img $W/b_hu/kernel8.img $W/h_new/aminds_rpi4_boot.elf $W/b_hu/aminds_rpi4_boot.elf 2>&1 | tail -12 | cut -c1-220; echo rc=$?
echo "== core 0 structure: shipped-USB vs RP2040 (strict)"
bash $W/t/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh --img $W/b_default/kernel8.img $W/b_rp/aminds_rpi4_boot.elf $W/b_default/aminds_rpi4_boot.elf 2>&1 | tail -6 | cut -c1-220
echo PROBE2_DONE
