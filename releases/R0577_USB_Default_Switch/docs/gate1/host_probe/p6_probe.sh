#!/usr/bin/env bash
# R0577 Gate 1 host probe (scratch only, outside every work tree): the P6 default switch and the hash+USB image, prototyped in a SCRATCH copy of
# src/hal/rpi4/CMakeLists.txt (and one call in main.c); the worktree is not edited. From a git archive of the Gate 0 head.
set -u; export LC_ALL=C SOURCE_DATE_EPOCH=1795003200 TMPDIR=/home/francesco/aminds-build/tmp
W=/home/francesco/aminds-build/r0577-probe/p6; REPO=/home/francesco/aminds-build/r0577-gate0-wt
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
export PATH="$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH"
rm -rf $W/t; mkdir -p $W/t; git -C $REPO archive 7fe68a71 | tar -x -C $W/t
python3 -I - <<'PY'
p='/home/francesco/aminds-build/r0577-probe/p6/t/src/hal/rpi4/CMakeLists.txt'
s=open(p).read()
# 1. the four options take a computed default (the drives' deny terms, less USB_HOST, plus FLIP_CORE, BOARD_HASH, CORE0_PROBE, USB_PROBE)
host_old=s[s.index('option(AMINDS_USB_HOST '):]; host_old=host_old[:host_old.index('\n')+1]
terms=('AMINDS_KICKSTART_ROM AND AMINDS_LAYOUT STREQUAL "default" AND AMINDS_FLIP_CORE AND NOT AMINDS_FLIP_CAL\n'
 '   AND NOT AMINDS_SMP_BARRIER AND NOT AMINDS_SMP_FAULT_TEST AND NOT AMINDS_SUBSTRATE_PROBE AND NOT AMINDS_ENGINE_PROFILE\n'
 '   AND NOT AMINDS_VSYNC_ALIGN AND NOT AMINDS_CORES_K AND NOT AMINDS_CORES_FORCE_WAIT AND NOT AMINDS_NO_MUSIC\n'
 '   AND NOT AMINDS_BRINGUP_STAGES AND NOT AMINDS_VSYNC_PROBE AND NOT AMINDS_BOARD_HASH AND NOT AMINDS_CORE0_PROBE AND NOT AMINDS_USB_PROBE')
new=('set(_aminds_usb_default OFF)\nif(%s)\n    set(_aminds_usb_default ON)\nendif()\n'%terms)
new+=host_old.replace(' OFF)\n',' ${_aminds_usb_default})\n')
s=s.replace(host_old,new)
for nm,up in (('KBD','HOST'),('PTR','KBD'),('PAD','PTR')):
    i=s.index('option(AMINDS_USB_%s '%nm); j=s.index('\n',i)+1; line=s[i:j]
    pre='set(_aminds_usb_%s_default OFF)\nif(_aminds_usb_default AND AMINDS_USB_%s)\n    set(_aminds_usb_%s_default ON)\nendif()\n'%(nm.lower(),up,nm.lower())
    s=s[:i]+pre+line.replace(' OFF)\n',' ${_aminds_usb_%s_default})\n'%nm.lower())+s[j:]
