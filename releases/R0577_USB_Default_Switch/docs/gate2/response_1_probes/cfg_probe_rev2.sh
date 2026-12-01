#!/usr/bin/env bash
# R0577 Gate 2 response: configure-only rows on the patched scratch tree (C-2, C-10, N-4) - scratch only, nothing built
set -u
P=/home/francesco/aminds-build/r0577-probe/g2resp; T=$P/tree2; W=$P/cfg2; rm -rf $W; mkdir -p $W
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
export PATH="$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH"
c() { k=$1; shift; d=$W/$k
  cmake -B $d -S $T/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=$T/tools/rpi4-baremetal.toolchain.cmake -DAMINDS_IMAGE_NAME=probe "$@" > $d.log 2>&1; rc=$?
  echo "$k rc=$rc | $(grep -o 'R0568 usb host: [A-Z]*' $d.log | head -1) | $(grep -o 'R0573 usb kbd: [A-Z]*' $d.log|head -1) | $(grep -o 'R0576 usb pad: [A-Z]*' $d.log|head -1) | $(grep -o 'R0572 ext drives: [A-Z]*' $d.log|head -1) | $(grep -m1 -A1 'CMake Error' $d.log | tail -1 | cut -c1-140)"; }
c default "-DAMINDS_KICKSTART_ROM=$ROM"
c extdrv_off "-DAMINDS_KICKSTART_ROM=$ROM" -DAMINDS_EXT_DRIVES=OFF
c menu_off "-DAMINDS_KICKSTART_ROM=$ROM" -DAMINDS_DISK_MENU=OFF
c cut_off_M "-DAMINDS_KICKSTART_ROM=$ROM" -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF
c kbd_off "-DAMINDS_KICKSTART_ROM=$ROM" -DAMINDS_USB_KBD=OFF
c W_U "-DAMINDS_KICKSTART_ROM=$ROM" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_FORCE_WAIT=ON -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON
c H_U "-DAMINDS_KICKSTART_ROM=$ROM" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON
c H_U_kbdonly "-DAMINDS_KICKSTART_ROM=$ROM" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON
c G_sota "-DAMINDS_KICKSTART_ROM=$ROM" -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF -DAMINDS_VSYNC_PROBE=OFF
c rp2040 "-DAMINDS_KICKSTART_ROM=$ROM" -DAMINDS_USB_HOST=OFF
c noRom
