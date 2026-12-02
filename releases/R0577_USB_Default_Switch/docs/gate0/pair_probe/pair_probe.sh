#!/usr/bin/env bash
# R0577 Gate 0 host probe: is the pair USB+drives buildable and does the tick keep the shipped structure? Scratch only, outside every work tree.
set -u; export LC_ALL=C SOURCE_DATE_EPOCH=1795003200
W=/home/francesco/aminds-build/r0577-probe; REPO=/home/francesco/aminds-build/r0577-gate0-wt
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
export PATH="$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH"
rm -rf $W/t $W/a $W/b; mkdir -p $W/t
git -C $REPO archive 68bfb0a5 | tar -x -C $W/t
cp $W/t/src/hal/rpi4/CMakeLists.txt $W/CMakeLists.orig
# remove ONLY refusal R0572-1 in the scratch copy
python3 - <<'PY'
import re
p='/home/francesco/aminds-build/r0577-probe/t/src/hal/rpi4/CMakeLists.txt'
s=open(p).read()
m='if(AMINDS_EXT_DRIVES AND AMINDS_USB_HOST)                                            # R0572-1\n'
i=s.index(m); j=s.index('endif()',i)+len('endif()')
s=s[:i]+'# (R0577 probe: R0572-1 removed in this scratch copy)\n'+s[j:]
open(p,'w').write(s)
PY
b(){ k=$1; d=$W/$1; nm=$2; shift 2
 cmake -B $d -S $W/t/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=$W/t/tools/rpi4-baremetal.toolchain.cmake -DAMINDS_IMAGE_NAME=$nm -DAMINDS_KICKSTART_ROM=$ROM -DAMINDS_DISK_IMAGE=Wb13_1.adf "$@" > $d.cfg.log 2>&1 || { echo FAIL cfg $k; tail -5 $d.cfg.log; return 1; }
 nice -n 19 cmake --build $d -j3 > $d.build.log 2>&1 || { echo FAIL build $k; grep -m3 error $d.build.log; return 1; }; echo built $k $(sha256sum $d/kernel8.img|cut -c1-12) $(stat -c %s $d/kernel8.img); }
b a r0575-f
b b r0577-probe-ud -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON -DAMINDS_EXT_DRIVES=ON
grep -a "ext-drives\|usb-" $W/b/kernel8.img >/dev/null; strings -a $W/b/kernel8.img | grep "layout=default" | head -2
strings -a $W/a/kernel8.img | cmp - /dev/null 2>/dev/null
echo "== cck strict: shipped F vs USB+drives"
bash $W/t/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh --img $W/b/kernel8.img $W/a/aminds_rpi4_boot.elf $W/b/aminds_rpi4_boot.elf; echo rc=$?
echo "== check_usb_worker on the pair"
bash $W/t/tests/check_usb_worker.sh --objs $W/b/CMakeFiles/aminds_rpi4_boot.dir $W/b/aminds_rpi4_boot.elf 2>&1 | tail -15
echo "== check_rpi4_boot_image on the pair"
bash $W/t/tools/check_rpi4_boot_image.sh $W/b/aminds_rpi4_boot.elf $W/b/kernel8.img 2>&1 | tail -6
echo PROBE_DONE