# 2. the drives' default loses USB_HOST; R0572-1 goes
s=s.replace(' AND NOT AMINDS_VSYNC_PROBE AND NOT AMINDS_USB_HOST)\n    set(_aminds_xd_default ON)',' AND NOT AMINDS_VSYNC_PROBE)\n    set(_aminds_xd_default ON)')
i=s.index('if(AMINDS_EXT_DRIVES AND AMINDS_USB_HOST)'); j=s.index('endif()',i)+len('endif()')
s=s[:i]+'# (R0577 probe: R0572-1 removed)'+s[j:]
# 3. R0568-2 and R0568-4 as the hash+USB image needs them
s=s.replace('if(AMINDS_USB_HOST AND NOT AMINDS_FLIP_CORE)  ','if(AMINDS_USB_HOST AND NOT AMINDS_FLIP_CORE AND NOT (AMINDS_BOARD_HASH AND AMINDS_SMP_CORES))  ')
s=s.replace('if(AMINDS_USB_HOST AND AMINDS_BOARD_HASH)  ','if(AMINDS_USB_HOST AND AMINDS_BOARD_HASH AND NOT AMINDS_USB_KBD)  ')
open(p,'w').write(s)
m='/home/francesco/aminds-build/r0577-probe/p6/t/src/hal/rpi4/main.c'
t=open(m).read()
a='#else\n    vs_status();            /* R0510-B */\n#endif'
assert a in t
t=t.replace(a,'#else\n    vs_status();            /* R0510-B */\n#ifdef AM_CORES_USB\n    usb0_status_field();    /* PROBE ONLY */\n#endif\n#endif')
open(m,'w').write(t)
PY
diff <(git -C $REPO show 7fe68a71:src/hal/rpi4/CMakeLists.txt) $W/t/src/hal/rpi4/CMakeLists.txt > $W/cmake_scratch.diff
diff <(git -C $REPO show 7fe68a71:src/hal/rpi4/main.c) $W/t/src/hal/rpi4/main.c > $W/main_scratch.diff
cfg(){ k=$1; nm=$2; shift 2; d=$W/$k; rm -rf $d
 cmake -B $d -S $W/t/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=$W/t/tools/rpi4-baremetal.toolchain.cmake -DAMINDS_IMAGE_NAME=$nm -DAMINDS_KICKSTART_ROM=$ROM -DAMINDS_DISK_IMAGE=Wb13_1.adf "$@" > $d.cfg.log 2>&1; echo "cfg $k rc=$? $(grep -m1 'R0568 usb host' $d.cfg.log) | $(grep -m1 'R0572 ext drives' $d.cfg.log) | $(grep -c 'CMake Error' $d.cfg.log) errors $(grep -m1 -A1 'CMake Error' $d.cfg.log | tail -1 | cut -c1-150)"; }
bld(){ k=$1; d=$W/$k; flock -x /home/francesco/aminds-build/.timing.lock nice -n 19 cmake --build $d -j3 > $d.build.log 2>&1; echo "build $k rc=$? $(sha256sum $d/kernel8.img 2>/dev/null|cut -c1-16) $(stat -c %s $d/kernel8.img 2>/dev/null)"; }
H="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON"
U="-DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON"
echo "== configure matrix (scratch CMakeLists)"
cfg m_default r0577-f
cfg m_rp2040 r0575-f -DAMINDS_USB_HOST=OFF
cfg m_flipoff r0577-f -DAMINDS_FLIP_CORE=OFF
cfg m_hash r0575-h $H
cfg m_hash_usb r0577-h $H $U
cfg m_hash_host_only r0577-h $H -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=OFF
cfg m_hash_usb_nocores r0577-h -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=OFF -DAMINDS_SMP=OFF $U
cfg m_c0p r0577-f -DAMINDS_CORE0_PROBE=ON
cfg m_usbprobe r0577-f -DAMINDS_USB_PROBE=ON
cfg m_kbd_only r0577-f -DAMINDS_USB_PTR=OFF -DAMINDS_USB_PAD=OFF
cfg m_noRom r0577-f -DAMINDS_KICKSTART_ROM=
cfg m_pair_explicit r0577-f $U -DAMINDS_EXT_DRIVES=ON
echo "== builds"
cfg b_default r0577-f; bld b_default
cfg b_rp r0575-f -DAMINDS_USB_HOST=OFF; bld b_rp
cfg b_rp7 r0577-f -DAMINDS_USB_HOST=OFF; bld b_rp7
cfg b_hu r0577-h $H $U; bld b_hu
echo "== identity"
S=/home/francesco/aminds-target-images/kernel8-r0575-shipped/kernel8-r0575-shipped.img
cmp $W/b_rp/kernel8.img $S && echo "RP2040 image (name r0575-f) == kernel8-r0575-shipped.img"
echo "RP2040 image with name r0577-f vs shipped: $(cmp -l $W/b_rp7/kernel8.img $S | wc -l) bytes differ; sizes $(stat -c %s $W/b_rp7/kernel8.img) $(stat -c %s $S)"
cmp -l $W/b_rp7/kernel8.img $S | head -5
echo PROBE_DONE
